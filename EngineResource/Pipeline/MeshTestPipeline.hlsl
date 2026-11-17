#include "Common/ShaderCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(column_major float4x4, viewProjection)
END_PUSH_CONSTANT()

struct VS_INPUT
{
    float4 _position : POSITION0;
    float2 _texCoord : TEXCOORD0;
};

struct VS_OUTPUT
{
    float4 _position : SV_POSITION;
    float2 _texCoord : TEXCOORD0;
};

VS_OUTPUT VSMain(VS_INPUT input)
{
    VS_OUTPUT output;
    output._position = mul(viewProjection, input._position);
    output._texCoord = input._texCoord;
    return output;
}

float4 PSMain(VS_OUTPUT input) : SV_TARGET
{
    return float4(saturate(input._texCoord.x), saturate(input._texCoord.y),
        saturate(1.0f - input._texCoord.x), 1.0f);
}
