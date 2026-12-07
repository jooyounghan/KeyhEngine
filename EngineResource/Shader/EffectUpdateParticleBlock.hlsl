#include "Common/ShaderCommon.hlsl"
#include "Common/EffectCommon.hlsl"

struct GpuEmitterConstantData
{
    uint        _simulationMaterialBindlessIndex;
    uint        _renderMaterialBindlessIndex;
    uint        _padding1;
    uint        _padding2;
};

struct GpuEmitterBlockConstantData
{
    uint        _spawnStatus;

    float16_t	_spawnCountMin;
    float16_t	_spawnCountMax;

    float16_t	_particleLifeTimeMin;
    float16_t	_particleLifeTimeMax;

    float16_t	_spawnTime;
    float16_t	_spawnDelay;

    uint16_t	_loopCount_spawnType;
    uint16_t	_emitterDataIndex;
    
    uint16_t    _geometryType_spawnVolumeType;
    uint16_t    _padding1;
    uint16_t    _padding2;
    uint16_t    _padding3;
};

struct GpuEmitterBlockData
{
    float3	    _position;
    float3	    _positionPrev;

    float3	    _rotation;
    float3	    _scale;

    float16_t	_spawnRatio;
    float16_t	_timeRatio;

    float	    _elapsedTime;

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

    GpuParitcleBlockData blockData;

    if (prevOffset != kInvalidUint16)
    {
        blockData = _gpuParticleBlockDataBufferPrev[prevOffset];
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

    _gpuParticleBlockDataBuffer[currentOffset] = blockData;
}
