#include "RhiSystemPch.h"
#include "RhiUploadManager.h"
#include "IRhiDevice.h"
#include "IRhiCommandQueue.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "IRhiFence.h"

namespace keyh
{
	RhiUploadManager::RhiUploadManager(IRhiDevice* rhiDevice)
		: _rhiDevice(rhiDevice)
	{
		if (_rhiDevice != nullptr)
		{
			_commandQueue = _rhiDevice->createCommandQueue(ECommandQueueType::Direct);
			_commandPool = _rhiDevice->createCommandPool(ECommandQueueType::Direct, 1);
			RhiFenceDesc fenceDesc;
			fenceDesc._initialValue = 0;
			_completionFence = _rhiDevice->createFence(fenceDesc);
		}
	}

	RhiUploadManager::~RhiUploadManager()
	{}

	Ptr<IRhiBuffer> RhiUploadManager::uploadBuffer(const void* data, uint32 sizeInBytes, EResourceState finalState)
	{
		_mutex.lock();
		Ptr<IRhiBuffer> result = uploadBufferLocked(data, sizeInBytes, finalState);
		_mutex.unlock();
		return result;
	}

	Ptr<IRhiBuffer> RhiUploadManager::uploadBufferLocked(const void* data, uint32 sizeInBytes, EResourceState finalState)
	{
		if (_rhiDevice == nullptr || data == nullptr || sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Buffer upload requires an initialized manager, non-null data, and a nonzero size.");
			return {};
		}

		RhiBufferDesc uploadDesc;
		uploadDesc._width = sizeInBytes;
		uploadDesc._dimension = EResourceDimension::Buffer;
		Ptr<IRhiBuffer> uploadBuffer = _rhiDevice->createBuffer(uploadDesc, EHeapType::Upload);
		if (uploadBuffer == nullptr)
			return {};

		void* mappedData = uploadBuffer->map();
		if (mappedData == nullptr)
			return {};
		memcpy(mappedData, data, sizeInBytes);
		uploadBuffer->unmap();

		RhiBufferDesc defaultDesc = uploadDesc;
		defaultDesc._resourceStateFlags = EResourceState::CopyDest;
		Ptr<IRhiBuffer> defaultBuffer = _rhiDevice->createBuffer(defaultDesc, EHeapType::Default);
		if (defaultBuffer == nullptr)
			return {};

		_commandPool->update();
		IRhiCommandList* commandList = _commandPool->requestCommandList();
		if (commandList == nullptr)
		{
			KEYH_ASSERT(false, "A command list must be available before starting a buffer upload.");
			return {};
		}

		commandList->begin();
		commandList->copyBuffer(defaultBuffer.get(), 0, uploadBuffer.get(), 0, sizeInBytes);
		if (finalState != EResourceState::CopyDest)
		{
			const RhiResourceBarrier barrier = RhiResourceBarrier::transitionBuffer(
				defaultBuffer.get(), EResourceState::CopyDest, finalState);
			commandList->resourceBarrier(&barrier, 1);
		}
		commandList->end();

		const IRhiCommandList* submittedLists[] = { commandList };
		const uint64 completionValue = _nextFenceValue++;
		_commandQueue->executeCommandLists(submittedLists, 1, _completionFence.get(), completionValue);
		_commandPool->returnCommandList(commandList, _completionFence.get(), completionValue);
		_completionFence->waitForSignal(kInvalidUint64);
		if (_completionFence->getCompletedValue() < completionValue)
		{
			KEYH_ASSERT(false, "Buffer upload must complete before the Default buffer is returned.");
			return {};
		}
		_commandPool->update();
		return defaultBuffer;
	}
}
