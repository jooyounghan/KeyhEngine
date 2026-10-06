BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(TestMaterialB)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float,   _dummy)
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
