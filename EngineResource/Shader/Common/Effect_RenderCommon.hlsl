struct MaterialVSParametersIn
{
    uint   _materialIndex;
    float3 _worldPosition;
};

struct MaterialVSParametersOut
{
    float3 _clipPosition;
};

struct MaterialPSParametersIn
{
    uint   _materialIndex;
};

struct MaterialPSParametersOut
{
    float3 _baseColor;
};

MaterialVSParametersOut materialVS(in MaterialVSParametersIn input);
MaterialPSParametersOut materialPS(in MaterialPSParametersIn input);

struct EffectVSOutput
{
    float4  _position : SV_POSITION;
    float2  _texCoord : TEXCOORD;
};

struct EffectPSOutput
{
    float4  _baseColor : SV_TARGET0;
};