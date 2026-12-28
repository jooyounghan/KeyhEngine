#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_SimulateCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(float, _deltaTime)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, workListRangeIndex)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterBlockData>                       _gpuEmitterBlockDataBuffer : register(t0);
StructuredBuffer<GpuParitcleBlockData>                      _gpuParticleBlockDataBufferPrev : register(t1);
StructuredBuffer<GpuParitcleBlockData>                      _gpuParticleBlockDataBuffer : register(t2);
StructuredBuffer<GpuEmitterWorkList>                        _gpuEmitterWorkList : register(t3);
StructuredBuffer<GpuParticleData>                           _gpuParticleDataPrev : register(t4);
StructuredBuffer<GpuEffectSimulationMaterialWorkListRange>  _gpuSimulationMaterialWorkListRangeBuffer : register(t5);
StructuredBuffer<GpuEmitterConstantData>                    _gpuEmitterConstantDataBuffer : register(t6);
RWStructuredBuffer<GpuParticleData>                         _gpuParticleData : register(u0);

#include "Common/MaterialCommon.hlsl"

[numthreads(kParticleUpdateGroupThreadCount, 1, 1)]
void GpuEffectSimulate(uint3 groupId : SV_GroupID, uint3 threadId : SV_GroupThreadID)
{
    const GpuEffectSimulationMaterialWorkListRange workListRange = _gpuSimulationMaterialWorkListRangeBuffer[workListRangeIndex];
    const uint workListOffset = workListRange._workListOffset + groupId.x;

    const GpuEmitterWorkList emitterWorkList = _gpuEmitterWorkList[workListOffset];
    const uint blockIndex = emitterWorkList._emitterBlockIndex;
    const GpuEmitterBlockData emitterBlock = _gpuEmitterBlockDataBuffer[blockIndex];

    const GpuParitcleBlockData particleBlockData = _gpuParticleBlockDataBuffer[blockIndex];

    const uint particleDataLocalIndex = emitterWorkList._localOffset * kParticleUpdateGroupThreadCount + threadId.x;
    const uint particleDataOffset = particleBlockData._particleDataOffset;
    const uint particleDataIndex = particleDataOffset + particleDataLocalIndex;

    if (particleDataLocalIndex >= particleBlockData._totalParticleCount)
    {
        _gpuParticleData[particleDataIndex]._particleDataStatus = ParticleDataStatus_None;
        return;
    }

    const uint surviveParticleCount = particleBlockData._surviveParticleCount;

    GpuParticleData particleData = (GpuParticleData)0;

    if (particleDataLocalIndex >= surviveParticleCount)
    {
        MaterialSpawnParametersIn materialSpawnParametersIn = (MaterialSpawnParametersIn)0;

        const uint particleRandomSeed = generateRandomUint(combineSeed(
            combineSeed(emitterBlock._emitterRandomSeed, particleDataLocalIndex)
            , particleBlockData._spawnSequence
        ));

        materialSpawnParametersIn._materialIndex = emitterBlock._simulationMaterialIndex;
        materialSpawnParametersIn._emitterDataIndex = emitterBlock._emitterDataIndex;
        materialSpawnParametersIn._randomSeed = particleRandomSeed;
        materialSpawnParametersIn._position = emitterBlock._position;

        MaterialSpawnParametersOut materialSpawnParameterOut = materialSpawn(materialSpawnParametersIn);

        particleData._position = float16_t4(materialSpawnParameterOut._position, 1.f);
        particleData._rotation = float16_t4(materialSpawnParameterOut._rotation, 0.f);
        particleData._scale = float16_t4(1.f, 1.f, 1.f, 1.f);
        particleData._velocity = float16_t4(materialSpawnParameterOut._velocity, 0.f);
        particleData._acceleration = float16_t4(materialSpawnParameterOut._acceleration, 0.f);
        particleData._particleDataStatus = ParticleDataStatus_Alive;

        const GpuEmitterConstantData emitterConstant = _gpuEmitterConstantDataBuffer[emitterBlock._emitterDataIndex];
        particleData._particleLifeTime = IsFlagSet(emitterConstant._spawnStatus, EmitterSpawnStatus_IsInfiniteParticle)
            ? -1.f : generateRandomFloat(emitterConstant._particleLifeTimeMin, emitterConstant._particleLifeTimeMax, particleRandomSeed);
        particleData._elapsedTime = 0.f;
    }
    else
    {
        const uint particleDataLoadOffsetPrev = particleBlockData._particleDataLoadOffsetPrev;
        particleData = _gpuParticleDataPrev[particleDataLoadOffsetPrev + particleDataLocalIndex];
        
        if (IsFlagSet(particleData._particleDataStatus, ParticleDataStatus_Alive) == false)
        {
            _gpuParticleData[particleDataIndex] = particleData;
            return;
        }

        particleData._elapsedTime += _deltaTime;
        if (particleData._particleLifeTime >= 0.f && particleData._elapsedTime > particleData._particleLifeTime)
        {
            particleData._particleDataStatus &= ~ParticleDataStatus_Alive;
            _gpuParticleData[particleDataIndex] = particleData;
            return;
        }
    }

    MaterialSimulateParametersIn materialSimulateParametersIn = (MaterialSimulateParametersIn)0;
    materialSimulateParametersIn._materialIndex = emitterBlock._simulationMaterialIndex;
    materialSimulateParametersIn._emitterDataIndex = emitterBlock._emitterDataIndex;
    materialSimulateParametersIn._deltaTime = _deltaTime;
    materialSimulateParametersIn._position = float3(particleData._position.xyz);
    materialSimulateParametersIn._velocity = float3(particleData._velocity.xyz);
    materialSimulateParametersIn._acceleration = float3(particleData._acceleration.xyz);
    MaterialSimulateParametersOut materialSimulateParametersOut = materialSimulate(materialSimulateParametersIn);

    particleData._emitterBlockIndex = blockIndex;
    particleData._position = float16_t4(materialSimulateParametersOut._position, 1.f);
    particleData._velocity = float16_t4(materialSimulateParametersOut._velocity, 0.f);
    particleData._acceleration = float16_t4(materialSimulateParametersOut._acceleration, 0.f);

    _gpuParticleData[particleDataIndex] = particleData;
}
