#include "RenderSystemPch.h"
#include "EmitterContext.h"

#include "Emitter.h"
#include "EmitterData.h"

namespace keyh
{
    EmitterContext::EmitterContext(
        IRhiDevice* rhiDevice
        , RhiUploadManager* uploadManager
    )
    {
		RhiBufferDesc bufferDesc;
        bufferDesc._dimension = EResourceDimension::Buffer;

        bufferDesc._width = sizeof(_emitterConstantData);
        _emitterConstantDataBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);

		bufferDesc._width = sizeof(_emitterSimulationData);
		_emitterSimulationDataBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);

		bufferDesc._width = sizeof(_emitterBlockData);
        _emitterBlockBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);

        bufferDesc._width = sizeof(ParticleBlockData) * kMaxEmitterCount;
        bufferDesc._resourceFlags = EResourceFlag::UnorderedAccess;
        _particleBlockBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
        _particleBlockBufferPrev = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
    }

    EmitterContext::~EmitterContext()
    {}

    void EmitterContext::registerEmitter(Emitter * emitter)
    {
        const EmitterData* data = emitter->getEmitterData();
        const uint32_t index = data->getEmitterDataIndex();
        const uint32_t mutexIndex = index % kEmitterEntryMutexCount;

        Mutex& mutex = _emitterEntryMutexList[mutexIndex];

        EmitterEntry& entry = _emitterEntryList[index];
        {
			LockGuard lock(mutex);
			if (entry._emitterData != nullptr && entry._emitterData != data)
			{
				KEYH_ASSERT_DEV(false, "EmitterData mismatch for the same index.");
				return;
			}

            entry._emitterData = data;
            entry._emitterList.push_back(emitter);
        }
    }

    void EmitterContext::unregisterEmitter(Emitter* emitter)
    {
        const EmitterData* data = emitter->getEmitterData();
        const uint32_t index = data->getEmitterDataIndex();
        const uint32_t mutexIndex = index % kEmitterEntryMutexCount;

        Mutex& mutex = _emitterEntryMutexList[mutexIndex];

        EmitterEntry& entry = _emitterEntryList[index];
        {
            LockGuard lock(mutex);
            if (entry._emitterData != nullptr && entry._emitterData != data)
            {
                KEYH_ASSERT_DEV(false, "EmitterData mismatch for the same index.");
                return;
            }

            size_t findIndex = kInvalidSizeT;
			const size_t emitterCount = entry._emitterList.size();
            for (size_t i = 0; i < emitterCount; ++i)
            {
                if (entry._emitterList[i] == emitter)
                {
                    findIndex = i;
                    break;
                }
            }

			if (findIndex == kInvalidSizeT)
			{
				KEYH_ASSERT_DEV(false, "Emitter not found in the entry list.");
				return;
			}

            entry._emitterList.erase(findIndex);

			if (entry._emitterList.size() == 0)
			{
				entry._emitterData = nullptr;
				entry._isInitialized = false;
			}
        }
    }

    void EmitterContext::updateEmitterBuffer()
    {
		bool needToUpdateEmitterDataBuffer = false;
        uint16 emitterBlockOffset = 0;

        for (uint32 emitterDataIndex = 0; emitterDataIndex < kMaxEmitterDataCount; ++emitterDataIndex)
		{
			EmitterEntry& entry = _emitterEntryList[emitterDataIndex];

			const EmitterData* emitterData = entry._emitterData;
            if (emitterData == nullptr)
				continue;

            if (entry._isInitialized == false)
            {
                EmitterConstantData& emitterConstantData = _emitterConstantData[emitterDataIndex];
				emitterConstantData._renderMaterialBindlessIndex = kInvalidUint32/*emitterData->getRenderMaterialBindlessIndex()*/;
				emitterConstantData._simulationMaterialBindlessIndex = kInvalidUint32/*emitterData->getSimulationMaterialBindlessIndex()*/;

                EmitterSimulationData& emitterSimulationData = _emitterSimulationData[emitterDataIndex];

				needToUpdateEmitterDataBuffer = true;
                entry._isInitialized = true;
            }


			for (Emitter* emitter : entry._emitterList)
			{
				if (emitterBlockOffset >= kMaxEmitterCount)
				{
					KEYH_ASSERT(false, "The registered emitter count exceeds the particle block capacity.");
					return;
				}
				const uint16 prevBlockOffset = emitter->_emitterBlockIndex;
                emitter->_emitterBlockIndex = emitterBlockOffset;

				EmitterBlockData& blockData = _emitterBlockData[emitterBlockOffset];
                blockData._position = emitter->_position;
                blockData._rotation = emitter->_rotation;
                blockData._scale = emitter->_scale;
				blockData._spawnRatio = emitter->_spawnRatio;

				blockData._emitterDataIndex = emitterDataIndex;
                blockData._particleBlockOffsetPrev = prevBlockOffset;
                blockData._particleBlockOffset = emitter->_emitterBlockIndex;
                emitterBlockOffset++;
			}
		}

		if (needToUpdateEmitterDataBuffer)
		{
			_emitterConstantDataBuffer.update(_emitterConstantData, sizeof(_emitterConstantData));
			_emitterSimulationDataBuffer.update(_emitterSimulationData, sizeof(_emitterSimulationData));
		}

		_emitterBlockBuffer.update(_emitterBlockData, sizeof(_emitterBlockData));
    }
    
    void EmitterContext::swapBuffers()
    {
        MemoryUtil::swap(_particleBlockBuffer, _particleBlockBufferPrev);
    }
}
