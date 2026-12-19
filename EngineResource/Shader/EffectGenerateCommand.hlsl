#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, commandKey)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDataBuffer : register(t1);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBuffer : register(t2);
RWStructuredBuffer<EffectCounter>               _gpuEffectCounterBuffer : register(u0);
RWStructuredBuffer<GpuEmitterWorkList>          _gpuEmitterWorkList : register(u1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectGenerateSimulationCommand(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint emitterBlockIndex = dispatchThreadId.x;
    if (emitterBlockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[emitterBlockIndex];
    const uint particleBlockOffset = emitterBlock._particleBlockOffset;

    if (particleBlockOffset == kInvalidUint16)
        return;

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[particleBlockOffset];
    const uint totalParticleCount = particleBlockData._totalParticleCount;

    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterIndex];
    if (emitterBlockConstant._simulationCommandKey != commandKey)
        return;

    const uint alignedWorkListCount = divideRoundUp(totalParticleCount, kParticleUpdateGroupThreadCount);

    uint workListOffset = 0;
    InterlockedAdd(_gpuEffectCounterBuffer[0]._simulationWorkListCounter, alignedWorkListCount, workListOffset);

    for (uint idx = workListOffset; idx < workListOffset + alignedWorkListCount; ++idx)
    {        
        _gpuEmitterWorkList[idx]._emitterBlockIndex = emitterBlockIndex;
        _gpuEmitterWorkList[idx]._localOffset = workListOffset - idx;
    }
}
