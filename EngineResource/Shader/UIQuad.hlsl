cbuffer pushConstant : register(b0)
{
    float4 _viewport;
};

struct UIDrawArgument
{
    float4 _rect;
    float4 _color;
};

StructuredBuffer<UIDrawArgument> _arguments : register(t0);

struct UIVertexOutput
{
    float4 _position : SV_POSITION;
    nointerpolation float4 _color : COLOR0;
};

UIVertexOutput VSMain(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    const float2 corners[6] = {
        float2(0.0f, 0.0f), float2(1.0f, 0.0f), float2(0.0f, 1.0f),
        float2(0.0f, 1.0f), float2(1.0f, 0.0f), float2(1.0f, 1.0f)
    };
    const UIDrawArgument argument = _arguments[instanceId];
    const float2 pixelPosition = argument._rect.xy + corners[vertexId] * argument._rect.zw;
    UIVertexOutput output;
    output._position = float4(
        pixelPosition.x * 2.0f / _viewport.x - 1.0f,
        1.0f - pixelPosition.y * 2.0f / _viewport.y,
        0.0f,
        1.0f
    );
    output._color = argument._color;
    return output;
}

float4 PSMain(UIVertexOutput input) : SV_TARGET
{
    return input._color;
}