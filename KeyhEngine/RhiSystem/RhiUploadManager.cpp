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
		, uint64 sizeInBytes
		, uint64 destinationOffset = 0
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

		BufferUploadRequest request;
		request._defaultBuffer = defaultBuffer;
		request._sizeInBytes = sizeInBytes;
		request._destinationOffset = destinationOffset;
		request._stagingBufferOffset = _stagingBufferHead;
		_stagingBufferHead += sizeInBytes;
		_stagingBufferHead = _stagingBufferHead % kRhiStagingBufferSize;

		_pendingUploads.push_back(request);

		return RhiUploadTicket(this, _nextFenceValue);
	}

	void RhiUploadManager::submitUploads()
	{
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

		uint64 stagingBufferTail = _stagingBufferTail;
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			const bool isWrapAround = request._stagingBufferOffset + request._sizeInBytes > kRhiStagingBufferSize;
			const uint64 copySize = isWrapAround ? kRhiStagingBufferSize - request._stagingBufferOffset : request._sizeInBytes;

			commandList->copyBuffer(request._defaultBuffer, request._destinationOffset,
				_stagingBuffer.get(), request._stagingBufferOffset, copySize);
			stagingBufferTail = (request._stagingBufferOffset + copySize) % kRhiStagingBufferSize;

			if (isWrapAround)
			{
				const uint64 remainingSize = request._sizeInBytes - copySize;
				commandList->copyBuffer(request._defaultBuffer, request._destinationOffset + copySize,
					_stagingBuffer.get(), 0, remainingSize);
				stagingBufferTail = remainingSize;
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
		_pendingUploads.clear();

		_stagingBufferTail = stagingBufferTail;

		return;
	}

	bool RhiUploadManager::isUploadComplete(uint64 completionValue) const
	{
		return completionValue != 0 && completionValue < _nextFenceValue
			&& _completionFence.get() != nullptr && _completionFence->getCompletedValue() >= completionValue;
	}
}
