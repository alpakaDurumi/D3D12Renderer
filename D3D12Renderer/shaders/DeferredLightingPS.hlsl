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
    data.baseColor = g_gBuffers[GBUFFER_SLOT_BASE_COLOR].Load(int3(texCoord, 0)).rgb;
    data.normalWorld = g_gBuffers[GBUFFER_SLOT_NORMAL].Load(int3(texCoord, 0)).xyz;
    float4 packed = g_gBuffers[GBUFFER_SLOT_METALLIC_ROUGHNESS].Load(int3(texCoord, 0));
    data.metallic = packed.r;
    data.roughness = packed.g;

    // reconstruct world position
    float depth = g_depthBuffer.Load(int3(texCoord, 0)).r;
    float4 ndc = float4(input.texCoord.x * 2.0f - 1.0f, 1.0f - input.texCoord.y * 2.0f, depth, 1.0f);
    float4 posView = mul(ndc, invProj);
    posView /= posView.w; // perspective division
    float3 posWorld = mul(posView, invView).xyz;

    return float4(CalcLighting(data, input.pos.xy, posView.z, posWorld), 1.0f);
}
