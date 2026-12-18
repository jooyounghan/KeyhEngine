#include "Common/ShaderCommon.hlsl"
#include "Common/TestPipelineCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, cbvIndex)
END_PUSH_CONSTANT()

#include "Common/MaterialCommon.hlsl"

VS_OUTPUT VSMain(VS_INPUT input)
{
    materialVS(input);

    VS_OUTPUT output = (VS_OUTPUT)0;

    output._position = float4(input._position, 1.0f);
    output._normal = input._normal;
    output._texCoord = input._texCoord;

    return output;
}

float4 PSMain(VS_OUTPUT input) : SV_TARGET
{
    return materialPS(input);
}