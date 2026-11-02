struct VS_INPUT
{
    float3 _position : POSITION0;
    float3 _normal   : NORMAL0;
    float2 _texCoord : TEXCOORD0;
};

struct VS_OUTPUT
{
    float4 _position : SV_POSITION;
    float3 _normal   : NORMAL;
    float2 _texCoord : TEXCOORD;
};

void materialVS(inout VS_INPUT input);
float4 materialPS(VS_OUTPUT input);

#define USE_MATERIAL
