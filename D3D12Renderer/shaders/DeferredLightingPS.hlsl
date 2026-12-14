#include "../SharedConfig.h"
#include "Lighting.hlsli"
#include "PSInput.hlsli"
#include "SurfaceData.hlsli"
#include "CameraConstants.hlsli"

// GBuffers & depth buffer
Texture2D g_gBuffers[NUM_GBUFFER_SLOTS] : register(t0, space5);
Texture2D g_depthBuffer : register(t0, space6);

float4 main(FullScreenPSInput input) : SV_TARGET
{
    SurfaceData data;

    // Sample GBuffers
    int2 texCoord = int2(input.pos.xy);
    float4 packed = g_gBuffers[GBUFFER_SLOT_NORMAL].Load(int3(texCoord, 0));
    data.albedo = float4(g_gBuffers[GBUFFER_SLOT_ALBEDO].Load(int3(texCoord, 0)).rgb, 1.0f);
    data.ambient = float4(g_gBuffers[GBUFFER_SLOT_MAT_AMBIENT].Load(int3(texCoord, 0)).rgb, 1.0f);
    data.specular = float4(g_gBuffers[GBUFFER_SLOT_MAT_SPECULAR].Load(int3(texCoord, 0)).rgb, 1.0f);
    data.normalWorld = packed.xyz;
    data.shininess = packed.w;

    // reconstruct world position
    float depth = g_depthBuffer.Load(int3(texCoord, 0)).r;
    float4 ndc = float4(input.texCoord.x * 2.0f - 1.0f, 1.0f - input.texCoord.y * 2.0f, depth, 1.0f);
    float4 posView = mul(ndc, invProj);
    posView /= posView.w; // perspective division
    float3 posWorld = mul(posView, invView).xyz;

    return float4(CalcLighting(data, input.pos.xy, posView.z, posWorld), 1.0f);
}
