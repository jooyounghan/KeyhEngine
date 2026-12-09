#include "Common/ShaderCommon.hlsl"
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
    }

    const uint prevAllocatedParticleCount = particleBlockData._allocatedParticleCount;
    particleBlockData._allocatedParticleCount = emitterBlockConstant._limitParticleCount;
    
    const uint totalParticleCount = min(particleBlockData._allocatedParticleCount, particleBlockData._totalParticleCount);
    particleBlockData._totalParticleCount = 0;

    const uint deadParticleCount = max(0, particleBlockData._deadParticleCount - max(0, prevAllocatedParticleCount - particleBlockData._allocatedParticleCount));
    particleBlockData._deadParticleCount = 0;
    
    particleBlockData._spawnParticleCount = 0;

    const uint aliveParticleCount = totalParticleCount - deadParticleCount;

    const bool isFirstSpawnDelay = emitterBlockConstant._spawnStatus & EmitterSpawnStatus_IsFirstSpawnDelayed;
    const float elapsedTime = emitterBlock._elapsedTime - (isFirstSpawnDelay ? emitterBlockConstant._spawnDelay : 0.f);

    if (elapsedTime > 0.f)
    {
        const float spawnInterval = emitterBlockConstant._spawnTerm + emitterBlockConstant._spawnDelay;

        const uint prevSpawnSequence = particleBlockData._spawnSequence;
        const uint currentSpawnSequence = uint(elapsedTime / spawnInterval) + 1;
        particleBlockData._spawnSequence = currentSpawnSequence;

        const uint spawnCount = (prevSpawnSequence != currentSpawnSequence ? emitterBlockConstant._spawnCountMin : 0);
        const uint spawnableCount = particleBlockData._allocatedParticleCount - aliveParticleCount;
        particleBlockData._spawnParticleCount = max(0, min(spawnableCount, spawnCount));
    }

    particleBlockData._totalParticleCount = aliveParticleCount + particleBlockData._spawnParticleCount;

    _gpuParticleBlockDataBuffer[currentOffset] = particleBlockData;
}
