BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(RenderMaterial)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(uint,    _materialBitFlag)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float,   _alpha)
END_DEFINE_MATERIAL_CONSTANT_BUFFER()

DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName0, 0);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName1, 1);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName2, 2);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName3, 3);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName4, 4);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName5, 5);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName6, 6);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(RenderMaterial, _materialBitFlag, _bitFlagName7, 7);

MaterialVSParametersOut materialVS(in MaterialVSParametersIn input)
{
    MaterialVSParametersOut output = (MaterialVSParametersOut)0;
    output._clipPosition = mul(input._viewProjection, float4(input._worldPosition, 1.f));
    return output;
}

MaterialPSParametersOut materialPS(in MaterialPSParametersIn input)
{
    GET_MATERIAL_CONSTANT(RenderMaterial, renderMaterial, NonUniformResourceIndex(input._materialIndex));

    const GpuEmitterConstantRenderData renderData = _gpuEmitterConstantRenderDataBuffer[input._emitterDataIndex];

    MaterialPSParametersOut output = (MaterialPSParametersOut)0;
    output._baseColor = float4(renderMaterial._baseColor1, renderMaterial._alpha) * float4(renderData._baseColor);
    output._emissiveColor = renderMaterial._baseColor2 * float3(renderData._emissiveColor.rgb) * renderData._emissiveBrightness;
    return output;
}
