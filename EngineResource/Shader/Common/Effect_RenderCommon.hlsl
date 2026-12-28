struct MaterialVSParametersIn
{
    uint                    _materialIndex;
    uint                    _emitterDataIndex;
    float3                  _worldPosition;
    column_major float4x4   _viewProjection;
};

struct MaterialVSParametersOut
{
    float4 _clipPosition;
};

struct MaterialPSParametersIn
{
    uint    _materialIndex;
    uint    _emitterDataIndex;
};

struct MaterialPSParametersOut
{
    float4 _baseColor;
    float3 _emissiveColor;
};

MaterialVSParametersOut materialVS(in MaterialVSParametersIn input);
MaterialPSParametersOut materialPS(in MaterialPSParametersIn input);

struct EffectVSOutput
{
    float4                  _position : SV_POSITION;
    float                   _clipDistance : SV_ClipDistance0;
    float2                  _texCoord : TEXCOORD0;
    nointerpolation uint    _materialIndex : TEXCOORD1;
    nointerpolation uint    _emitterDataIndex : TEXCOORD2;
    nointerpolation float   _frameProgress : TEXCOORD3;
};

struct EffectPSOutput
{
    float4  _baseColor : SV_TARGET0;
};
