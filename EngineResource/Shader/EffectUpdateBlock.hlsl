#include "Common/ShaderCommon.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_Common.hlsl"

StructuredBuffer<GpuEmitterConstantData>        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t1);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDatauffer : register(t2);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBufferPrev : register(t3);
RWStructuredBuffer<GpuParitcleBlockData>        _gpuParticleBlockDataBuffer : register(u0);
RWStructuredBuffer<EffectCounter>               _gpuEffectCounterBuffer : register(u1);
RWStructuredBuffer<EffectSimulationWorkListRange> _gpuSimulationWorkListRangeBuffer : register(u2);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectClearParticleBlock(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint emitterBlockIndex = dispatchThreadId.x;
    if (emitterBlockIndex == 0)
    {
        _gpuEffectCounterBuffer[0]._particleCounter = 0;
    }

    if (emitterBlockIndex >= kMaxEmitterCount)
        return;

    EffectSimulationWorkListRange workListRange = (EffectSimulationWorkListRange)0;
    workListRange._workListOffset = kInvalidUint32;
    workListRange._dispatchGroupCountY = 1;
    workListRange._dispatchGroupCountZ = 1;
    _gpuSimulationWorkListRangeBuffer[emitterBlockIndex] = workListRange;

    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    particleBlockData._indexCountPerInstance = 6;
    particleBlockData._particleDataOffsetPrev = kInvalidUint32;
    particleBlockData._particleDataOffset = kInvalidUint32;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[emitterBlockIndex];
    if (emitterBlock._particleBlockOffset == emitterBlockIndex)
    {
        const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
        particleBlockData._lastReclaimTime = emitterConstant._particleLifeTimeMax;
    }

    _gpuParticleBlockDataBuffer[emitterBlockIndex] = particleBlockData;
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
    const uint emitterBlockIndex = dispatchThreadId.x;
    if (emitterBlockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[emitterBlockIndex];
    const uint prevOffset = emitterBlock._particleBlockOffsetPrev;
    const uint currentOffset = emitterBlock._particleBlockOffset;

    if (currentOffset == kInvalidUint16)
        return;

    const uint emitterIndex = emitterBlock._emitterIndex;
    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterIndex];
    const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];

    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    if (prevOffset != kInvalidUint16)
        particleBlockData = _gpuParticleBlockDataBufferPrev[prevOffset];
    else
        particleBlockData = _gpuParticleBlockDataBuffer[currentOffset];

    const bool isFirstSpawnDelay = emitterConstant._spawnStatus & EmitterSpawnStatus_IsFirstSpawnDelayed;
    const float firstSpawnDelay = generateRandomFloat(
        emitterConstant._spawnDelayMin
        , emitterConstant._spawnDelayMax
        , emitterBlockConstant._emitterRandomSeed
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
            , emitterBlockConstant._emitterRandomSeed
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
            , emitterBlockConstant._emitterRandomSeed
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
    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
}
