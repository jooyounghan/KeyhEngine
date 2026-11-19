#include "RhiSystemPch.h"
#include "RhiUploadManager.h"
#include "IRhiDevice.h"
#include "IRhiCommandQueue.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "IRhiFence.h"
#include "IRhiBuffer.h"
#include "RhiResourceBarrier.h"

namespace keyh
{
	static constexpr size_t kRhiStagingBufferSize = 1024 * 1024;

	RhiUploadManager::RhiUploadManager(IRhiDevice* rhiDevice)
		: _rhiDevice(rhiDevice)
	{
		if (_rhiDevice != nullptr)
		{
			_commandQueue = _rhiDevice->createCommandQueue(ECommandQueueType::Copy);
			_commandPool = _rhiDevice->createCommandPool(ECommandQueueType::Copy, 1);
			
			RhiFenceDesc fenceDesc;
			fenceDesc._initialValue = 0;
			_completionFence = _rhiDevice->createFence(fenceDesc);
			
			RhiBufferDesc stagingBufferDesc;
			stagingBufferDesc._dimension = EResourceDimension::Buffer;
			stagingBufferDesc._width = kRhiStagingBufferSize;
			
			_stagingBuffer = _rhiDevice->createBuffer(stagingBufferDesc, EHeapType::Upload);
			_stagingBufferMappedData = static_cast<byte*>(_stagingBuffer->map());
		}
	}

	RhiUploadManager::~RhiUploadManager()
	{
		if (_completionFence != nullptr && _nextFenceValue > 1
			&& _completionFence->getCompletedValue() < _nextFenceValue - 1)
			_completionFence->waitForSignal(kInvalidUint64);
	}

	RhiUploadTicket RhiUploadManager::requestBufferUpload(
		IRhiBuffer* defaultBuffer
		, const void* data
		, uint64 sizeInBytes
		, uint64 destinationOffset
	)
	{
		if (_rhiDevice == nullptr || _commandQueue == nullptr || _commandPool == nullptr || _completionFence == nullptr || _stagingBuffer == nullptr)
		{
			KEYH_ASSERT(false, "Buffer uploads require an initialized RHI device, copy queue, command pool, completion fence, and staging buffer.");
			return RhiUploadTicket();
		}

		if (defaultBuffer == nullptr)
		{
			KEYH_ASSERT(false, "The source Upload buffer must not be null.");
			return RhiUploadTicket();
		}

		if (defaultBuffer->isValid() == false)
		{
			KEYH_ASSERT(false, "The source Upload buffer must be valid before requesting an upload.");
			return RhiUploadTicket();
		}

		if (defaultBuffer->getHeapType() != EHeapType::Default)
		{
			KEYH_ASSERT(false, "The source buffer must use an Upload heap.");
			return RhiUploadTicket();
		}

		const RhiBufferDesc& defaultDesc = defaultBuffer->getDesc();
		if (defaultDesc._dimension != EResourceDimension::Buffer)
		{
			KEYH_ASSERT(false, "The resource must have Buffer dimension.");
			return RhiUploadTicket();
		}

		if (sizeInBytes == 0
			|| destinationOffset > defaultDesc._width
			|| sizeInBytes > defaultDesc._width - destinationOffset)
		{
			KEYH_ASSERT(false, "The requested copy size must fit within the source buffers.");
			return RhiUploadTicket();
		}

		reclaimCompletedUploads();
		const uint64 usedSize = _stagingBufferHead - _stagingBufferTail;
		if (usedSize > kRhiStagingBufferSize || sizeInBytes > kRhiStagingBufferSize - usedSize)
		{
			KEYH_ASSERT(false, "Upload size must fit in the staging ring's free space; submit pending uploads and retry after GPU completion.");
			return RhiUploadTicket();
		}

		// Copy the data into the staging buffer at the current head offset.
		memcpy(_stagingBufferMappedData + _stagingBufferHead, data, sizeInBytes);

		BufferUploadRequest request;
		request._defaultBuffer = defaultBuffer;
		request._sizeInBytes = sizeInBytes;
		request._destinationOffset = destinationOffset;
		request._stagingBufferOffset = _stagingBufferHead;
		_stagingBufferHead = (_stagingBufferHead + sizeInBytes) % kRhiStagingBufferSize;

		_pendingUploads.push_back(request);

		return RhiUploadTicket(this, _nextFenceValue);
	}

