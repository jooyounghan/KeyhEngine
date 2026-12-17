#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/Effect_SimulateCommon.hlsl"
#include "Common/MaterialCommon.hlsl"

StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBuffer : register(t0);
StructuredBuffer<GpuEmitterWorkList>            _gpuEmitterWorkList : register(t1);

[numthreads(kParticleUpdateGroupThreadCount, 1, 1)]
void GpuEffectSimulate(uint3 groupId : SV_GroupID, uint3 threadId : SV_GroupThreadID)
{
    const uint workListOffset = groupId.x;
    const GpuEmitterWorkList emitterWorkList = _gpuEmitterWorkList[workListOffset];

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[emitterWorkList._emitterBlockIndex];
    const uint particleLocalOffset = workListOffset * kParticleUpdateGroupThreadCount + threadId.x;

    if (particleLocalOffset >= particleBlockData._totalParticleCount)
        return;

    MaterialSpawnParametersIn materialSpawnParametersIn = MaterialSpawnParametersIn();
    MaterialSpawnParametersOut materialSpawnParameterOut = materialSpawn(materialSpawnParametersIn);

    MaterialSimulateParametersIn materialSimulateParametersIn = MaterialSimulateParametersIn();
    MaterialSimulateParametersOut materialSimulateParametersOut = materialSimulate(materialSimulateParametersIn);
}