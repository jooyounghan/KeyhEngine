#include "Common/ShaderCommon.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_Common.hlsl"

StructuredBuffer<GpuEmitterConstantData>                        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockData>                           _gpuEmitterBlockDatauffer : register(t1);
StructuredBuffer<GpuParitcleBlockData>                          _gpuParticleBlockDataBufferPrev : register(t2);
RWStructuredBuffer<GpuParitcleBlockData>                        _gpuParticleBlockDataBuffer : register(u0);
RWStructuredBuffer<GpuEffectCounter>                            _gpuEffectCounterBuffer : register(u1);
RWStructuredBuffer<GpuEffectSimulationMaterialWorkListRange>    _gpuSimulationMaterialWorkListRangeBuffer : register(u2);
RWStructuredBuffer<GpuEffectRenderMaterialWorkListRange>        _gpuRenderMaterialWorkListRangeBuffer : register(u3);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectClearParticleBlock(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint blockIndex = dispatchThreadId.x;

    // Clear GpuEffectCounterBuffer
    if (blockIndex == 0)
    {
        GpuEffectCounter counter = (GpuEffectCounter)0;
        counter._indexCountPerInstance = 6;
        _gpuEffectCounterBuffer[0] = counter;
    }

    if (blockIndex >= kMaxEmitterCount)
        return;

    // Clear GpuEffectSimulationMaterialWorkListRange
    {
        GpuEffectSimulationMaterialWorkListRange workListRange = (GpuEffectSimulationMaterialWorkListRange)0;
        workListRange._workListOffset = kInvalidUint32;
        workListRange._dispatchGroupCountY = 1;
        workListRange._dispatchGroupCountZ = 1;
        _gpuSimulationMaterialWorkListRangeBuffer[blockIndex] = workListRange;
    }

    // Clear GpuEffectRenderMaterialWorkListRange
    {
        GpuEffectRenderMaterialWorkListRange workListRange = (GpuEffectRenderMaterialWorkListRange)0;
        workListRange._workListOffset = kInvalidUint32;
        workListRange._indexCountPerInstance = 6;
        _gpuRenderMaterialWorkListRangeBuffer[blockIndex] = workListRange;
    }

    // Clear BlockBuffer(Emitter/Particle)
    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    particleBlockData._indexCountPerInstance = 6;
    particleBlockData._particleDataLoadOffsetPrev = kInvalidUint32;
    particleBlockData._particleDataOffset = kInvalidUint32;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[blockIndex];
    const bool isEmitterBlockActive = IsFlagSet(emitterBlock._emitterBlockStatus, EmitterBlockStatus_IsActive);
    if (isEmitterBlockActive == false)
    {
        particleBlockData._totalParticleCount = 0;
        particleBlockData._indexCountPerInstance = 0;
        particleBlockData._surviveParticleCount = 0;
    }
    else
    {
        const bool isEmitterBlockNeedInitialize = IsFlagSet(emitterBlock._emitterBlockStatus, EmitterBlockStatus_IsInitialized) == false;
        if (isEmitterBlockNeedInitialize)
        {
            const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
            particleBlockData._lastReclaimTime = emitterConstant._particleLifeTimeMax;
        }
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
    if (IsFlagSet(emitterBlock._emitterBlockStatus, EmitterBlockStatus_IsActive) == false)
        return;

    // Load Previous ParticleBlockData
    GpuParitcleBlockData particleBlockData = (GpuParitcleBlockData)0;
    if (IsFlagSet(emitterBlock._emitterBlockStatus, EmitterBlockStatus_IsInitialized))
        particleBlockData = _gpuParticleBlockDataBufferPrev[emitterBlock._blockDataOffsetPrev];
    else
        particleBlockData = _gpuParticleBlockDataBuffer[blockIndex];

    const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
    const float firstSpawnDelay = IsFlagSet(emitterConstant._spawnStatus, EmitterSpawnStatus_IsFirstSpawnDelayed) ?
        generateRandomFloat(
            emitterConstant._spawnDelayMin
            , emitterConstant._spawnDelayMax
            , emitterBlock._emitterRandomSeed
            , kRandomSequenceSalt
        ) : 0.f;

    const float elapsedTime = emitterBlock._elapsedTime - firstSpawnDelay;
    const bool isInfiniteParticle = IsFlagSet(emitterConstant._spawnStatus, EmitterSpawnStatus_IsInfiniteParticle);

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
    particleBlockData._surviveParticleCount = remainCount;

    spawnParticleCount = min(spawnParticleCount, emitterConstant._limitParticleCount - min(remainCount, emitterConstant._limitParticleCount));
    particleBlockData._totalParticleCount = remainCount + spawnParticleCount;

    // Add reclaimParticleCount to skip reclaimed particles when loading previous particle data.
    particleBlockData._particleDataLoadOffsetPrev = particleBlockData._particleDataOffset + reclaimParticleCount;

    const uint alignedTotalParticleCount = alignUp(particleBlockData._totalParticleCount, kParticleUpdateGroupThreadCount);
    InterlockedAdd(_gpuEffectCounterBuffer[0]._particleCounter, alignedTotalParticleCount, particleBlockData._particleDataOffset);
    _gpuParticleBlockDataBuffer[blockIndex] = particleBlockData;
}
