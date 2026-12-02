#include "Common/ShaderCommon.hlsl"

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
    uint16_t    _emitterDataIndex = kInvalidUint16;
    uint16_t    _padding1 = 0;
    uint32      _padding2 = 0;
    uint32      _particleDataOffset = 0;
    uint32      _particleDataCount = 0;

    uint32      _allocatedParticleCount = 0;
    uint32      _totalParticleCount = 0;
    uint32      _spawnParticleCount = 0;
    uint32      _deadParticleCount = 0;
}

[numthreads(32, 1, 1)]
void GpuEffectUpdateParticleBlock(uint3 DTid : SV_DispatchThreadID)
{

}