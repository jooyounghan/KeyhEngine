struct MaterialSpawnParametersIn
{
    uint   _materialIndex;
    uint   _randomSeed;
    float3 _position;
    float3 _velocity;
    float3 _acceleration;
};

struct MaterialSpawnParametersOut
{
    uint   _materialIndex;
    float3 _position;
    float3 _rotation;
    float3 _velocity;
    float3 _acceleration;
};

struct MaterialSimulateParametersIn
{
    uint   _materialIndex;
    float  _deltaTime;
    float3 _position;
    float3 _velocity;
    float3 _acceleration;
};

struct MaterialSimulateParametersOut
{
    float3 _position;
    float3 _velocity;
    float3 _acceleration;
};

MaterialSpawnParametersOut materialSpawn(in MaterialSpawnParametersIn input);
MaterialSimulateParametersOut materialSimulate(in MaterialSimulateParametersIn input);

