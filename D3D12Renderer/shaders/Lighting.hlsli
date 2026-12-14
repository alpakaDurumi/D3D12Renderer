#pragma once

#include "../SharedConfig.h"
#include "CameraConstants.hlsli"
#include "LightConstants.hlsli"
#include "SurfaceData.hlsli"
#include "Shadow.hlsli"

cbuffer GlobalConstants : register(b2, space0)
{
    uint numLights;
};

// Shading in world space
float3 PhongReflection(LightConstants light, float3 toLightWorld, float3 toCameraWorld, float lightFactor, float3 texColor, float3 normalWorld,
    float3 materialSpecular, float shininess)
{
    float3 halfWay = normalize(toLightWorld + toCameraWorld);
    
    // Diffuse
    float nDotL = max(dot(normalWorld, toLightWorld), 0.0f);
    float3 diffuse = texColor * nDotL * light.lightColor * light.lightIntensity;
    
    // Specular
    float nDotH = max(dot(normalWorld, halfWay), 0.0f);
    float3 specular = pow(nDotH, shininess) * materialSpecular * light.lightColor * light.lightIntensity;

    return (diffuse + specular) * lightFactor;
}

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

    float3 total = data.ambient.rgb * data.albedo.rgb;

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
            total += PhongReflection(light, toLightWorld, toCameraWorld, shadowFactor, data.albedo.rgb, data.normalWorld, data.specular.rgb, data.shininess);
        }
        // Point
        else if (light.type == LIGHT_TYPE_POINT)
        {
            float dist = distance(light.lightPos, posWorld);
            float normalizedDist = dist / light.range;
            
            float3 toLightWorld = normalize(light.lightPos - posWorld);
            
            float factor = CalcAttenuation(dist, light.range) * PCFPoint(light.idxInArray, filterSize, -toLightWorld, normalizedDist, rot);
            
            total += PhongReflection(light, toLightWorld, toCameraWorld, factor, data.albedo.rgb, data.normalWorld, data.specular.rgb, data.shininess);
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
            
            total += PhongReflection(light, toLightWorld, toCameraWorld, factor, data.albedo.rgb, data.normalWorld, data.specular.rgb, data.shininess);
        }
    }

    return total;
}
