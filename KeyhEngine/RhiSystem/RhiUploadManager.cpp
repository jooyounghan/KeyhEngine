#include "RhiSystemPch.h"
#include "RhiUploadManager.h"
#include "IRhiDevice.h"
#include "IRhiCommandQueue.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "IRhiFence.h"
#include "IRhiBuffer.h"

namespace keyh
{
	bool RhiUploadTicket::isComplete() const
	{
		return isValid() && _manager->isUploadComplete(_completionValue);
	}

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
		}
	}

	RhiUploadManager::~RhiUploadManager()
	{
		if (_completionFence != nullptr && _nextFenceValue > 1
			&& _completionFence->getCompletedValue() < _nextFenceValue - 1)
			_completionFence->waitForSignal(kInvalidUint64);
	}

	RhiUploadTicket RhiUploadManager::requestBufferUpload(
		IRhiBuffer* uploadBuffer
		, IRhiBuffer* defaultBuffer
		, uint64 sizeInBytes
		, uint64 destinationOffset
		, uint64 sourceOffset
	)
	{
		if (_rhiDevice == nullptr || _commandQueue == nullptr || _commandPool == nullptr || _completionFence == nullptr
			|| uploadBuffer == nullptr || defaultBuffer == nullptr || uploadBuffer == defaultBuffer)
		{
			KEYH_ASSERT(false, "A buffer upload request requires an initialized manager and distinct valid Upload and Default buffers.");
			return RhiUploadTicket();
		}

		const RhiBufferDesc& uploadDesc = uploadBuffer->getDesc();
		const RhiBufferDesc& defaultDesc = defaultBuffer->getDesc();

		if (uploadBuffer->isValid() == false || defaultBuffer->isValid() == false
			|| uploadBuffer->getHeapType() != EHeapType::Upload || defaultBuffer->getHeapType() != EHeapType::Default
			|| uploadDesc._dimension != EResourceDimension::Buffer || defaultDesc._dimension != EResourceDimension::Buffer
			|| sizeInBytes == 0
			|| sourceOffset > uploadDesc._width || sizeInBytes > uploadDesc._width - sourceOffset
			|| destinationOffset > defaultDesc._width || sizeInBytes > defaultDesc._width - destinationOffset
			|| defaultDesc._resourceStateFlags != EResourceState::CopyDest)
		{
			KEYH_ASSERT(false, "The requested copy range must fit in valid Upload and CopyDest Default buffers.");
			return RhiUploadTicket();
		}

		BufferUploadRequest request;
		request._uploadBuffer = uploadBuffer;
		request._defaultBuffer = defaultBuffer;
		request._sizeInBytes = sizeInBytes;
		request._destinationOffset = destinationOffset;
		request._sourceOffset = sourceOffset;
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
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			commandList->copyBuffer(request._defaultBuffer, request._destinationOffset,
				request._uploadBuffer, request._sourceOffset, request._sizeInBytes);
		}
		commandList->end();

		const IRhiCommandList* submittedLists[] = { commandList };
		const uint64 completionValue = _nextFenceValue++;
		_commandQueue->executeCommandLists(submittedLists, 1, _completionFence.get(), completionValue);
		_commandPool->returnCommandList(commandList, _completionFence.get(), completionValue);
		_pendingUploads.clear();

		return;
	}

	bool RhiUploadManager::isUploadComplete(uint64 completionValue) const
	{
		return completionValue != 0 && completionValue < _nextFenceValue
			&& _completionFence.get() != nullptr && _completionFence->getCompletedValue() >= completionValue;
	}
}
