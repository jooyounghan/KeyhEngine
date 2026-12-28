struct MaterialVSParametersIn
{
    uint                    _materialIndex;
    float3                  _worldPosition;
    column_major float4x4   _viewProjection;
};

struct MaterialVSParametersOut
{
    float4 _clipPosition;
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
    float4                  _position : SV_POSITION;
    float                   _clipDistance : SV_ClipDistance0;
    float2                  _texCoord : TEXCOORD0;
    nointerpolation uint    _materialIndex : TEXCOORD1;
    nointerpolation float4  _baseColor : COLOR0;
    nointerpolation float3  _emissiveColor : COLOR1;
};

struct EffectPSOutput
{
    float4  _baseColor : SV_TARGET0;
};