#include "RhiSystemPch.h"
#include "RhiUploadManager.h"
#include "IRhiDevice.h"
#include "IRhiCommandQueue.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "IRhiFence.h"
#include "IRhiBuffer.h"
#include "IRhiTexture.h"
#include "RhiResourceTransition.h"

namespace keyh
{
	static constexpr uint64 kRhiStagingBufferPoolSize = 1024 * 1024;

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
			stagingBufferDesc._width = static_cast<uint32>(kRhiStagingBufferPoolSize);
			_stagingBuffer = _rhiDevice->createBuffer(stagingBufferDesc, EHeapType::Upload);
			if (_stagingBuffer != nullptr && _stagingBuffer->isValid())
			{
				_stagingBufferMappedData = static_cast<byte*>(_stagingBuffer->map());
				if (_stagingBufferMappedData != nullptr)
					_stagingBufferCapacity = kRhiStagingBufferPoolSize;
				else
					_stagingBuffer = nullptr;
			}
		}
	}

	RhiUploadManager::~RhiUploadManager()
	{
		if (_completionFence != nullptr && _nextFenceValue > 1
			&& _completionFence->getCompletedValue() < _nextFenceValue - 1)
			_completionFence->waitForSignal(kInvalidUint64);
		if (_stagingBufferMappedData != nullptr && _stagingBuffer != nullptr)
			_stagingBuffer->unmap();
		_stagingBufferMappedData = nullptr;
	}

	RhiUploadTicket RhiUploadManager::requestBufferUpload(
		IRhiBuffer* defaultBuffer
		, const void* data
		, uint64 sizeInBytes
		, uint64 destinationOffset
	)
	{
		if (_rhiDevice == nullptr || _commandQueue == nullptr || _commandPool == nullptr || _completionFence == nullptr)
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

		if (data == nullptr || sizeInBytes == 0
			|| destinationOffset > defaultDesc._width
			|| sizeInBytes > defaultDesc._width - destinationOffset)
		{
			KEYH_ASSERT(false, "The requested copy size must fit within the source buffers.");
			return RhiUploadTicket();
		}

		BufferUploadRequest request;
		if (allocateStagingBuffer(sizeInBytes, request._stagingBuffer, request._stagingBufferOffset) == false)
			return RhiUploadTicket();
		if (request._stagingBuffer != nullptr)
		{
			void* mappedData = request._stagingBuffer->map();
			if (mappedData == nullptr)
				return RhiUploadTicket();
			memcpy(mappedData, data, static_cast<size_t>(sizeInBytes));
			request._stagingBuffer->unmap();
		}
		else
			memcpy(_stagingBufferMappedData + request._stagingBufferOffset, data, static_cast<size_t>(sizeInBytes));

		request._defaultBuffer = defaultBuffer;
		request._sizeInBytes = sizeInBytes;
		request._destinationOffset = destinationOffset;

		_pendingUploads.push_back(keyh::move(request));

		return RhiUploadTicket(this, _nextFenceValue);
	}

	RhiUploadTicket RhiUploadManager::requestTextureUpload(
		IRhiTexture* texture
		, const void* data
		, const Vector<RhiTextureSubresourceData>& subresources
	)
	{
		if (_rhiDevice == nullptr || _commandQueue == nullptr || _commandPool == nullptr || _completionFence == nullptr)
		{
			KEYH_ASSERT(false, "Texture uploads require an initialized RHI device, copy queue, command pool, completion fence, and staging buffer.");
			return RhiUploadTicket();
		}

		if (texture == nullptr)
		{
			KEYH_ASSERT(false, "The source Upload texture must not be null.");
			return RhiUploadTicket();
		}

		if (texture->getDesc()._resourceStateFlags != EResourceStateFlag::Common)
		{
			KEYH_ASSERT(false, "The source Upload texture must be in Common state before requesting an upload.");
			return RhiUploadTicket();
		}

		TextureUploadRequest request;
		
		const uint64 uploadSize = texture->getUploadSizeInBytes();
		const Vector<RhiTextureFootprint>& footprints = texture->getUploadFootprints();

		if (uploadSize == 0 || uploadSize > UINT32_MAX || uploadSize > SIZE_MAX)
		{
			KEYH_ASSERT(false, "The source Upload texture must have a valid upload size.");
			return RhiUploadTicket();
		}

		if (footprints.size() != subresources.size())
		{
			KEYH_ASSERT(false, "The source Upload texture must have a matching number of footprints and subresources.");
			return RhiUploadTicket();
		}

		RhiBufferDesc stagingDesc;
		stagingDesc._dimension = EResourceDimension::Buffer;
		stagingDesc._width = static_cast<uint32>(uploadSize);
		request._stagingBuffer = _rhiDevice->createBuffer(stagingDesc, EHeapType::Upload);
		if (request._stagingBuffer == nullptr || request._stagingBuffer->isValid() == false)
			return RhiUploadTicket();

		byte* mappedData = static_cast<byte*>(request._stagingBuffer->map());
		if (mappedData == nullptr)
			return RhiUploadTicket();

		for (size_t index = 0; index < subresources.size(); ++index)
		{
			const RhiTextureSubresourceData& source = subresources[index];
			const RhiTextureFootprint& target = footprints[index];
			const byte* sourceData = static_cast<const byte*>(data) + source._offset;
			const uint64 targetSlicePitch = static_cast<uint64>(target._rowPitch) * target._rowCount;
			for (uint32 depth = 0; depth < target._depth; ++depth)
			{
				for (uint32 row = 0; row < target._rowCount; ++row)
				{
					memcpy(
						mappedData + target._offset + depth * targetSlicePitch + static_cast<uint64>(row) * target._rowPitch,
						sourceData + depth * source._slicePitch + row * source._rowPitch
						, static_cast<size_t>(target._rowSize)
					);
				}
			}
		}
		request._stagingBuffer->unmap();
		request._texture = texture;
		request._footprints = footprints;

		_pendingTextureUploads.push_back(keyh::move(request));
		return RhiUploadTicket(this, _nextFenceValue);
	}

	void RhiUploadManager::waitForUploads()
	{
		if (_completionFence == nullptr)
			return;
		// Complete the previous batch so the single copy command list can be reused.
		if (_nextFenceValue > 1)
			_completionFence->waitForSignal(kInvalidUint64);

		submitUploads();
		KEYH_ASSERT(_pendingUploads.empty() && _pendingTextureUploads.empty(),
			"All pending uploads must be submitted before their destination resources are destroyed.");
		if (_nextFenceValue > 1)
			_completionFence->waitForSignal(kInvalidUint64);
		reclaimCompletedUploads();
		if (_pendingUploads.empty() && _pendingTextureUploads.empty())
			_stagingBufferHead = 0;
	}

	void RhiUploadManager::submitUploads()
	{
		reclaimCompletedUploads();
		if (_pendingUploads.empty() && _pendingTextureUploads.empty())
			return;

		_commandPool->update();
		IRhiCommandList* commandList = _commandPool->requestCommandList();
		if (commandList == nullptr)
			return;

		commandList->begin();

		Vector<RhiResourceTransition> beginResourceTransitions;
		beginResourceTransitions.reserve(_pendingUploads.size());
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			beginResourceTransitions.push_back(RhiResourceTransition::transitionBuffer(request._defaultBuffer, EResourceStateFlag::Common, EResourceStateFlag::CopyDest));
		}
		commandList->transitionResources(beginResourceTransitions.data(), static_cast<uint32>(beginResourceTransitions.size()));

		for (const BufferUploadRequest& request : _pendingUploads)
		{
			IRhiBuffer* stagingBuffer = request._stagingBuffer != nullptr ? request._stagingBuffer.get() : _stagingBuffer.get();
			const uint64 stagingBufferOffset = request._stagingBuffer != nullptr ? 0 : request._stagingBufferOffset;
			commandList->copyBuffer(
				request._defaultBuffer
				, request._destinationOffset
				, stagingBuffer
				, stagingBufferOffset
				, request._sizeInBytes
			);
		}

		Vector<RhiResourceTransition> endResourceTransitions;
		endResourceTransitions.reserve(_pendingUploads.size());
		for (const BufferUploadRequest& request : _pendingUploads)
		{
			endResourceTransitions.push_back(RhiResourceTransition::transitionBuffer(request._defaultBuffer, EResourceStateFlag::CopyDest, EResourceStateFlag::Common));
		}
		commandList->transitionResources(endResourceTransitions.data(), static_cast<uint32>(endResourceTransitions.size()));

		// Copy queues access Common textures using implicit promotion and decay.
		for (const TextureUploadRequest& request : _pendingTextureUploads)
		{
			for (uint32 index = 0; index < static_cast<uint32>(request._footprints.size()); ++index)
				commandList->copyBufferToTexture(
					request._texture
					, index
					, request._stagingBuffer.get()
					, request._footprints[index]
				);
		}
		commandList->end();

		const IRhiCommandList* submittedLists[] = { commandList };
		const uint64 completionValue = _nextFenceValue++;
		_commandQueue->executeCommandLists(submittedLists, 1, _completionFence.get(), completionValue);
		_commandPool->returnCommandList(commandList, _completionFence.get(), completionValue);

		for (BufferUploadRequest& request : _pendingUploads)
		{
			if (request._stagingBuffer != nullptr)
			{
				SubmittedUpload submitted;
				submitted._stagingBuffer = keyh::move(request._stagingBuffer);
				submitted._completionValue = completionValue;
				_submittedUploads.push_back(keyh::move(submitted));
			}
		}
		for (TextureUploadRequest& request : _pendingTextureUploads)
		{
			if (request._stagingBuffer != nullptr)
			{
				SubmittedUpload submitted;
				submitted._stagingBuffer = keyh::move(request._stagingBuffer);
				submitted._completionValue = completionValue;
				_submittedUploads.push_back(keyh::move(submitted));
			}
		}
		_pendingUploads.clear();
		_pendingTextureUploads.clear();
		return;
	}

	bool RhiUploadManager::allocateStagingBuffer(
		uint64 sizeInBytes
		, Ptr<IRhiBuffer>& temporaryBuffer
		, uint64& offset
	)
	{
		temporaryBuffer = nullptr;
		offset = 0;
		if (sizeInBytes == 0 || sizeInBytes > UINT32_MAX)
			return false;

		if (_stagingBuffer != nullptr && _stagingBufferMappedData != nullptr && sizeInBytes <= _stagingBufferCapacity)
		{
			if (_stagingBufferHead > _stagingBufferCapacity)
			{
				KEYH_ASSERT(false, "The staging buffer pool head must remain within the pool capacity.");
				return false;
			}

			if (sizeInBytes <= _stagingBufferCapacity - _stagingBufferHead)
			{
				offset = _stagingBufferHead;
				_stagingBufferHead += sizeInBytes;
				return true;
			}
		}

		RhiBufferDesc stagingBufferDesc;
		stagingBufferDesc._dimension = EResourceDimension::Buffer;
		stagingBufferDesc._width = static_cast<uint32>(sizeInBytes);
		temporaryBuffer = _rhiDevice->createBuffer(stagingBufferDesc, EHeapType::Upload);
		return temporaryBuffer != nullptr && temporaryBuffer->isValid();
	}

	void RhiUploadManager::reclaimCompletedUploads()
	{
		if (_completionFence == nullptr)
			return;
		const uint64 completedValue = _completionFence->getCompletedValue();
		size_t remainingCount = 0;
		for (size_t index = 0; index < _submittedUploads.size(); ++index)
		{
			if (_submittedUploads[index]._completionValue > completedValue)
			{
				if (remainingCount != index)
					_submittedUploads[remainingCount] = keyh::move(_submittedUploads[index]);
				++remainingCount;
			}
		}
		_submittedUploads.resize(remainingCount);
	}

	bool RhiUploadManager::isUploadComplete(uint64 completionValue) const
	{
		return completionValue != 0 && completionValue < _nextFenceValue
			&& _completionFence.get() != nullptr && _completionFence->getCompletedValue() >= completionValue;
	}
}
