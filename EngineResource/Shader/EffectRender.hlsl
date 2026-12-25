#include "Common/ShaderCommon.hlsl"
#include "Common/Effect_Common.hlsl"
#include "Common/RandomCommon.hlsl"
#include "Common/Effect_RenderCommon.hlsl"
#include "Common/MaterialCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(float, _deltaTime)
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, workListRangeIndex)
END_PUSH_CONSTANT()

EffectVSOutput VSMain(uint instanceId : SV_InstanceID)
{
    MaterialVSParametersIn materialVSParametersIn = (MaterialVSParametersIn)0;
    MaterialVSParametersOut materialVSParametersOut = materialVS(materialVSParametersIn);

    EffectVSOutput output = (EffectVSOutput)0;
    return output;
}

EffectPSOutput PSMain(EffectVSOutput input) : SV_TARGET
{
    MaterialPSParametersIn materialPSParametersIn = (MaterialPSParametersIn)0;
    MaterialPSParametersOut materialPSParametersOut = materialPS(materialPSParametersIn);

    EffectPSOutput output = (EffectPSOutput)0;
    output._baseColor = float4(1.f, 0.f, 0.f, 1.f);
    return output;
}