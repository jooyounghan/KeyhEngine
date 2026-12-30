cbuffer pushConstant : register(b0)
{
    float4  _viewport;
    uint    _textureIndex;
    uint    _samplerIndex;
    uint2   _padding;
};

struct UIMsdfDrawArgument
{
    float4 _rect;
    float4 _uvRect;
    float4 _color;
};

StructuredBuffer<UIMsdfDrawArgument> _arguments : register(t0);

struct UITextVertexOutput
{
    float4                  _position : SV_POSITION;
    float2                  _uv : TEXCOORD0;
    nointerpolation float4  _color : COLOR0;
};

UITextVertexOutput VSMain(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    const float2 corners[6] = {
        float2(0.0f, 0.0f), float2(1.0f, 0.0f), float2(0.0f, 1.0f),
        float2(0.0f, 1.0f), float2(1.0f, 0.0f), float2(1.0f, 1.0f)
    };

    const UIMsdfDrawArgument argument = _arguments[instanceId];
    const float2 position = argument._rect.xy + corners[vertexId] * argument._rect.zw;

    UITextVertexOutput output;
    output._position = float4(position.x * 2.0f / _viewport.x - 1.0f,
        1.0f - position.y * 2.0f / _viewport.y, 0.0f, 1.0f);
    output._uv = argument._uvRect.xy + corners[vertexId] * argument._uvRect.zw;
    output._color = argument._color;
    return output;
}

float4 PSMain(UITextVertexOutput input) : SV_TARGET
{
    Texture2D<float4> atlas = ResourceDescriptorHeap[_textureIndex];
    SamplerState atlasSampler = SamplerDescriptorHeap[_samplerIndex];

    const float3 msdf = atlas.Sample(atlasSampler, input._uv).rgb;
    const float medianDistance = max(min(msdf.r, msdf.g), min(max(msdf.r, msdf.g), msdf.b));

    uint width;
    uint height;
    atlas.GetDimensions(width, height);
    const float2 unitRange = _viewport.z / float2(width, height);
    const float2 screenTexSize = 1.0f / max(fwidth(input._uv), float2(1e-6f, 1e-6f));
    const float screenRange = max(0.5f * dot(unitRange, screenTexSize), 1.0f);
    const float opacity = saturate((medianDistance - 0.5f) * screenRange + 0.5f);
    return float4(input._color.rgb, input._color.a * opacity);
}
