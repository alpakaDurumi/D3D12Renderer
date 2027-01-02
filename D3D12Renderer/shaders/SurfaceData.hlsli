#pragma once

#include "POM.hlsli"
#include "PSInput.hlsli"

Texture2D g_textures[] : register(t0, space1);

// Dynamic samplers for ordinary texture sampling
SamplerState g_samplers[] : register(s0, space0);

struct SurfaceData
{
    float3 baseColor;
    float metallic;
    float3 normalWorld;
    float roughness;
};

struct MaterialConstants
{
    float3 baseColorFactor;
    float metallicFactor;
    float roughnessFactor;
    uint4 textureIndices;
    uint4 textureAddressingModes;
    float4 textureTileScales;
};

ConstantBuffer<MaterialConstants> MaterialConstantBuffers[] : register(b0, space1);

SurfaceData CalcSurfaceData(MeshPSInput input, float3 cameraPos)
{
    SurfaceData data;

    // Index textures and samplers
    uint materialIdx = input.materialIndex;
    MaterialConstants material = MaterialConstantBuffers[NonUniformResourceIndex(materialIdx)];

    uint4 textureIndices = material.textureIndices;
    uint baseColorIdx = textureIndices[0];
    uint normalMapIdx = textureIndices[1];
    uint metallicRoughnessIdx = textureIndices[2];
    uint heightMapIdx = textureIndices[3];

    uint4 textureAddressingModes = material.textureAddressingModes;
    uint baseColorSamplerIdx = textureAddressingModes[0];
    uint normalMapSamplerIdx = textureAddressingModes[1];
    uint metallicRoughnessSamplerIdx = textureAddressingModes[2];
    uint heightMapSamplerIdx = textureAddressingModes[3];

    float4 textureTileScales = material.textureTileScales;
    float baseColorScale = textureTileScales[0];
    float normalMapScale = textureTileScales[1];
    float metallicRoughnessScale = textureTileScales[2];
    float heightMapScale = textureTileScales[3];

    Texture2D baseColor = g_textures[NonUniformResourceIndex(baseColorIdx)];
    Texture2D normalMap = g_textures[NonUniformResourceIndex(normalMapIdx)];
    Texture2D metallicRoughness = g_textures[NonUniformResourceIndex(metallicRoughnessIdx)];
    Texture2D heightMap = g_textures[NonUniformResourceIndex(heightMapIdx)];

    SamplerState baseColorSampler = g_samplers[NonUniformResourceIndex(baseColorSamplerIdx)];
    SamplerState normalMapSampler = g_samplers[NonUniformResourceIndex(normalMapSamplerIdx)];
    SamplerState metallicRoughnessSampler = g_samplers[NonUniformResourceIndex(metallicRoughnessSamplerIdx)];
    SamplerState heightMapSampler = g_samplers[NonUniformResourceIndex(heightMapSamplerIdx)];

    // Set up TBN matrix
    // Per-pixel bitangent as in MikkTSpace: do not normalize or orthogonalize interpolated T and N.
    float3 T = input.tangentWorld;
    float3 N = input.normalWorld;
    float3 B = input.tangentW * cross(N, T);
    float3x3 TBN = float3x3(T, B, N);

    // Transform the view vector with inverse(TBN)
    // inverse(TBN) has columns cross(B, N), cross(N, T), cross(T, B), divided by det.
    // The result is normalized, so only the sign of det is needed. With C = cross(N, T):
    //   det = dot(T, cross(B, N))
    //       = dot(B, cross(N, T))     cyclic property of the scalar triple product
    //       = dot(tangentW * C, C)    B = tangentW * C
    //       = tangentW * dot(C, C)    dot(C, C) > 0, so sign(det) = tangentW
    float3 toCameraWorld = normalize(cameraPos - input.posWorld);
    float3 toCameraTangent = normalize(input.tangentW * float3(
        dot(toCameraWorld, cross(B, N)),
        dot(toCameraWorld, cross(N, T)),
        dot(toCameraWorld, cross(T, B))));

    float2 texCoord = ParallaxMapping(input.texCoord * heightMapScale, toCameraTangent, heightMap, heightMapSampler);
    float2 baseColorTexCoord = texCoord * baseColorScale / heightMapScale;
    float2 normalMapTexCoord = texCoord * normalMapScale / heightMapScale;
    float2 metallicRoughnessTexCoord = texCoord * metallicRoughnessScale / heightMapScale;

    // Sample textures
    float3 texColor = baseColor.Sample(baseColorSampler, baseColorTexCoord).rgb;
    float3 normal = normalMap.Sample(normalMapSampler, normalMapTexCoord).rgb * 2.0f - 1.0f;
    float3 normalWorld = normalize(mul(normal, TBN));
    float3 orm = metallicRoughness.Sample(metallicRoughnessSampler, metallicRoughnessTexCoord).rgb;     // TODO: use Ambient Occlusion for R channel

    data.baseColor = texColor * material.baseColorFactor;
    data.metallic = orm.b * material.metallicFactor;
    data.normalWorld = normalWorld;
    data.roughness = orm.g * material.roughnessFactor;

    return data;
}
