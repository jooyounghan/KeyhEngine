cbuffer pushConstant : register(b0)
{
    float4 _viewportAndOrigin;
    float4 _rectSize;
    float4 _color;
};

struct UIVertexOutput
{
    float4 _position : SV_POSITION;
};

UIVertexOutput VSMain(uint vertexId : SV_VertexID)
{
    const float2 corners[6] = {
        float2(0.0f, 0.0f), float2(1.0f, 0.0f), float2(0.0f, 1.0f),
        float2(0.0f, 1.0f), float2(1.0f, 0.0f), float2(1.0f, 1.0f)
    };
    const float2 pixelPosition = _viewportAndOrigin.zw + corners[vertexId] * _rectSize.xy;
    UIVertexOutput output;
    output._position = float4(
        pixelPosition.x * 2.0f / _viewportAndOrigin.x - 1.0f,
        1.0f - pixelPosition.y * 2.0f / _viewportAndOrigin.y,
        0.0f,
        1.0f
    );
    return output;
}

float4 PSMain() : SV_TARGET
{
    return _color;
}