#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_SimulateCommon.hlsl"
#include "Common/MaterialCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(float, _deltaTime)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterBlockData>           _gpuEmitterBlockDataBuffer : register(t0);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataBuffer : register(t1);
StructuredBuffer<GpuEmitterWorkList>            _gpuEmitterWorkList : register(t2);
StructuredBuffer<ParticleData>                  _gpuParticleDataPrev : register(t3);
StructuredBuffer<EffectSimulationWorkListRange> _gpuSimulationWorkListRangeBuffer : register(t4);
StructuredBuffer<GpuEmitterBlockConstantData>   _gpuEmitterBlockConstantDataBuffer : register(t5);
StructuredBuffer<GpuParitcleBlockData>          _gpuParticleBlockDataPrev : register(t6);
RWStructuredBuffer<ParticleData>                _gpuParticleData : register(u0);

[numthreads(kParticleUpdateGroupThreadCount, 1, 1)]
void GpuEffectSimulate(uint3 groupId : SV_GroupID, uint3 threadId : SV_GroupThreadID)
{
    const EffectSimulationWorkListRange workListRange = _gpuSimulationWorkListRangeBuffer[0];
    const uint workListOffset = workListRange._workListOffset + groupId.x;

    const GpuEmitterWorkList emitterWorkList = _gpuEmitterWorkList[workListOffset];
    const uint emitterBlockIndex = emitterWorkList._emitterBlockIndex;
    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[emitterBlockIndex];
    const GpuEmitterBlockConstantData emitterBlockConstant = _gpuEmitterBlockConstantDataBuffer[emitterBlock._emitterIndex];

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[emitterBlock._particleBlockOffset];
    const uint particleDataOffset = particleBlockData._particleDataOffset;
    const uint particleDataOffsetPrev = particleBlockData._particleDataOffsetPrev;

    const uint particleLocalOffset = emitterWorkList._localOffset * kParticleUpdateGroupThreadCount + threadId.x;
    const uint particleIndex = particleDataOffset + particleLocalOffset;

    if (particleLocalOffset >= particleBlockData._totalParticleCount)
        return;

    uint previousParticleCount = 0;
    if (emitterBlock._particleBlockOffsetPrev != kInvalidUint16)
        previousParticleCount = _gpuParticleBlockDataPrev[emitterBlock._particleBlockOffsetPrev]._totalParticleCount;

    ParticleData particleData = (ParticleData)0;
    if (particleDataOffsetPrev == kInvalidUint32 || particleLocalOffset >= previousParticleCount)
    {
        MaterialSpawnParametersIn materialSpawnParametersIn = (MaterialSpawnParametersIn)0;
        materialSpawnParametersIn._randomSeed = generateRandomUint(emitterBlockConstant._emitterRandomSeed
            ^ (particleLocalOffset + particleBlockData._spawnSequence * kRandomSequenceSalt));
        materialSpawnParametersIn._position = emitterBlock._position;
        MaterialSpawnParametersOut materialSpawnParameterOut = materialSpawn(materialSpawnParametersIn);

        particleData._position = float16_t4(materialSpawnParameterOut._position, 1.f);
        particleData._rotation = float16_t4(materialSpawnParameterOut._rotation, 0.f);
        particleData._scale = float16_t4(1.f, 1.f, 1.f, 1.f);
        particleData._velocity = float16_t4(materialSpawnParameterOut._velocity, 0.f);
        particleData._acceleration = float16_t4(materialSpawnParameterOut._acceleration, 0.f);
    }
    else
    {
        particleData = _gpuParticleDataPrev[particleDataOffsetPrev + particleLocalOffset];
    }

    MaterialSimulateParametersIn materialSimulateParametersIn = (MaterialSimulateParametersIn)0;
    materialSimulateParametersIn._deltaTime = _deltaTime;
    materialSimulateParametersIn._position = float3(particleData._position.xyz);
    materialSimulateParametersIn._velocity = float3(particleData._velocity.xyz);
    materialSimulateParametersIn._acceleration = float3(particleData._acceleration.xyz);
    MaterialSimulateParametersOut materialSimulateParametersOut = materialSimulate(materialSimulateParametersIn);

    particleData._position = float16_t4(materialSimulateParametersOut._position, 1.f);
    particleData._velocity = float16_t4(materialSimulateParametersOut._velocity, 0.f);
    particleData._acceleration = float16_t4(materialSimulateParametersOut._acceleration, 0.f);

    _gpuParticleData[particleIndex] = particleData;
}