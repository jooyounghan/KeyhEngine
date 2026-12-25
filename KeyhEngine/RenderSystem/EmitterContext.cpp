#include "RenderSystemPch.h"
#include "EmitterContext.h"

#include "Emitter.h"
#include "EmitterData.h"

namespace keyh
{
	EmitterContext::EmitterContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
		: _pipelineManager(pipelineManager)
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

			bufferDesc._width = sizeof(EffectSimulationMaterialWorkListRange) * kMaxEmitterCount;
			_simulationMaterialWorkListRangeBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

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

	static void registerEmitterMaterialGroup(
		EmitterMaterialKey emitterMaterialKey
		, const Material* material
		, EmitterMaterialGroupShardList& groupShards
	)
	{
		// Register the simulation group
		if (material == nullptr)
		{
			KEYH_ASSERT_DEV(false, "Emitters must have a material to be registered.");
			return;
		}

		const uint32 shardIndex = emitterMaterialKey % kEmitterEntryMutexCount;
		EmitterMaterialGroupShard& shard = groupShards[shardIndex];
		{
			LockGuard simulationLock(shard._mutex);
			EmitterMaterialEntry& group = shard._groups[emitterMaterialKey];
			const FlyweightStringA& materialName = material->getMaterialName();
			if (group._emitterCount != 0 && group._materialName != materialName)
			{
				KEYH_ASSERT(false, "Emitters sharing a simulation key must use the same simulation material.");
				return;
			}
			group._materialName = materialName;
			++group._emitterCount;
		}

	}

    void EmitterContext::registerEmitter(Emitter* emitter)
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

			registerEmitterMaterialGroup(
				emitter->getSimulationCommandKey()
				, data->getSimulationMaterial()
				, _simulationGroupShards
			);

			registerEmitterMaterialGroup(
				emitter->getRenderCommandKey()
				, data->getRenderMaterial()
				, _renderGroupShards
			);

