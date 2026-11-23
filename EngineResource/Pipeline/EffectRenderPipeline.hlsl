#include "Common/ShaderCommon.hlsl"
#include "Common/EffectCommon.hlsl"

BEGIN_PUSH_CONSTANT()
    DEFINE_PUSH_CONSTANT_PARAMETER(uint, frameBufferIndex)
END_PUSH_CONSTANT()

// struct MeshFrameData
// {
//     column_major float4x4 _viewProjection;
//     float3 _cameraPosition;
//     float _specularPower;
//     uint _diffuseIndex;
//     uint _specularIndex;
//     uint _normalIndex;
//     uint _samplerIndex;
// };

// struct VS_INPUT
// {
//     float4 _position : POSITION0;
//     float4 _normal : NORMAL0;
//     float4 _tangent : TANGENT0;
//     float2 _texCoord : TEXCOORD0;
// };

// struct VS_OUTPUT
// {
//     float4 _position : SV_POSITION;
//     float2 _texCoord : TEXCOORD0;
//     float3 _worldPosition : TEXCOORD1;
//     float3 _normal : NORMAL0;
//     float4 _tangent : TANGENT0;
// };

// float3 safeNormalize(float3 value, float3 fallback)
// {
//     float lengthSquared = dot(value, value);
//     return lengthSquared > kNormalizeEpsilon ? value * rsqrt(max(lengthSquared, kNormalizeEpsilon)) : fallback;
// }

// float3 linearToSrgb(float3 color)
// {
//     static const float kLinearThreshold = 0.0031308f;
//     static const float kLinearScale = 12.92f;
//     static const float kSrgbScale = 1.055f;
//     static const float kSrgbOffset = 0.055f;
//     static const float kInverseGamma = 1.0f / 2.4f;
//     return lerp(color * kLinearScale, kSrgbScale * pow(color, kInverseGamma) - kSrgbOffset,
//         step(kLinearThreshold, color));
// }

// VS_OUTPUT VSMain(VS_INPUT input)
// {
//     ConstantBuffer<MeshFrameData> frame = ResourceDescriptorHeap[frameBufferIndex];
//     VS_OUTPUT output;
//     // This example renders the mesh with an identity world transform.
//     output._position = mul(frame._viewProjection, input._position);
//     output._worldPosition = input._position.xyz;
//     output._normal = input._normal.xyz;
//     // Stored FBX UVs use a bottom-left origin; DDS sampling uses a top-left origin.
//     // Reversing V also reverses the tangent-space bitangent.
//     output._tangent = float4(input._tangent.xyz, -input._tangent.w);
//     output._texCoord = float2(input._texCoord.x, 1.0f - input._texCoord.y);
//     return output;
// }

// float4 PSMain(VS_OUTPUT input) : SV_TARGET
// {
//     ConstantBuffer<MeshFrameData> frame = ResourceDescriptorHeap[frameBufferIndex];
//     Texture2D<float4> diffuseTexture = ResourceDescriptorHeap[frame._diffuseIndex];
//     Texture2D<float4> specularTexture = ResourceDescriptorHeap[frame._specularIndex];
//     Texture2D<float4> normalTexture = ResourceDescriptorHeap[frame._normalIndex];
//     SamplerState textureSampler = SamplerDescriptorHeap[frame._samplerIndex];

//     float3 baseNormal = safeNormalize(input._normal, float3(0.0f, 0.0f, 1.0f));
//     float3 tangentAxis = abs(baseNormal.y) < 0.999f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
//     float3 fallbackTangent = safeNormalize(cross(tangentAxis, baseNormal), float3(1.0f, 0.0f, 0.0f));
//     float3 tangent = safeNormalize(input._tangent.xyz - baseNormal * dot(baseNormal, input._tangent.xyz), fallbackTangent);
//     float handedness = input._tangent.w < 0.0f ? -1.0f : 1.0f;
//     float3 bitangent = cross(baseNormal, tangent) * handedness;

//     // BC5 contains normal X/Y; reconstruct the positive tangent-space Z.
//     float2 normalXY = normalTexture.Sample(textureSampler, input._texCoord).rg * 2.0f - 1.0f;
//     float normalZ = sqrt(saturate(1.0f - dot(normalXY, normalXY)));
//     float3 normal = safeNormalize(tangent * normalXY.x + bitangent * normalXY.y + baseNormal * normalZ, baseNormal);

//     // The diffuse SRV is sRGB; sampling already converts it to linear color.
//     float3 albedo = diffuseTexture.Sample(textureSampler, input._texCoord).rgb;
//     float specularMask = specularTexture.Sample(textureSampler, input._texCoord).r;
//     float3 lightDirection = normalize(kLightDirection);
//     float3 viewDirection = safeNormalize(frame._cameraPosition - input._worldPosition, baseNormal);
//     float3 halfDirection = safeNormalize(lightDirection + viewDirection, baseNormal);
//     float diffuse = saturate(dot(normal, lightDirection));
//     float specular = diffuse > 0.0f ? pow(saturate(dot(normal, halfDirection)), frame._specularPower) : 0.0f;
//     float3 linearColor = albedo * (kAmbientStrength + kDiffuseStrength * diffuse)
//         + kSpecularStrength * specularMask * specular;

//     // TestRenderTargetState uses an UNorm target rather than an sRGB target.
//     return float4(linearToSrgb(saturate(linearColor)), 1.0f);
// }