#pragma once

#include "../SharedConfig.h"
#include "CameraConstants.hlsli"
#include "LightConstants.hlsli"
#include "SurfaceData.hlsli"
#include "Shadow.hlsli"

static const float PI = 3.14159265f;

// Lower bound of roughness (before squaring) for analytical lights. Reduces specular aliasing.
// Same value as Frostbite. Requires fp32 math.
static const float MIN_PERCEPTUAL_ROUGHNESS = 0.045f;

cbuffer GlobalConstants : register(b2, space0)
{
    uint numLights;
};

float CalcAttenuation(float dist, float range)
{
    // Linear attenuation
    static const float fallOffStart = 0.4f;
    
    return saturate((range - dist) / (range - fallOffStart));
}

float CalcAngularAttenuation(LightConstants light, float3 lightToPixel)
{
    float cosTheta = dot(lightToPixel, light.lightDir);
    
    return saturate((cosTheta - light.cosOuterAngle) / (light.cosInnerAngle - light.cosOuterAngle));
}

// GGX normal distribution function. a2 = alpha^2
// alpha = perceptualRoughness^2
float D_GGX(float nDotH, float a2)
{
    float d = nDotH * nDotH * (a2 - 1.0f) + 1.0f;
    return a2 / (PI * d * d);
}

// Height-correlated Smith G, already divided by (4 * nDotL * nDotV)
float V_Smith(float nDotV, float nDotL, float a2)
{
    float gv = nDotL * sqrt(nDotV * nDotV * (1.0f - a2) + a2);
    float gl = nDotV * sqrt(nDotL * nDotL * (1.0f - a2) + a2);
    return 0.5f / max(gv + gl, 1e-5f);
}

float3 F_Schlick(float3 f0, float vDotH)
{
    return f0 + (1.0f - f0) * pow(1.0f - vDotH, 5.0f);
}

float3 SpecularBRDF(float nDotV, float nDotL, float nDotH, float perceptualRoughness, float3 F)
{
    float alpha = max(perceptualRoughness, MIN_PERCEPTUAL_ROUGHNESS);
    alpha *= alpha;
    float a2 = alpha * alpha;
    
    return D_GGX(nDotH, a2) * V_Smith(nDotV, nDotL, a2) * F;
}

float3 DiffuseBRDF(float3 baseColor, float metallic, float3 F)
{
    return (1.0f - F) * baseColor * (1.0f - metallic) / PI;
}

float3 EvaluateDirectLight(SurfaceData data, LightConstants light, float3 toLightWorld, float3 toCameraWorld, float lightFactor)
{
    float3 halfWay = normalize(toLightWorld + toCameraWorld);
    
    float nDotL = saturate(dot(data.normalWorld, toLightWorld));
    float nDotV = saturate(dot(data.normalWorld, toCameraWorld));
    float nDotH = saturate(dot(data.normalWorld, halfWay));
    float vDotH = saturate(dot(toCameraWorld, halfWay));

    float3 f0 = lerp(0.04f, data.baseColor, data.metallic);
    float3 F = F_Schlick(f0, vDotH);

    float3 brdf = DiffuseBRDF(data.baseColor, data.metallic, F) + SpecularBRDF(nDotV, nDotL, nDotH, data.roughness, F);
    float3 radiance = light.lightColor * light.lightIntensity * lightFactor;

    return brdf * radiance * nDotL;
}

float3 CalcLighting(SurfaceData data, float2 pixPos, float viewDepth, float3 posWorld)
{
    float3 toCameraWorld = normalize(cameraPos - posWorld);

    uint csmIdx;
    float alpha;
    CalcCSMIndex(viewDepth, csmIdx, alpha);

    // Pass random rotation to PCF based on IGN
    float noise = InterleavedGradientNoise(pixPos);
    float angle = noise * 2.0f * 3.141592f;
    float2x2 rot = float2x2(cos(angle), -sin(angle), sin(angle), cos(angle));

    static const float filterSize = 5.0f;

    float3 total = float3(0.0f, 0.0f, 0.0f);

    [loop]
    for (uint i = 0; i < numLights; ++i)
    {
        LightConstants light = LightConstantBuffers[i];
        
        float shadowFactor;
        
        // Directional
        if (light.type == LIGHT_TYPE_DIRECTIONAL)
        {
            // First cascade
            {
                float2 lightTexCoord;
                float z = WorldToShadowUV(posWorld, light.viewProjection[csmIdx], lightTexCoord);
        
                shadowFactor = PCFDirectional(light.idxInArray, csmIdx, filterSize, lightTexCoord, z, rot);
            }
        
            // Second cascade. Only apply when overlapping can occur.
            if (csmIdx < MAX_CASCADES - 1)
            {
                float2 lightTexCoord;
                float z = WorldToShadowUV(posWorld, light.viewProjection[csmIdx + 1], lightTexCoord);
        
                float t = PCFDirectional(light.idxInArray, csmIdx + 1, filterSize, lightTexCoord, z, rot);
                shadowFactor = lerp(shadowFactor, t, alpha);
            }
            
            // Shading in world space
            float3 toLightWorld = -light.lightDir;
            total += EvaluateDirectLight(data, light, toLightWorld, toCameraWorld, shadowFactor);
        }
        // Point
        else if (light.type == LIGHT_TYPE_POINT)
        {
            float dist = distance(light.lightPos, posWorld);
            float normalizedDist = dist / light.range;
            
            float3 toLightWorld = normalize(light.lightPos - posWorld);
            
            float factor = CalcAttenuation(dist, light.range) * PCFPoint(light.idxInArray, filterSize, -toLightWorld, normalizedDist, rot);
            
            total += EvaluateDirectLight(data, light, toLightWorld, toCameraWorld, factor);
        }
        // Spot
        else if (light.type == LIGHT_TYPE_SPOT)
        {
            float3 toLightWorld = normalize(light.lightPos - posWorld);
            float dist = distance(light.lightPos, posWorld);

            float distAtt = CalcAttenuation(dist, light.range);
            float angularAtt = CalcAngularAttenuation(light, -toLightWorld);
            
            float2 lightTexCoord;
            float z = WorldToShadowUV(posWorld, light.viewProjection[0], lightTexCoord);
            
            float factor = distAtt * angularAtt * PCFSpot(light.idxInArray, filterSize, lightTexCoord, z, rot);
            
            total += EvaluateDirectLight(data, light, toLightWorld, toCameraWorld, factor);
        }
    }

    return total;
}
