BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(TestMaterial_2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor2)
END_DEFINE_MATERIAL_CONSTANT_BUFFER()

void materialVS(inout VS_INPUT input)
{
    GET_MATERIAL_CONSTANT(TestMaterialB, testMaterialB, cbvIndex);
    input._position.xy += testMaterialB._translation1;
    input._position.xy += testMaterialB._translation2;
}

float3 materialPS(VS_OUTPUT input)
{
    GET_MATERIAL_CONSTANT(TestMaterialB, testMaterialB, cbvIndex);
    return testMaterialB._baseColor;
}
