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
    uint materialWorkListStartOffset = 0;
    if (workListRangeIndex > 0)
    {
        const EffectSimulationWorkListRange previousMaterialWorkListRange = _gpuSimulationWorkListRangeBuffer[workListRangeIndex - 1];
        materialWorkListStartOffset = min(previousMaterialWorkListRange._workListOffset + previousMaterialWorkListRange._workListCount, workListCapacity);
    }
    
    if (dispatchThreadId.x == 0)
        _gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListOffset = materialWorkListStartOffset;

    const uint emitterBlockIndex = dispatchThreadId.x;
    if (emitterBlockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[emitterBlockIndex];
    const uint particleBlockOffset = emitterBlock._particleBlockOffset;

    if (particleBlockOffset == kInvalidUint16)
        return;

    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterIndex];
    if (emitterBlockConstant._simulationCommandKey != commandKey)
        return;

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[particleBlockOffset];
    const uint requestedEmitterWorkListCount = divideRoundUp(particleBlockData._totalParticleCount, kParticleUpdateGroupThreadCount);

    uint materialLocalWorkListOffset = 0;
    InterlockedAdd(_gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListCount, requestedEmitterWorkListCount, materialLocalWorkListOffset);

    const uint materialWorkListCapacity = workListCapacity - materialWorkListStartOffset;
    const uint emitterWorkListStartOffset = materialWorkListStartOffset + min(materialLocalWorkListOffset, materialWorkListCapacity);
    const uint emitterWorkListCount = min(requestedEmitterWorkListCount, workListCapacity - emitterWorkListStartOffset);
    if (emitterWorkListCount < requestedEmitterWorkListCount)
    {
        // Return only the reservation that exceeds capacity; all valid reservations remain counted.
        InterlockedAdd(_gpuSimulationWorkListRangeBuffer[workListRangeIndex]._workListCount, emitterWorkListCount - requestedEmitterWorkListCount);
    }

    for (uint workListIndex = emitterWorkListStartOffset; workListIndex < emitterWorkListStartOffset + emitterWorkListCount; ++workListIndex)
    {        
        _gpuEmitterWorkList[workListIndex]._emitterBlockIndex = emitterBlockIndex;
        _gpuEmitterWorkList[workListIndex]._localOffset = emitterWorkListStartOffset - workListIndex;
    }
}
