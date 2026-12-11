#include "Common/ShaderCommon.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/EffectCommon.hlsl"

StructuredBuffer<GpuEmitterConstantData>        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t1);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDatauffer : register(t2);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBufferPrev : register(t3);
RWStructuredBuffer<GpuParitcleBlockData>        _gpuParticleBlockDataBuffer : register(u0);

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
    {
        particleBlockData = _gpuParticleBlockDataBufferPrev[prevOffset];
    }
    else
    {
        particleBlockData._spawnSequence = 0;
        particleBlockData._reclaimSequence = 0;
        particleBlockData._lastSpawnTime = 0;
        particleBlockData._lastReclaimTime = 0;
        particleBlockData._totalParticleCount = 0;
    }

    const bool isFirstSpawnDelay = emitterBlockConstant._spawnStatus & EmitterSpawnStatus_IsFirstSpawnDelayed;
    const float elapsedTime = emitterBlock._elapsedTime - (isFirstSpawnDelay ? emitterBlockConstant._spawnDelay : 0.f);

    uint reclaimParticleCount = 0;
    uint spawnParticleCount = 0;

    if (elapsedTime > 0.f)
    {
        // Check Reclaim Count
        while (true)
        {
            const float reclaimCheckTime = elapsedTime - particleBlockData._lastReclaimTime;
            const float spawnTerm = generateRandomFloat(
                emitterBlockConstant._spawnTermMin
                , emitterBlockConstant._spawnTermMax
                , emitterBlockConstant._emitterRandomSeed
                , particleBlockData._reclaimSequence                
            );

            const float reclaimInterval = spawnTerm + emitterBlockConstant._spawnDelay + emitterBlockConstant._particleLifeTimeMax;

            if (reclaimCheckTime < reclaimInterval)
                break;

            const uint spawnedCount = generateRandomUint(
                emitterBlockConstant._spawnCountMin,
                emitterBlockConstant._spawnCountMax,
                emitterBlockConstant._emitterRandomSeed,
                particleBlockData._reclaimSequence
            );

            particleBlockData._lastReclaimTime += reclaimInterval;
            particleBlockData._reclaimSequence++;
            reclaimParticleCount += spawnedCount;
        }

        // Check Spawn Count
        while (true)
        {
            const float spawnCheckTime = elapsedTime - particleBlockData._lastSpawnTime;
            const float spawnTerm = generateRandomFloat(
                emitterBlockConstant._spawnTermMin
                , emitterBlockConstant._spawnTermMax
                , emitterBlockConstant._emitterRandomSeed
                , particleBlockData._spawnSequence
            );

            const float spawnInterval = spawnTerm + emitterBlockConstant._spawnDelay;

            if (spawnCheckTime < spawnInterval)
                break;

            const uint spawnCount = generateRandomUint(
                emitterBlockConstant._spawnCountMin,
                emitterBlockConstant._spawnCountMax,
                emitterBlockConstant._emitterRandomSeed,
                particleBlockData._spawnSequence
            );

            particleBlockData._lastSpawnTime += spawnInterval;
            particleBlockData._spawnSequence++;
            spawnParticleCount += spawnCount;
        }
    }

    const uint remainCount = particleBlockData._totalParticleCount - reclaimParticleCount;
    spawnParticleCount = min(spawnParticleCount, 100 - remainCount); //emitterBlockConstant._limitParticleCount
    particleBlockData._totalParticleCount = remainCount + spawnParticleCount;

    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
}
