#include "Common/ShaderCommon.hlsl"
#include "Common/TestPipelineCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, cbvIndex)
END_PUSH_CONSTANT()


#ifdef USE_MATERIAL
#include "VirtualMaterial.hlsl"
#endif

VS_OUTPUT VSMain(VS_INPUT input)
{
    materialVS(input);

    VS_OUTPUT output;

    output._position = float4(input._position, 1.0f);
    output._normal = input._normal;
    output._texCoord = input._texCoord;

    return output;
}

float4 PSMain(VS_OUTPUT input) : SV_TARGET
{
    float3 color = materialPS(input);    
    return float4(color, 0.5f);
}