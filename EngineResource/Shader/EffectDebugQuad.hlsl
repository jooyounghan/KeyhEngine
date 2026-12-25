#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"

StructuredBuffer<GpuParticleData> _gpuParticleData : register(t0);

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(column_major float4x4, _viewProjection)
    DEFINE_PUSH_CONSTANT_PARAMETER(float4, _centerAndHalfSize)
END_PUSH_CONSTANT()

struct DebugVertexOutput
{
    float4  _position : SV_POSITION;
    float   _clipDistance : SV_ClipDistance0;
};

DebugVertexOutput VSMain(float4 position : POSITION0, uint instanceId : SV_InstanceID)
{
    const GpuParticleData particle = _gpuParticleData[instanceId];
    float4 clipPosition = mul(_viewProjection, float4(particle._position.xyz, 1.0f));
    // Keep the debug quad size constant on screen after perspective division.
    clipPosition.xy += (_centerAndHalfSize.xy + position.xy * _centerAndHalfSize.zw) * clipPosition.w;
    DebugVertexOutput output;
    output._position = clipPosition;
    output._clipDistance = IsFlagSet(particle._particleDataStatus, ParticleDataStatus_Alive) ? 1.f : -1.f;
    return output;
}

float4 PSMain() : SV_TARGET
{
    return float4(0.0f, 1.0f, 0.0f, 1.0f);
}
