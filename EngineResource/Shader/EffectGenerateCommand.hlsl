#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, commandKey)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, workListRangeIndex)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, initializeRange)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, commandKeyHigh)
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

StructuredBuffer<GpuParticleData> _gpuParticleDataBuffer : register(t3);
RWStructuredBuffer<uint> _renderWorkList : register(u2);
RWStructuredBuffer<GpuEffectRenderMaterialWorkListRange> _ranges : register(u3);

[numthreads(kParticleBlockUpdateThreadCount, 1, 1)]
void EffectGenerateRenderCommand(uint3 groupId : SV_GroupID, uint3 threadId : SV_GroupThreadID)
{
    if (initializeRange != 0)
    {
        if (threadId.x == 0)
        {
            uint offset = 0;
            if (workListRangeIndex > 0)
            {
                const GpuEffectRenderMaterialWorkListRange previous = _ranges[workListRangeIndex - 1];
                offset = previous._workListOffset + previous._instanceCount;
            }
            GpuEffectRenderMaterialWorkListRange range = (GpuEffectRenderMaterialWorkListRange)0;
            range._workListOffset = min(offset, kMaxParticleCount);
            range._indexCountPerInstance = 6;
            _ranges[workListRangeIndex] = range;
        }
        return;
    }

    const uint blockIndex = groupId.x;
    if (blockIndex >= kMaxEmitterCount)
        return;

    const GpuEmitterBlockData emitter = _gpuEmitterBlockDataBuffer[blockIndex];
    if (IsFlagSet(emitter._emitterBlockStatus, EmitterBlockStatus_IsActive) == false)
        return;
    const uint2 renderCommandKey = _gpuEmitterConstantDataBuffer[emitter._emitterDataIndex]._renderCommandKey;
    if (any(renderCommandKey != uint2(commandKey, commandKeyHigh)))
        return;

    const GpuParitcleBlockData block = _gpuParticleBlockDataBuffer[blockIndex];
    if (block._particleDataOffset >= kMaxParticleCount)
        return;

    const uint count = min(block._totalParticleCount, kMaxParticleCount - block._particleDataOffset);
    const uint offset = _ranges[workListRangeIndex]._workListOffset;
    for (uint localIndex = threadId.x; localIndex < count; localIndex += kParticleBlockUpdateThreadCount)
    {
        const uint particleIndex = block._particleDataOffset + localIndex;
        if (IsFlagSet(_gpuParticleDataBuffer[particleIndex]._particleDataStatus, ParticleDataStatus_Alive) == false)
            continue;

        uint destination;
        InterlockedAdd(_ranges[workListRangeIndex]._instanceCount, 1, destination);
        // Particle blocks occupy disjoint regions within the global particle capacity.
        _renderWorkList[offset + destination] = particleIndex;
    }
}
