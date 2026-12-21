#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, commandKey)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, workListRangeIndex)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDataBuffer : register(t1);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBuffer : register(t2);
RWStructuredBuffer<GpuEmitterWorkList>          _gpuEmitterWorkList : register(u0);
RWStructuredBuffer<EffectSimulationWorkListRange> _gpuSimulationWorkListRangeBuffer : register(u1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectGenerateSimulationCommand(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint workListCapacity = kMaxParticleCount / kParticleUpdateGroupThreadCount;
    uint materialWorkListOffset = 0;
    if (workListRangeIndex > 0)
    {
        const EffectSimulationWorkListRange previousRange = _gpuSimulationWorkListRangeBuffer[workListRangeIndex - 1];
        materialWorkListOffset = min(previousRange._workListOffset + previousRange._workListCount, workListCapacity);
    }
    
    if (dispatchThreadId.x == 0)
        _gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListOffset = materialWorkListOffset;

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

    uint localWorkListOffset = 0;
    InterlockedAdd(_gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListCount, alignedWorkListCount, localWorkListOffset);

    const uint remainingCapacity = workListCapacity - materialWorkListOffset;
    const uint rangeOffset = materialWorkListOffset + min(localWorkListOffset, remainingCapacity);
    const uint rangeCount = min(alignedWorkListCount, workListCapacity - rangeOffset);
    if (rangeCount < alignedWorkListCount)
    {
        // Return only the reservation that exceeds capacity; all valid reservations remain counted.
        InterlockedAdd(_gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListCount, rangeCount - alignedWorkListCount);
    }

    for (uint idx = rangeOffset; idx < rangeOffset + rangeCount; ++idx)
    {        
        _gpuEmitterWorkList[idx]._emitterBlockIndex = emitterBlockIndex;
        _gpuEmitterWorkList[idx]._localOffset = rangeOffset - idx;
    }
}
