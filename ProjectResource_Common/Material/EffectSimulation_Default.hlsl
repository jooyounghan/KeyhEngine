BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(SimulationMaterial)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(uint,    _materialBitFlag)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float2,  _translation2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor1)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float3,  _baseColor2)
    DEFINE_MATERIAL_CONSTANT_PARAMETER(float,   _alpha)
END_DEFINE_MATERIAL_CONSTANT_BUFFER()

DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName0, 0);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName1, 1);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName2, 2);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName3, 3);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName4, 4);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName5, 5);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName6, 6);
DEFINE_MATERIAL_BIT_FLAG_PARAMETER(SimulationMaterial, _materialBitFlag, _bitFlagName7, 7);

MaterialSpawnParametersOut materialSpawn(in MaterialSpawnParametersIn input)
{
    const float vertical = generateRandomFloat(-1.f, 1.f, input._randomSeed, kRandomSequenceSalt);
    const float angle = generateRandomFloat(0.f, 6.28318530718f, input._randomSeed, kRandomSequenceSalt * 2u);
    const float radius = 0.25f * pow(generateRandomFloat(input._randomSeed, kRandomSequenceSalt * 3u), 1.f / 3.f);
    const float horizontal = sqrt(max(1.f - vertical * vertical, 0.f));
    float sine;
    float cosine;
    sincos(angle, sine, cosine);

    MaterialSpawnParametersOut output = (MaterialSpawnParametersOut)0;
    output._materialIndex = input._materialIndex;
    output._position = input._position + radius * float3(horizontal * cosine, vertical, horizontal * sine);
    output._velocity = input._velocity;
    output._acceleration = input._acceleration;
    return output;
}

MaterialSimulateParametersOut materialSimulate(in MaterialSimulateParametersIn input)
{
    MaterialSimulateParametersOut output = (MaterialSimulateParametersOut)0;
    // output._acceleration = float3(0.f, -9.81f, 0.f);
    output._acceleration = float3(0.f, 0.f, 0.f);
    output._velocity = input._velocity + output._acceleration * input._deltaTime;
    output._position = input._position + input._velocity * input._deltaTime
        + 0.5f * output._acceleration * input._deltaTime * input._deltaTime;
    return output;
}
