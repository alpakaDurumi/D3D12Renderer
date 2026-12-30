#pragma once

#include "POM.hlsli"
#include "PSInput.hlsli"

Texture2D g_textures[] : register(t0, space1);

// Dynamic samplers for ordinary texture sampling
SamplerState g_samplers[] : register(s0, space0);

struct SurfaceData
{
    float4 albedo;
    float4 ambient;
    float4 specular;
    float3 normalWorld;
    float shininess;
};

struct MaterialConstants
{
    float3 materialAmbient;
    float3 materialSpecular;
    float shininess;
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
    uint albedoIdx = textureIndices[0];
    uint normalMapIdx = textureIndices[1];
    uint heightMapIdx = textureIndices[2];

    uint4 textureAddressingModes = material.textureAddressingModes;
    uint albedoSamplerIdx = textureAddressingModes[0];
    uint normalMapSamplerIdx = textureAddressingModes[1];
    uint heightMapSamplerIdx = textureAddressingModes[2];

    float4 textureTileScales = material.textureTileScales;
    float albedoScale = textureTileScales[0];
    float normalMapScale = textureTileScales[1];
    float heightMapScale = textureTileScales[2];

    Texture2D albedo = g_textures[NonUniformResourceIndex(albedoIdx)];
    Texture2D normalMap = g_textures[NonUniformResourceIndex(normalMapIdx)];
    Texture2D heightMap = g_textures[NonUniformResourceIndex(heightMapIdx)];

    SamplerState albedoSampler = g_samplers[NonUniformResourceIndex(albedoSamplerIdx)];
    SamplerState normalMapSampler = g_samplers[NonUniformResourceIndex(normalMapSamplerIdx)];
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
    float2 albedoTexCoord = texCoord * albedoScale / heightMapScale;
    float2 normalMapTexCoord = texCoord * normalMapScale / heightMapScale;

    // Sample textures
    float3 texColor = albedo.Sample(albedoSampler, albedoTexCoord).rgb;
    float3 normal = normalMap.Sample(normalMapSampler, normalMapTexCoord).rgb * 2.0f - 1.0f;
    float3 normalWorld = normalize(mul(normal, TBN));

    data.albedo = float4(texColor, 1.0f);
    data.ambient = float4(material.materialAmbient, 1.0f);
    data.specular = float4(material.materialSpecular, 1.0f);
    data.normalWorld = normalWorld;
    data.shininess = material.shininess;

    return data;
}
