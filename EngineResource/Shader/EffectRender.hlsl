#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/Effect_RenderCommon.hlsl"
#include "Common/MaterialCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(column_major float4x4, _viewProjection)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, _rangeIndex)
END_PUSH_CONSTANT()

StructuredBuffer<GpuEmitterBlockData>                      _gpuEmitterBlockDataBuffer : register(t0);
StructuredBuffer<uint>                                     _gpuRenderWorkList : register(t1);
StructuredBuffer<GpuParticleData>                          _gpuParticleData : register(t2);
StructuredBuffer<GpuEffectRenderMaterialWorkListRange>     _gpuRenderMaterialWorkListRangeBuffer : register(t3);
StructuredBuffer<GpuEmitterConstantRenderData>             _gpuEmitterConstantRenderDataBuffer : register(t4);

EffectVSOutput VSMain(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    const EffectVertexData vertexData = decodeVertexData(vertexId);
    const GpuEffectRenderMaterialWorkListRange range = _gpuRenderMaterialWorkListRangeBuffer[_rangeIndex];
    const uint particleIndex = _gpuRenderWorkList[range._workListOffset + instanceId];
    const GpuParticleData particle = _gpuParticleData[particleIndex];

    EffectVSOutput output = (EffectVSOutput)0;
    output._clipDistance = IsFlagSet(particle._particleDataStatus, ParticleDataStatus_Alive) ? 1.f : -1.f;
    if (output._clipDistance < 0.f)
        return output;

    const GpuEmitterBlockData emitter = _gpuEmitterBlockDataBuffer[particle._emitterBlockIndex];
    const GpuEmitterConstantRenderData renderData = _gpuEmitterConstantRenderDataBuffer[emitter._emitterDataIndex];

    float3 position = vertexData._position * float3(particle._scale.xyz) * 0.1f;
    const float3 rotation = float3(particle._rotation.xyz);
    float3 sine, cosine;
    sincos(rotation, sine, cosine);
    position.yz = float2(position.y * cosine.x - position.z * sine.x, position.y * sine.x + position.z * cosine.x);
    position.xz = float2(position.x * cosine.y + position.z * sine.y, -position.x * sine.y + position.z * cosine.y);
    position.xy = float2(position.x * cosine.z - position.y * sine.z, position.x * sine.z + position.y * cosine.z);

    MaterialVSParametersIn materialInput = (MaterialVSParametersIn)0;
    materialInput._materialIndex = emitter._renderMaterialIndex;
    materialInput._worldPosition = position + float3(particle._position.xyz);
    materialInput._viewProjection = _viewProjection;
    const MaterialVSParametersOut materialOutput = materialVS(materialInput);

    output._position = materialOutput._clipPosition;
    output._texCoord = vertexData._texCoord;
    output._materialIndex = emitter._renderMaterialIndex;
    output._baseColor = float4(renderData._baseColor);
    output._emissiveColor = float3(renderData._emissiveColor.rgb) * renderData._emissiveBrightness;
    return output;
}

EffectPSOutput PSMain(EffectVSOutput input)
{
    MaterialPSParametersIn materialInput = (MaterialPSParametersIn)0;
    materialInput._materialIndex = input._materialIndex;
    const MaterialPSParametersOut materialOutput = materialPS(materialInput);

    EffectPSOutput output = (EffectPSOutput)0;
    output._baseColor = float4(materialOutput._baseColor * input._baseColor.rgb + input._emissiveColor, input._baseColor.a);
    return output;
}
