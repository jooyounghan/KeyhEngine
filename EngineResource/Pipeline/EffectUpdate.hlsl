#include "Common/ShaderCommon.hlsl"
#include "Common/EffectCommon.hlsl"

struct GpuEmitterBlockData
{
    float3	    _position;
    float3	    _rotation;
    float3	    _scale;
    float16_t	_spawnRatio;
    float16_t	_timeRatio;
    uint16_t	_emitterDataIndex;
    uint16_t	_particleBlockOffset;
    uint16_t	_particleBlockOffsetPrev;
    uint16_t	_spawnCount;	
}

struct GpuParitcleBlockData
{
    uint32      _padding1;
    uint32      _padding2;
    uint32      _particleDataOffset;
    uint32      _particleDataCount;

    uint32      _allocatedParticleCount;
    uint32      _totalParticleCount;
    uint32      _spawnParticleCount;
    uint32      _deadParticleCount;
}

RWStructuredBuffer<GpuParitcleBlockData>    _gpuParticleBlockBuffer : register(u0);
StructuredBuffer<GpuParitcleBlockData>      _gpuParticleBlockBufferPrev : register(t0);
StructuredBuffer<GpuEmitterBlockData>       _gpuEmitterBlockBuffer : register(t1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectUpdateParticleBlock(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockBuffer[DTid.x];
    const uint destinationOffset = emitterBlock._particleBlockOffset;

    if (destinationOffset == kInvalidUint16)
        return;

    GpuParitcleBlockData blockData;

    if (emitterBlock._particleBlockOffsetPrev != kInvalidUint16)
    {
        blockData = _gpuParticleBlockBufferPrev[emitter._particleBlockOffsetPrev];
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

    _gpuParticleBlockBuffer[destinationOffset] = blockData;
}
