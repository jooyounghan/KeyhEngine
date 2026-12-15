
#include "Common/ShaderCommon.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/EffectCommon.hlsl"

StructuredBuffer<GpuEmitterConstantData>        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t1);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDatauffer : register(t2);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBufferPrev : register(t3);
RWStructuredBuffer<GpuParitcleBlockData>        _gpuParticleBlockDataBuffer : register(u0);
RWStructuredBuffer<uint>                        _gpuParticleBlockCounterBuffer : register(u1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectClearParticleBlock(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x == 0)
        _gpuParticleBlockCounterBuffer[0] = 0;

    if (DTid.x >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[DTid.x];
    const uint currentOffset = emitterBlock._particleBlockOffset;
    if (currentOffset == kInvalidUint16)
        return;

    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterBlockConstantIndex];
    
    GpuParitcleBlockData particleBlockData;
    particleBlockData._spawnSequence = 0;
    particleBlockData._reclaimSequence = 0;
    particleBlockData._lastSpawnTime = 0;
    particleBlockData._lastReclaimTime = emitterBlockConstant._particleLifeTimeMax;
    particleBlockData._totalParticleCount = 0;
    particleBlockData._particleDataOffsetPrev = 0;
    particleBlockData._particleDataOffset = 0;
    particleBlockData._padding3 = 0;
    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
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
void GpuEffectUpdateParticleBlock(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[DTid.x];
    const uint prevOffset = emitterBlock._particleBlockOffsetPrev;
    const uint currentOffset = emitterBlock._particleBlockOffset;

    if (currentOffset == kInvalidUint16)
        return;

    const uint emitterBlockConstantIndex = emitterBlock._emitterBlockConstantIndex;
    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlockConstantIndex];

    GpuParitcleBlockData particleBlockData;
    if (prevOffset != kInvalidUint16)
        particleBlockData = _gpuParticleBlockDataBufferPrev[prevOffset];
    else
        particleBlockData = _gpuParticleBlockDataBuffer[currentOffset];

    const bool isFirstSpawnDelay = emitterBlockConstant._spawnStatus & EmitterSpawnStatus_IsFirstSpawnDelayed;
    const float firstSpawnDelay = generateRandomFloat(
        emitterBlockConstant._spawnDelayMin
        , emitterBlockConstant._spawnDelayMax
        , emitterBlockConstant._emitterRandomSeed
        , kRandomSequenceSalt
    );
    const float elapsedTime = emitterBlock._elapsedTime - (isFirstSpawnDelay ? firstSpawnDelay : 0.f);
    const bool isInfiniteParticle = emitterBlockConstant._spawnStatus & EmitterSpawnStatus_IsInfiniteParticle;

    uint reclaimParticleCount = 0;
    uint spawnParticleCount = 0;
    
    if (elapsedTime > 0.f)
    {
        reclaimParticleCount = updateParticleBatchCount(
            elapsedTime
            , emitterBlockConstant._spawnTermMin
            , emitterBlockConstant._spawnTermMax
            , emitterBlockConstant._spawnDelayMin
            , emitterBlockConstant._spawnDelayMax
            , emitterBlockConstant._spawnCountMin
            , emitterBlockConstant._spawnCountMax
            , emitterBlockConstant._emitterRandomSeed
            , isInfiniteParticle == false
            , particleBlockData._reclaimSequence
            , particleBlockData._lastReclaimTime
        );

        spawnParticleCount = updateParticleBatchCount(
            elapsedTime
            , emitterBlockConstant._spawnTermMin
            , emitterBlockConstant._spawnTermMax
            , emitterBlockConstant._spawnDelayMin
            , emitterBlockConstant._spawnDelayMax
            , emitterBlockConstant._spawnCountMin
            , emitterBlockConstant._spawnCountMax
            , emitterBlockConstant._emitterRandomSeed
            , true
            , particleBlockData._spawnSequence
            , particleBlockData._lastSpawnTime
        );
    }

    const uint remainCount = particleBlockData._totalParticleCount - reclaimParticleCount;
    spawnParticleCount = min(spawnParticleCount, max(emitterBlockConstant._limitParticleCount - remainCount, 0));
    particleBlockData._totalParticleCount = remainCount + spawnParticleCount;
    particleBlockData._particleDataOffsetPrev = particleBlockData._particleDataOffset;

    const uint alignedTotalParticleCount = ((particleBlockData._totalParticleCount + kParticleUpdateGroupThreadCount - 1) / kParticleUpdateGroupThreadCount) * kParticleUpdateGroupThreadCount;
    InterlockedAdd(_gpuParticleBlockCounterBuffer[0], alignedTotalParticleCount, particleBlockData._particleDataOffset);
    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
}

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuGenerateUpdateCommand(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x == 0)
        _gpuParticleBlockCounterBuffer[0] = 0;

    if (DTid.x >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDatauffer[DTid.x];
    const uint currentOffset = emitterBlock._particleBlockOffset;
    if (currentOffset == kInvalidUint16)
        return;

    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterBlockConstantIndex];
    
    GpuParitcleBlockData particleBlockData;
    particleBlockData._spawnSequence = 0;
    particleBlockData._reclaimSequence = 0;
    particleBlockData._lastSpawnTime = 0;
    particleBlockData._lastReclaimTime = emitterBlockConstant._particleLifeTimeMax;
    particleBlockData._totalParticleCount = 0;
    particleBlockData._particleDataOffsetPrev = 0;
    particleBlockData._particleDataOffset = 0;
    particleBlockData._padding3 = 0;
    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
}
