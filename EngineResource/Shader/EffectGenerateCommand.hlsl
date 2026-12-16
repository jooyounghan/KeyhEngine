#include "Common/EffectCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, cbvIndex)
END_PUSH_CONSTANT(

StructuredBuffer<GpuEmitterConstantData>        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t1);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDatauffer : register(t2);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBufferPrev : register(t3);
RWStructuredBuffer<GpuParitcleBlockData>        _gpuParticleBlockDataBuffer : register(u0);
RWStructuredBuffer<uint>                        _gpuParticleBlockCounterBuffer : register(u1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectGenerateSimulationCommand(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= kMaxEmitterCount)
        return;

}
