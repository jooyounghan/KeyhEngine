#include "Common/ShaderCommon.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_Common.hlsl"

StructuredBuffer<GpuEmitterConstantData>                        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockData>                           _gpuEmitterBlockDatauffer : register(t1);
StructuredBuffer<GpuParitcleBlockData>                          _gpuParticleBlockDataBufferPrev : register(t2);
RWStructuredBuffer<GpuParitcleBlockData>                        _gpuParticleBlockDataBuffer : register(u0);
RWStructuredBuffer<GpuEffectCounter>                            _gpuEffectCounterBuffer : register(u1);
RWStructuredBuffer<GpuEffectSimulationMaterialWorkListRange>    _gpuSimulationMaterialWorkListRangeBuffer : register(u2);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectClearParticleBlock(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint blockIndex = dispatchThreadId.x;

    // Clear GpuEffectCounterBuffer
    if (blockIndex == 0)
    {
        _gpuEffectCounterBuffer[0]._particleCounter = 0;
    }

    if (blockIndex >= kMaxEmitterCount)
        return;

    // Clear GpuEffectSimulationMaterialWorkListRange
    GpuEffectSimulationMaterialWorkListRange workListRange = (GpuEffectSimulationMaterialWorkListRange)0;
    workListRange._workListOffset = kInvalidUint32;
    workListRange._dispatchGroupCountY = 1;
    workListRange._dispatchGroupCountZ = 1;
    _gpuSimulationMaterialWorkListRangeBuffer[blockIndex] = workListRange;

    // Clear BlockBuffer(Emitter/Particle)
    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    particleBlockData._indexCountPerInstance = 6;
    particleBlockData._particleDataOffsetPrev = kInvalidUint32;
    particleBlockData._particleDataOffset = kInvalidUint32;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[blockIndex];
    if (emitterBlock._blockDataOffsetPrev == kInvalidUint16)
    {
        const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
        particleBlockData._lastReclaimTime = emitterConstant._particleLifeTimeMax;
    }

    _gpuParticleBlockDataBuffer[blockIndex] = particleBlockData;
}

uint updateParticleBatchCount(
    const float elapsedTime
    , const float spawnTermMin
    , const float spawnTermMax
    , const float spawnDelayMin
    , const float spawnDelayMax
    , const uint spawnCountMin
    , const uint spawnCountMax
    , const uint randomSeed
    , const bool condition
    , inout uint sequence
    , inout float lastBatchTime
)
{
    uint particleCount = 0;
    while (condition)
    {
        const float batchCheckTime = elapsedTime - lastBatchTime;
        const float spawnTerm = generateRandomFloat(
            spawnTermMin
            , spawnTermMax
            , randomSeed
            , sequence
        );
        const float spawnDelay = generateRandomFloat(
            spawnDelayMin
            , spawnDelayMax
            , randomSeed
            , sequence
        );
        const float batchInterval = spawnTerm + spawnDelay;

        if (batchCheckTime < batchInterval)
            break;

        particleCount += generateRandomUint(
            spawnCountMin
            , spawnCountMax
            , randomSeed
            , sequence
        );

        lastBatchTime += batchInterval;
        sequence++;
    }

    return particleCount;
}

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectUpdateParticleBlock(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint blockIndex = dispatchThreadId.x;
    if (blockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[blockIndex];
    const uint prevOffset = emitterBlock._blockDataOffsetPrev;

    const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];

    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    if (prevOffset != kInvalidUint16)
        particleBlockData = _gpuParticleBlockDataBufferPrev[prevOffset];
    else
        particleBlockData = _gpuParticleBlockDataBuffer[blockIndex];

    const bool isFirstSpawnDelay = emitterConstant._spawnStatus & EmitterSpawnStatus_IsFirstSpawnDelayed;
    const float firstSpawnDelay = generateRandomFloat(
        emitterConstant._spawnDelayMin
        , emitterConstant._spawnDelayMax
        , emitterBlock._emitterRandomSeed
        , kRandomSequenceSalt
    );
    const float elapsedTime = emitterBlock._elapsedTime - (isFirstSpawnDelay ? firstSpawnDelay : 0.f);
    const bool isInfiniteParticle = emitterConstant._spawnStatus & EmitterSpawnStatus_IsInfiniteParticle;

    uint reclaimParticleCount = 0;
    uint spawnParticleCount = 0;
    
    if (elapsedTime > 0.f)
    {
        reclaimParticleCount = updateParticleBatchCount(
            elapsedTime
            , emitterConstant._spawnTermMin
            , emitterConstant._spawnTermMax
            , emitterConstant._spawnDelayMin
            , emitterConstant._spawnDelayMax
            , emitterConstant._spawnCountMin
            , emitterConstant._spawnCountMax
            , emitterBlock._emitterRandomSeed
            , isInfiniteParticle == false
            , particleBlockData._reclaimSequence
            , particleBlockData._lastReclaimTime
        );

        spawnParticleCount = updateParticleBatchCount(
            elapsedTime
            , emitterConstant._spawnTermMin
            , emitterConstant._spawnTermMax
            , emitterConstant._spawnDelayMin
            , emitterConstant._spawnDelayMax
            , emitterConstant._spawnCountMin
            , emitterConstant._spawnCountMax
            , emitterBlock._emitterRandomSeed
            , true
            , particleBlockData._spawnSequence
            , particleBlockData._lastSpawnTime
        );
    }

    const uint remainCount = particleBlockData._totalParticleCount - reclaimParticleCount;
    spawnParticleCount = min(spawnParticleCount, max(emitterConstant._limitParticleCount - remainCount, 0));
    particleBlockData._totalParticleCount = remainCount + spawnParticleCount;
    particleBlockData._particleDataOffsetPrev = particleBlockData._particleDataOffset;

    const uint alignedTotalParticleCount = alignUp(particleBlockData._totalParticleCount, kParticleUpdateGroupThreadCount);
    InterlockedAdd(_gpuEffectCounterBuffer[0]._particleCounter, alignedTotalParticleCount, particleBlockData._particleDataOffset);
    _gpuParticleBlockDataBuffer[blockIndex] = particleBlockData;
}