	void RhiUploadManager::submitUploads()
	{
		reclaimCompletedUploads();

		if (_pendingUploads.empty())
			return;

		_commandPool->update();
		IRhiCommandList* commandList = _commandPool->requestCommandList();
		if (commandList == nullptr)
			return;

		commandList->begin();

		Vector<RhiResourceBarrier> beginResourceBarriers;
		beginResourceBarriers.reserve(_pendingUploads.size());
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			beginResourceBarriers.push_back(RhiResourceBarrier::transitionBuffer(request._defaultBuffer, EResourceState::Common, EResourceState::CopyDest));
		}
		commandList->resourceBarrier(beginResourceBarriers.data(), static_cast<uint32>(beginResourceBarriers.size()));

		for (const BufferUploadRequest& request : _pendingUploads)
		{
			const bool isWrapAround = request._stagingBufferOffset + request._sizeInBytes > kRhiStagingBufferSize;
			const uint64 copySize = isWrapAround ? kRhiStagingBufferSize - request._stagingBufferOffset : request._sizeInBytes;

			commandList->copyBuffer(request._defaultBuffer, request._destinationOffset,
				_stagingBuffer.get(), request._stagingBufferOffset, copySize);

			if (isWrapAround)
			{
				const uint64 remainingSize = request._sizeInBytes - copySize;
				commandList->copyBuffer(request._defaultBuffer, request._destinationOffset + copySize,
					_stagingBuffer.get(), 0, remainingSize);
			}
		}

		Vector<RhiResourceBarrier> endResourceBarriers;
		endResourceBarriers.reserve(_pendingUploads.size());
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			endResourceBarriers.push_back(RhiResourceBarrier::transitionBuffer(request._defaultBuffer, EResourceState::CopyDest, EResourceState::Common));
		}
		commandList->resourceBarrier(endResourceBarriers.data(), static_cast<uint32>(endResourceBarriers.size()));

		commandList->end();

		const IRhiCommandList* submittedLists[] = { commandList };
		const uint64 completionValue = _nextFenceValue++;
		_commandQueue->executeCommandLists(submittedLists, 1, _completionFence.get(), completionValue);
		_commandPool->returnCommandList(commandList, _completionFence.get(), completionValue);

		SubmittedUpload submittedUpload;
		submittedUpload._endOffset = _stagingBufferHead;
		submittedUpload._completionValue = completionValue;
		_submittedUploads.push_back(submittedUpload);

		_pendingUploads.clear();
		return;
	}

	// Remove completed uploads from the submitted list and advance the staging buffer tail.
	void RhiUploadManager::reclaimCompletedUploads()
	{
		if (_completionFence == nullptr || _submittedUploads.empty())
			return;

		const uint64 completedValue = _completionFence->getCompletedValue();
		size_t completedCount = 0;
		while (completedCount < _submittedUploads.size()
			&& _submittedUploads[completedCount]._completionValue <= completedValue)
		{
			_stagingBufferTail = _submittedUploads[completedCount]._endOffset;
			++completedCount;
		}

		if (completedCount == 0)
			return;

		const size_t remainingCount = _submittedUploads.size() - completedCount;
		for (size_t index = 0; index < remainingCount; ++index)
			_submittedUploads[index] = _submittedUploads[index + completedCount];
		_submittedUploads.resize(remainingCount);
	}

	bool RhiUploadManager::isUploadComplete(uint64 completionValue) const
	{
		return completionValue != 0 && completionValue < _nextFenceValue
			&& _completionFence.get() != nullptr && _completionFence->getCompletedValue() >= completionValue;
	}
}
