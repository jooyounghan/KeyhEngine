#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/Effect_SimulateCommon.hlsl"
#include "Common/MaterialCommon.hlsl"

StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDataBuffer : register(t0);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBuffer : register(t1);
StructuredBuffer<GpuEmitterWorkList>            _gpuEmitterWorkList : register(t2);
StructuredBuffer<ParticleData>                  _gpuParticleDataPrev : register(t3);
StructuredBuffer<EffectSimulationWorkListRange> _gpuSimulationWorkListRangeBuffer : register(t4);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t5);
RWStructuredBuffer<ParticleData>                _gpuParticleData : register(u0);

[numthreads(kParticleUpdateGroupThreadCount, 1, 1)]
void GpuEffectSimulate(uint3 groupId : SV_GroupID, uint3 threadId : SV_GroupThreadID)
{
    const EffectSimulationWorkListRange workListRange = _gpuSimulationWorkListRangeBuffer[0];
    if (groupId.x >= workListRange._workListCount)
        return;
    const uint workListOffset = workListRange._workListOffset + groupId.x;

    const GpuEmitterWorkList emitterWorkList = _gpuEmitterWorkList[workListOffset];
    const uint emitterBlockIndex = emitterWorkList._emitterBlockIndex;
    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[emitterBlockIndex];
    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterIndex];

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[emitterBlockIndex];
    const uint particleDataOffset = particleBlockData._particleDataOffset;
    const uint particleDataOffsetPrev = particleBlockData._particleDataOffsetPrev;

    const uint particleIndex = workListOffset * kParticleUpdateGroupThreadCount + threadId.x;
    const uint particleLocalOffset = particleIndex - particleDataOffset;

    if (particleLocalOffset >= particleBlockData._totalParticleCount)
        return;

    ParticleData particleData = (ParticleData)0;
    if (particleDataOffsetPrev == kInvalidUint16)
    {
        MaterialSpawnParametersIn materialSpawnParametersIn = (MaterialSpawnParametersIn)0;
        MaterialSpawnParametersOut materialSpawnParameterOut = materialSpawn(materialSpawnParametersIn);

        particleData._position = float16_t4(materialSpawnParameterOut._position, 1.f);
        particleData._rotation = float16_t4(materialSpawnParameterOut._rotation, 0.f);
        particleData._scale = float16_t4(1.f, 1.f, 1.f, 1.f);
        particleData._velocity = float16_t4(materialSpawnParameterOut._velocity, 0.f);
        particleData._acceleration = float16_t4(materialSpawnParameterOut._acceleration, 0.f);
    }
    else
    {
        particleData = _gpuParticleDataPrev[particleDataOffsetPrev];
    }

    MaterialSimulateParametersIn materialSimulateParametersIn = (MaterialSimulateParametersIn)0;
    MaterialSimulateParametersOut materialSimulateParametersOut = materialSimulate(materialSimulateParametersIn);

    _gpuParticleData[particleDataOffset] = particleData;
}