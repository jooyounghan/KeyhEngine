#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, commandKey)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, workListRangeIndex)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterConstantData>                        _gpuEmitterConstantDataBuffer : register(t0);
StructuredBuffer<GpuEmitterBlockData>                           _gpuEmitterBlockDataBuffer : register(t1);
StructuredBuffer<GpuParitcleBlockData>                          _gpuParticleBlockDataBuffer : register(t2);
RWStructuredBuffer<GpuEmitterWorkList>                          _gpuEmitterWorkList : register(u0);
RWStructuredBuffer<GpuEffectSimulationMaterialWorkListRange>    _gpuSimulationMaterialWorkListRangeBuffer : register(u1);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void GpuEffectGenerateSimulationCommand(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint workListCapacity = kMaxParticleCount / kParticleUpdateGroupThreadCount;
    uint materialWorkListStartOffset = 0;
    if (workListRangeIndex > 0)
    {
        const GpuEffectSimulationMaterialWorkListRange previousMaterialWorkListRange = _gpuSimulationMaterialWorkListRangeBuffer[workListRangeIndex - 1];
        materialWorkListStartOffset = min(previousMaterialWorkListRange._workListOffset + previousMaterialWorkListRange._workListCount, workListCapacity);
    }
    
    if (dispatchThreadId.x == 0)
        _gpuSimulationMaterialWorkListRangeBuffer[workListRangeIndex]._workListOffset = materialWorkListStartOffset;

    const uint blockIndex = dispatchThreadId.x;
    if (blockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[blockIndex];
    if (IsFlagSet(emitterBlock._emitterBlockStatus, EmitterBlockStatus_IsActive) == false)
        return;

    const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
    if (emitterConstant._simulationCommandKey != commandKey)
        return;

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[blockIndex];
    const uint requestedEmitterWorkListCount = divideRoundUp(particleBlockData._totalParticleCount, kParticleUpdateGroupThreadCount);

    uint materialLocalWorkListOffset = 0;
    InterlockedAdd(_gpuSimulationMaterialWorkListRangeBuffer[workListRangeIndex]._workListCount, requestedEmitterWorkListCount, materialLocalWorkListOffset);

    const uint materialWorkListCapacity = workListCapacity - materialWorkListStartOffset;
    const uint emitterWorkListStartOffset = materialWorkListStartOffset + min(materialLocalWorkListOffset, materialWorkListCapacity);
    const uint emitterWorkListCount = min(requestedEmitterWorkListCount, workListCapacity - emitterWorkListStartOffset);
    if (emitterWorkListCount < requestedEmitterWorkListCount)
    {
        // Return only the reservation that exceeds capacity; all valid reservations remain counted.
        InterlockedAdd(_gpuSimulationMaterialWorkListRangeBuffer[workListRangeIndex]._workListCount, emitterWorkListCount - requestedEmitterWorkListCount);
    }

    for (uint workListIndex = emitterWorkListStartOffset; workListIndex < emitterWorkListStartOffset + emitterWorkListCount; ++workListIndex)
    {        
        _gpuEmitterWorkList[workListIndex]._emitterBlockIndex = blockIndex;
        _gpuEmitterWorkList[workListIndex]._localOffset = workListIndex - emitterWorkListStartOffset;
    }
}
