cbuffer pushConstant : register(b0)
{
    float4 _viewport;
};

struct UIQuadData
{
    float4 _rect;
};

struct UIDrawArgument
{
    float4 _color;
};

struct UIDrawCommand
{
    uint _quadId;
    uint _argumentId;
};

StructuredBuffer<UIQuadData> _quads : register(t0);
StructuredBuffer<UIDrawArgument> _arguments : register(t1);
StructuredBuffer<UIDrawCommand> _commands : register(t2);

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
    const UIDrawCommand command = _commands[instanceId];
    const float4 rect = _quads[command._quadId]._rect;
    const float2 pixelPosition = rect.xy + corners[vertexId] * rect.zw;
    UIVertexOutput output;
    output._position = float4(
        pixelPosition.x * 2.0f / _viewport.x - 1.0f,
        1.0f - pixelPosition.y * 2.0f / _viewport.y,
        0.0f,
        1.0f
    );
    output._color = _arguments[command._argumentId]._color;
    return output;
}

float4 PSMain(UIVertexOutput input) : SV_TARGET
{
    return input._color;
}