#include "Common/ShaderCommon.hlsl"
#include "Common/EffectCommon.hlsl"

struct GpuEmitterSpawnData
{
    uint        _spawnStatus;
    float16_t	_spawnCountMin;
    float16_t	_spawnCountMax;

    float16_t	_particleLifeTimeMin;
    float16_t	_particleLifeTimeMax;
    float16_t	_spawnTimeMin;
    float16_t 	_spawnTimeMax;

    float16_t	_spawnDelayMin;
    float16_t	_spawnDelayMax;
    uint16_t	_loopCount;
    uint16_t	_spawnVolumeType_spawnType;

    float16_t _spawnVolumeParam1;
    float16_t _spawnVolumeParam2;
    float16_t _spawnVolumeParam3;
    float16_t _spawnVolumeParam4;
}

struct GpuEmitterBlockData
{
    float3	    _position;
    float3	    _rotation;
    float3	    _scale;

    float16_t	_spawnRatio;
    float16_t	_timeRatio;
    float16_t	_elapsedTime;
    uint16_t	_emitterDataIndex;
    uint16_t	_particleBlockOffset;
    uint16_t	_particleBlockOffsetPrev;
};

struct GpuParitcleBlockData
{
    uint      _padding1;
    uint      _padding2;
    uint      _particleDataOffset;
    uint      _particleDataCount;

    uint      _allocatedParticleCount;
    uint      _totalParticleCount;
    uint      _spawnParticleCount;
    uint      _deadParticleCount;
};

RWStructuredBuffer<GpuParitcleBlockData>    _gpuParticleBlockBuffer : register(u0);
StructuredBuffer<GpuParitcleBlockData>      _gpuParticleBlockBufferPrev : register(t0);
StructuredBuffer<GpuEmitterBlockData>       _gpuEmitterBlockBuffer : register(t1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectUpdateParticleBlock(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockBuffer[DTid.x];

    const uint prevOffset = emitterBlock._particleBlockOffsetPrev;
    const uint currentOffset = emitterBlock._particleBlockOffset;

    if (currentOffset == kInvalidUint16)
        return;

    GpuParitcleBlockData blockData;

    if (prevOffset != kInvalidUint16)
    {
        blockData = _gpuParticleBlockBufferPrev[prevOffset];
    }
    else
    {
        blockData._allocatedParticleCount = 0/**/;
        blockData._totalParticleCount = 0;
    }

    blockData._particleDataOffset = 0;
    blockData._particleDataCount = 0;
    blockData._spawnParticleCount = 0;
    blockData._deadParticleCount = 0;

    _gpuParticleBlockBuffer[currentOffset] = blockData;
}