            entry._emitterData = data;
            entry._emitterList.push_back(emitter);
        }
    }

	static void unregisterEmitterMaterialGroup(
		EmitterMaterialKey emitterMaterialKey
		, const Material* material
		, EmitterMaterialGroupShardList& groupShards

	)
	{
		if (material == nullptr)
		{
			KEYH_ASSERT_DEV(false, "Emitters must have a material to be unregistered.");
			return;
		}
		const uint32 shardIndex = emitterMaterialKey % kEmitterEntryMutexCount;
		EmitterMaterialGroupShard& shard = groupShards[shardIndex];
		{
			LockGuard simulationLock(shard._mutex);
			EmitterMaterialGroupMap::FindResult group = shard._groups.find(emitterMaterialKey);
			if (group.isFound() == false)
			{
				KEYH_ASSERT_DEV(false, "The simulation key must remain unchanged between registerEmitter and unregisterEmitter.");
				return;
			}
			EmitterMaterialEntry* groupEntry = group.value();
			if (groupEntry->_emitterCount == 0 || groupEntry->_materialName != material->getMaterialName())
			{
				KEYH_ASSERT_DEV(false, "The simulation key must remain unchanged between registerEmitter and unregisterEmitter.");
				return;
			}
			uint32& emitterCount = groupEntry->_emitterCount;
			--emitterCount;
			if (emitterCount == 0)
				shard._groups.remove(emitterMaterialKey);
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

			unregisterEmitterMaterialGroup(
				emitter->getSimulationCommandKey()
				, data->getSimulationMaterial()
				, _simulationGroupShards
			);

			unregisterEmitterMaterialGroup(
				emitter->getRenderCommandKey()
				, data->getRenderMaterial()
				, _renderGroupShards
			);

            entry._emitterList.erase(findIndex);

			if (entry._emitterList.size() == 0)
			{
				entry._emitterData = nullptr;
				entry._isInitialized = false;
			}
        }
	}

    void EmitterContext::updateEmitterBlockBuffer()
    {
		bool needToUpdateEmitterConstantDataBuffer = false;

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
				emitterConstantData._simulationCommandKey = HashUtil::foldHash(emitterData->getSimulationMaterial()->getMaterialKey());
				emitterConstantData._renderCommandKey = kInvalidUint32;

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

				const uint16 prevBlockOffset = emitter->_blockDataIndex;
                emitter->_blockDataIndex = emitterBlockOffset;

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
                blockData._blockDataOffsetPrev = prevBlockOffset;

				blockData._emitterRandomSeed = emitter->getEmitterRandomSeed();
				blockData._emitterDataIndex = emitterDataIndex;
				blockData._emitterBlockStatus = EmitterBlockStatus::None;
				setFlag(blockData._emitterBlockStatus, EmitterBlockStatus::IsActive, true);
				setFlag(blockData._emitterBlockStatus, EmitterBlockStatus::IsInitialized, prevBlockOffset != kInvalidUint16);

                emitterBlockOffset++;
			}
		}

		// Clear remaining emitter block data entries if any
		for (uint16 blockIndex = emitterBlockOffset; blockIndex < kMaxEmitterCount; ++blockIndex)
		{
			EmitterBlockData& blockData = _emitterBlockData[blockIndex];
			blockData._blockDataOffsetPrev = kInvalidUint16;
			blockData._emitterDataIndex = kInvalidUint16;
			blockData._emitterBlockStatus = EmitterBlockStatus::None;
		}

		if (needToUpdateEmitterConstantDataBuffer)
		{
			_emitterConstantDataBuffer.update(_emitterConstantData, sizeof(_emitterConstantData));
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
		commandList->setPipelineResourceBuffer(4, _simulationMaterialWorkListRangeBuffer.get(), EResourceStateFlag::UnorderedAccess);
		const uint32 clearGroupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);
		commandList->dispatch(clearGroupCount, 1, 1);
		const uint32 groupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);

		IRhiBuffer* clearedBuffers[] = { particleBlockBuffer, effectCounterBuffer, _simulationMaterialWorkListRangeBuffer.get() };
		commandList->unorderedAccessBarrier(clearedBuffers, 3);

		commandList->setPipeline(pipelineObject);
		commandList->setPipelineResourceBuffer(0, emitterConstantData, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(1, emitterBlockBuffer, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(2, particleBlockBufferPrev, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(3, particleBlockBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
		commandList->setPipelineResourceBuffer(4, effectCounterBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common);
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
		for (EmitterMaterialGroupShard& shard : _simulationGroupShards)
		{
			for (const HashBucket<EmitterMaterialKey , EmitterMaterialEntry>& group : shard._groups)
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

				const uint64 workListRangeOffsetInBytes = sizeof(EffectSimulationMaterialWorkListRange) * workListRangeIndex;
				commandList->setPipeline(pipelineObject);
				commandList->setPipelineResourceBuffer(0, _emitterBlockBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(1, _particleBlockBufferPrev.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(2, _particleBlockBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(3, _simulationWorkListBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(4, _particleDataBufferPrev.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(5, _simulationMaterialWorkListRangeBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(6, _emitterConstantDataBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
				commandList->setPipelineResourceBuffer(7, _particleDataBuffer.get(), EResourceStateFlag::UnorderedAccess);

				const struct
				{
					float _deltaTime;
					uint32 _workListRangeIndex;
				} simulationParameters = { deltaTime, workListRangeIndex };
				commandList->setPushConstants(8, &simulationParameters, sizeof(simulationParameters));

				commandList->dispatchIndirect(_simulationMaterialWorkListRangeBuffer.get(), workListRangeOffsetInBytes + sizeof(uint32));
				IRhiBuffer* simulatedBuffers[] = { _particleDataBuffer.get() };
				commandList->unorderedAccessBarrier(simulatedBuffers, 1);
				++workListRangeIndex;
			}
		}
		commandList->end();
	}

	bool EmitterContext::generateSimulationCommands(IRhiCommandList* commandList, EmitterMaterialKey  simulationKey, uint32 workListRangeIndex)
	{
		KEYH_ASSERT_DEV(workListRangeIndex < kMaxEmitterCount, "Simulation material work-list range index must fit the maximum emitter count.");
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
		commandList->setPipelineResourceBuffer(0, _emitterConstantDataBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(1, _emitterBlockBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(2, _particleBlockBuffer.get(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(3, _simulationWorkListBuffer.get(), EResourceStateFlag::UnorderedAccess);
		commandList->setPipelineResourceBuffer(4, _simulationMaterialWorkListRangeBuffer.get(), EResourceStateFlag::UnorderedAccess);
		const uint32 simulationParameters[] = { simulationKey, workListRangeIndex };
		commandList->setPushConstants(5, simulationParameters, sizeof(simulationParameters));

		const uint32 groupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);
		commandList->dispatch(groupCount, 1, 1);
		IRhiBuffer* generatedBuffers[] = { _simulationWorkListBuffer.get(), _simulationMaterialWorkListRangeBuffer.get() };
		commandList->unorderedAccessBarrier(generatedBuffers, 2);
		return true;
	}

    void EmitterContext::swapBuffers()
    {
        MemoryUtil::swap(_particleBlockBuffer, _particleBlockBufferPrev);
		MemoryUtil::swap(_particleDataBuffer, _particleDataBufferPrev);
    }
}
