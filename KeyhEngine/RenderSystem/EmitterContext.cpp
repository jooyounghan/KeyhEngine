#include "RenderSystemPch.h"
#include "EmitterContext.h"

#include "Emitter.h"
#include "EmitterData.h"
#include "Material.h"
#include "IRhiPipelineObject.h"

namespace keyh
{
    EmitterContext::EmitterContext(
        IRhiDevice* rhiDevice
        , RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
    )
		: _pipelineManager(pipelineManager)
		, _emitterIndexGenerator(kMaxEmitterCount)
    {
		KEYH_ASSERT(rhiDevice != nullptr, "EmitterContext requires an RHI device at construction.");
		KEYH_ASSERT(uploadManager != nullptr, "EmitterContext requires an upload manager at construction.");
		KEYH_ASSERT(_pipelineManager != nullptr, "EmitterContext requires a pipeline manager at construction.");

		RhiBufferDesc bufferDesc;

		// Constant Buffer
		{
	        bufferDesc._dimension = EResourceDimension::Buffer;
			bufferDesc._width = sizeof(_emitterConstantData);
			_emitterConstantDataBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);

			bufferDesc._width = sizeof(_emitterBlockConstantData);
			_emitterBlockConstantDataBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);

			bufferDesc._width = sizeof(_emitterBlockData);
			_emitterBlockBuffer = RhiAsyncBuffer(rhiDevice, uploadManager, bufferDesc);
		}

		// UAV
		{
			bufferDesc._resourceFlags = EResourceFlag::UnorderedAccess;

			bufferDesc._width = sizeof(ParticleBlockData) * kMaxEmitterCount;
			_particleBlockBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
			_particleBlockBufferPrev = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

			bufferDesc._width = sizeof(EffectCounter);
			_effectCounterBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

			bufferDesc._width = sizeof(EffectSimulationWorkListRange) * kMaxEmitterCount;
			_simulationWorkListRangeBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

			bufferDesc._width = sizeof(EmitterWorkList) * (kMaxParticleCount / kParticleUpdateGroupThreadCount);
			_simulationWorkListBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
			_renderWorkListBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

			bufferDesc._width = sizeof(ParticleData) * kMaxParticleCount;
			_particleDataBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
			_particleDataBufferPrev = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		}
    }

    EmitterContext::~EmitterContext()
    {}

    void EmitterContext::registerEmitter(Emitter * emitter)
    {
        const EmitterData* data = emitter->getEmitterData();
        const SafeIndexHandle& indexHandle = data->getEmitterDataIndex();
		const uint32 index = indexHandle.getIndex();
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

			// Register the simulation group if the emitter has a simulation material
			const Material* simulationMaterial = data->getSimulationMaterial();
			if (simulationMaterial == nullptr)
			{
				KEYH_ASSERT_DEV(false, "Emitters must have a simulation material to be registered.");
				return;
			}

			const EffectSimulationKey simulationKey = emitter->getSimulationCommandKey();
			const uint32 shardIndex = simulationKey % kEmitterEntryMutexCount;
			EmitterSimulationGroupShard& shard = _simulationGroupShards[shardIndex];
			{
				LockGuard simulationLock(shard._mutex);
				EmitterSimulationEntry& group = shard._groups[simulationKey];
				const FlyweightStringA& materialName = simulationMaterial->getMaterialName();
				if (group._emitterCount != 0 && group._materialName != materialName)
				{
					KEYH_ASSERT(false, "Emitters sharing a simulation key must use the same simulation material.");
					return;
				}
				group._materialName = materialName;
				++group._emitterCount;
			}

            entry._emitterData = data;
            entry._emitterList.push_back(emitter);
        }
    }

    void EmitterContext::unregisterEmitter(Emitter* emitter)
    {
        const EmitterData* data = emitter->getEmitterData();
        const SafeIndexHandle& indexHandle = data->getEmitterDataIndex();
        const uint32 index = indexHandle.getIndex();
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

			// Unregister the simulation group if the emitter has a simulation material
			const Material* simulationMaterial = data->getSimulationMaterial();
			if (simulationMaterial == nullptr)
			{
				KEYH_ASSERT_DEV(false, "Emitters must have a simulation material to be unregistered.");
				return;
			}

			const EffectSimulationKey simulationKey = emitter->getSimulationCommandKey();
			const uint32 shardIndex = simulationKey % kEmitterEntryMutexCount;
			EmitterSimulationGroupShard& shard = _simulationGroupShards[shardIndex];

			{
				LockGuard simulationLock(shard._mutex);
				EmitterSimulationGroupMap::FindResult group = shard._groups.find(simulationKey);
				EmitterSimulationEntry* groupEntry = group.value();
				if (group.isFound() == false || groupEntry->_emitterCount == 0)
				{
					KEYH_ASSERT_DEV(false, "The simulation key must remain unchanged between registerEmitter and unregisterEmitter.");
					return;
				}
				uint32& emitterCount = groupEntry->_emitterCount;
				--emitterCount;
				if (emitterCount == 0)
					shard._groups.remove(simulationKey);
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
		bool needToUpdateEmitterConstantDataBuffer = false;
		bool needToUpdateEmitterBlockConstantBuffer = false;

        uint16 emitterBlockOffset = 0;

        for (uint16 emitterDataIndex = 0; emitterDataIndex < kMaxEmitterDataCount; ++emitterDataIndex)
		{
			EmitterEntry& entry = _emitterEntryList[emitterDataIndex];

			const EmitterData* emitterData = entry._emitterData;
            if (emitterData == nullptr)
				continue;

			const EmitterSpawnData& emitterSpawnData = emitterData->getEmitterSpawnData();

            if (entry._isInitialized == false || emitterSpawnData.isDirty())
            {
                EmitterConstantData& emitterConstantData = _emitterConstantData[emitterDataIndex];
				emitterConstantData._spawnStatus = EmitterSpawnStatus::None;
				setFlag(emitterConstantData._spawnStatus, EmitterSpawnStatus::IsInfinite, emitterSpawnData.isInfiniteLoop());
				setFlag(emitterConstantData._spawnStatus, EmitterSpawnStatus::IsInfiniteParticle, emitterSpawnData.isInfiniteParticle());
				setFlag(emitterConstantData._spawnStatus, EmitterSpawnStatus::IsFirstSpawnDelayed, emitterSpawnData._isFirstSpawnDelayed);

				emitterConstantData._spawnCountMin = emitterSpawnData._spawnCountRange._x;
				emitterConstantData._spawnCountMax = emitterSpawnData._spawnCountRange._y;

				emitterConstantData._spawnTermMin = emitterSpawnData._spawnTermRange._x;
				emitterConstantData._spawnTermMax = emitterSpawnData._spawnTermRange._y;

				emitterConstantData._spawnDelayMin = emitterSpawnData._spawnDelayRange._x;
				emitterConstantData._spawnDelayMax = emitterSpawnData._spawnDelayRange._y;

				emitterConstantData._particleLifeTimeMin = emitterSpawnData._particleLifeTimeRange._x;
				emitterConstantData._particleLifeTimeMax = emitterSpawnData._particleLifeTimeRange._y;

				emitterConstantData._loopCount_spawnType =
					(static_cast<uint8>(emitterSpawnData._loopCount) << 8) |
					(static_cast<uint8>(emitterSpawnData._spawnType));

				emitterConstantData._geometryType_spawnVolumeType =
					(static_cast<uint8>(emitterSpawnData._geometryType) << 8) |
					(static_cast<uint8>(emitterSpawnData._spawnVolumeType));

				emitterConstantData._limitParticleCount = emitterSpawnData.calcLimitParticleCount();

				needToUpdateEmitterConstantDataBuffer = true;
				entry._isInitialized = true;
            }


			for (Emitter* emitter : entry._emitterList)
			{
				if (emitterBlockOffset >= kMaxEmitterCount)
				{
					KEYH_ASSERT(false, "The registered emitter count exceeds the particle block capacity.");
					return;
				}

				if (emitter->isAllocated() == false || emitterSpawnData.isDirty())
				{
					if (emitter->isAllocated() == false)
						emitter->_emitterIndex = _emitterIndexGenerator.allocateIndex();

					const uint32 emitterIndex = emitter->_emitterIndex.getIndex();

					EmitterBlockConstantData& emitterBlockConstantData = _emitterBlockConstantData[emitterIndex];

					emitterBlockConstantData._emitterRandomSeed = emitter->getEmitterRandomSeed();

					emitterBlockConstantData._simulationCommandKey = emitter->getSimulationCommandKey();
					emitterBlockConstantData._renderCommandKey = /*emitter->getRenderCommandKey()*/kInvalidUint32;

					needToUpdateEmitterBlockConstantBuffer = true;
				}

				const uint16 prevBlockOffset = emitter->_emitterBlockDataIndex;
                emitter->_emitterBlockDataIndex = emitterBlockOffset;

				EmitterBlockData& blockData = _emitterBlockData[emitterBlockOffset];
				blockData._position = emitter->_position;
                blockData._rotation = emitter->_rotation;
                blockData._scale = emitter->_scale;

				blockData._spawnRatio = emitter->_spawnRatio;
				if (emitterSpawnData._spawnType == EmitterSpawnType::SpawnByTime)
				{
					blockData._elapsedTime = emitter->getElapsedTime();
				}
				else
				{
					blockData._elapsedTime = emitter->getAccumulatedDistance();
				}
                blockData._particleBlockOffsetPrev = prevBlockOffset;
                blockData._particleBlockOffset = emitterBlockOffset;

				blockData._emitterIndex = emitter->_emitterIndex.getIndex();
				blockData._emitterDataIndex = emitterDataIndex;
				blockData._emitterBlockStatus = EmitterBlockStatus::None;
				setFlag(blockData._emitterBlockStatus, EmitterBlockStatus::IsInitialized, prevBlockOffset != kInvalidUint16);

                emitterBlockOffset++;
			}
		}

		if (needToUpdateEmitterConstantDataBuffer)
		{
			_emitterConstantDataBuffer.update(_emitterConstantData, sizeof(_emitterConstantData));
		}

		if (needToUpdateEmitterBlockConstantBuffer)
		{
			_emitterBlockConstantDataBuffer.update(_emitterBlockConstantData, sizeof(_emitterBlockConstantData));
		}

		_emitterBlockBuffer.update(_emitterBlockData, sizeof(_emitterBlockData));
    }

    void EmitterContext::updateParticleBlockGpu(IRhiCommandList* commandList)
    {
		if (commandList == nullptr)
		{
			KEYH_ASSERT(false, "Particle block updates require a non-null command list.");
			return;
		}
		KEYH_ASSERT_DEV(commandList->getQueueType() == ECommandQueueType::Direct
			|| commandList->getQueueType() == ECommandQueueType::Compute, "Particle block updates require a Direct or Compute command list.");

		IRhiBuffer* emitterConstantData =				_emitterConstantDataBuffer.getBuffer();
		IRhiBuffer* emitterBlockConstantDataBuffer =	_emitterBlockConstantDataBuffer.getBuffer();
		IRhiBuffer* emitterBlockBuffer	=				_emitterBlockBuffer.getBuffer();

		IRhiBuffer* particleBlockBuffer = _particleBlockBuffer.get();
		IRhiBuffer* particleBlockBufferPrev = _particleBlockBufferPrev.get();
		IRhiBuffer* effectCounterBuffer = _effectCounterBuffer.get();
		static const FlyweightStringA pipelineName("EffectUpdateParticleBlock");
		static const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);
		const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
		if (pipelineObject == nullptr)
		{
			KEYH_ASSERT(false, "Particle block updates require the EffectUpdateParticleBlock compute pipeline.");
			return;
		}
		KEYH_ASSERT_DEV(pipelineObject->getType() == ERhiPipelineType::Compute, "Particle processing requires a compute pipeline.");

		static const FlyweightStringA clearPipelineName("EffectClearParticleBlock");
		static const ShaderID clearShaderId = ShaderTag::getShaderID(clearPipelineName);
		const IRhiPipelineObject* clearPipelineObject = _pipelineManager->getPipelineObject(clearShaderId);
		if (clearPipelineObject == nullptr)
		{
			KEYH_ASSERT(false, "Particle block updates require the EffectClearParticleBlock compute pipeline.");
			return;
		}
		KEYH_ASSERT_DEV(clearPipelineObject->getType() == ERhiPipelineType::Compute, "Particle processing requires a compute pipeline.");

		commandList->begin();

		commandList->setPipeline(clearPipelineObject);
		commandList->setPipelineResourceBuffer(0, emitterConstantData, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(1, emitterBlockBuffer, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(2, particleBlockBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(3, effectCounterBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(4, _simulationWorkListRangeBuffer.get(), EResourceStateFlag::UnorderedAccess);
		const uint32 groupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);
		commandList->dispatch(groupCount, 1, 1);

		IRhiBuffer* clearedBuffers[] = { particleBlockBuffer, effectCounterBuffer, _simulationWorkListRangeBuffer.get() };
		commandList->unorderedAccessBarrier(clearedBuffers, 3);

		commandList->setPipeline(pipelineObject);
		commandList->setPipelineResourceBuffer(0, emitterConstantData, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(1, emitterBlockConstantDataBuffer, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(2, emitterBlockBuffer, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(3, particleBlockBufferPrev, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(4, particleBlockBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(5, effectCounterBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
		commandList->dispatch(groupCount, 1, 1);
		commandList->end();
    }

	void EmitterContext::simulateParticleBlocks(IRhiCommandList* commandList, float deltaTime)
	{
		if (commandList == nullptr)
		{
			KEYH_ASSERT(false, "Particle simulation requires a non-null command list.");
			return;
		}
		KEYH_ASSERT_DEV(commandList->getQueueType() == ECommandQueueType::Direct
			|| commandList->getQueueType() == ECommandQueueType::Compute, "Particle simulation requires a Direct or Compute command list.");

		commandList->begin();
		uint32 workListRangeIndex = 0;
		for (EmitterSimulationGroupShard& shard : _simulationGroupShards)
		{
			for (const HashBucket<EffectSimulationKey, EmitterSimulationEntry>& group : shard._groups)
			{
				static const FlyweightStringA pipelineName("EffectSimulation");
				const ShaderID shaderId = ShaderTag::getShaderID(pipelineName, group.value()._materialName);
				const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
				if (pipelineObject == nullptr)
				{
					KEYH_ASSERT_DEV_ARGS(false, "Register an EffectSimulation compute pipeline for material '%s' before simulating particles.", group.value()._materialName.c_str());
					continue;
				}
				KEYH_ASSERT_DEV(pipelineObject->getType() == ERhiPipelineType::Compute, "Particle processing requires a compute pipeline.");
				if (generateSimulationCommands(commandList, group.key(), workListRangeIndex) == false)
					continue;

				const uint64 workListRangeOffsetInBytes = sizeof(EffectSimulationWorkListRange) * workListRangeIndex;
				commandList->setPipeline(pipelineObject);
				commandList->setPipelineResourceBuffer(0, _emitterBlockBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(1, _particleBlockBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(2, _simulationWorkListBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(3, _particleDataBufferPrev.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(4, _particleDataBuffer.get(), EResourceStateFlag::UnorderedAccess);
				commandList->setPipelineResourceBuffer(5, _simulationWorkListRangeBuffer.get(), EResourceStateFlag::NonPixelShaderResource,
					EResourceStateFlag::Common, workListRangeOffsetInBytes);
				commandList->setPipelineResourceBuffer(6, _emitterBlockConstantDataBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(7, _particleBlockBufferPrev.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPushConstants(8, &deltaTime, sizeof(deltaTime));
				commandList->dispatchIndirect(_simulationWorkListRangeBuffer.get(), workListRangeOffsetInBytes + sizeof(uint32));
				IRhiBuffer* simulatedBuffers[] = { _particleDataBuffer.get() };
				commandList->unorderedAccessBarrier(simulatedBuffers, 1);
				++workListRangeIndex;
			}
		}
		commandList->end();
	}

	bool EmitterContext::generateSimulationCommands(IRhiCommandList* commandList, EffectSimulationKey simulationKey, uint32 workListRangeIndex)
	{
		KEYH_ASSERT_DEV(workListRangeIndex < kMaxEmitterCount, "Simulation work-list range index must fit the maximum emitter count.");
		static const FlyweightStringA pipelineName("EffectGenerateSimulationCommand");
		static const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);
		const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
		if (pipelineObject == nullptr)
		{
			KEYH_ASSERT(false, "Simulation command generation requires the EffectGenerateSimulationCommand compute pipeline.");
			return false;
		}
		KEYH_ASSERT_DEV(pipelineObject->getType() == ERhiPipelineType::Compute, "Particle processing requires a compute pipeline.");

		commandList->setPipeline(pipelineObject);
		commandList->setPipelineResourceBuffer(0, _emitterBlockConstantDataBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(1, _emitterBlockBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(2, _particleBlockBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(3, _simulationWorkListBuffer.get(), EResourceStateFlag::UnorderedAccess);
		commandList->setPipelineResourceBuffer(4, _simulationWorkListRangeBuffer.get(), EResourceStateFlag::UnorderedAccess);
		const uint32 simulationParameters[] = { simulationKey, workListRangeIndex };
		commandList->setPushConstants(5, simulationParameters, sizeof(simulationParameters));

		const uint32 groupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);
		commandList->dispatch(groupCount, 1, 1);
		IRhiBuffer* generatedBuffers[] = { _simulationWorkListBuffer.get(), _simulationWorkListRangeBuffer.get() };
		commandList->unorderedAccessBarrier(generatedBuffers, 2);
		return true;
	}

    void EmitterContext::swapBuffers()
    {
        MemoryUtil::swap(_particleBlockBuffer, _particleBlockBufferPrev);
		MemoryUtil::swap(_particleDataBuffer, _particleDataBufferPrev);
    }
}
