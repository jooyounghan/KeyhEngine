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
    GET_MATERIAL_CONSTANT(SimulationMaterial, simulationMaterial, input._materialIndex);
    return (MaterialSpawnParametersOut)0;
}

MaterialSimulateParametersOut materialSimulate(in MaterialSimulateParametersIn input)
{
    GET_MATERIAL_CONSTANT(SimulationMaterial, simulationMaterial, input._materialIndex);
    return (MaterialSimulateParametersOut)0;
}

