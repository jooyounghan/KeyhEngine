#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
	{
		for (uint32 i = 0; i < kMaxEmitterDataCount; ++i)
		{
			_emitterDataList[i] = nullptr;
		}

		_emitterDataIndexQueue.reserve(kMaxEmitterDataCount);
		for (uint32 i = 0; i < kMaxEmitterDataCount; ++i)
		{
			_emitterDataIndexQueue.push(i);
		}

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(_emitterVariableDataList);
		_emitterVariableDataBuffer = RhiAsyncBindlessBuffer(rhiDevice, uploadManager, bufferDesc);
	}

	void EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		uint32 emitterDataIndex = kInvalidUint32;
		{
			LockGuard lock(_mutex);
			KEYH_ASSERT(_emitterDataIndexQueue.size() > 0, "Maximum emitter count exceeded.");
			emitterDataIndex = _emitterDataIndexQueue.back();
			_emitterDataList[emitterDataIndex] = resource;
			_emitterDataIndexQueue.pop();
		}
		resource->_emitterDataIndex = emitterDataIndex;
	}

	void EmitterResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		uint32 emitterDataIndex = resource->_emitterDataIndex;
		KEYH_ASSERT(emitterDataIndex != kInvalidUint32, "Emitter is not allocated.");
		{
			LockGuard lock(_mutex);
			_emitterDataList[emitterDataIndex] = resource;
			_emitterDataIndexQueue.push(emitterDataIndex);
		}
		resource->_emitterDataIndex = kInvalidUint32;
	}

	void EmitterResourceManager::updateEmitterDataBuffer()
	{
		for (uint32 emitterDataIndex = 0; emitterDataIndex < kMaxEmitterDataCount; ++emitterDataIndex)
		{
			const EmitterData* emitterData = _emitterDataList[emitterDataIndex];
			if (emitterData == nullptr)
				continue;

			emitterData;
		}

		_emitterVariableDataBuffer.update(&_emitterVariableDataList[0], sizeof(_emitterVariableDataList));

	}
}
