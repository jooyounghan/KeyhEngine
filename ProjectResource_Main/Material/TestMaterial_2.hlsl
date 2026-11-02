BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(TestMaterial_2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(uint,    _materialBitFlag)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float,   _alpha)
END_DEFINE_MATERIAL_CONSTANT_BUFFER()

DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName0, 0);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName1, 1);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName2, 2);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName3, 3);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName4, 4);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName5, 5);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName6, 6);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(TestMaterial_2, _materialBitFlag, _bitFlagName7, 7);

void materialVS(inout VS_INPUT input)
{
    GET_MATERIAL_CONSTANT(TestMaterial_2, testMaterial, cbvIndex);
    input._position.xy += get_bitFlagName1(testMaterial) ? testMaterial._translation1 : testMaterial._translation2;
}

float4 materialPS(VS_OUTPUT input)
{
    GET_MATERIAL_CONSTANT(TestMaterial_2, testMaterial, cbvIndex);
    return float4(get_bitFlagName2(testMaterial) ? testMaterial._baseColor1 : testMaterial._baseColor2, testMaterial._alpha);
}
