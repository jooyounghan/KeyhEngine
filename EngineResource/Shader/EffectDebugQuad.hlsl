#include "Common/ShaderCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(column_major float4x4, _viewProjection)
    DEFINE_PUSH_CONSTANT_PARAMETER(float4, _centerAndHalfSize)
END_PUSH_CONSTANT()

float4 VSMain(float4 position : POSITION0, float4 particlePosition : POSITION1) : SV_POSITION
{
    float4 clipPosition = mul(_viewProjection, float4(particlePosition.xyz, 1.0f));
    // Keep the debug quad size constant on screen after perspective division.
    clipPosition.xy += (_centerAndHalfSize.xy + position.xy * _centerAndHalfSize.zw) * clipPosition.w;
    return clipPosition;
}

float4 PSMain() : SV_TARGET
{
    return float4(0.0f, 1.0f, 0.0f, 1.0f);
}
