#include "PSInput.hlsli"

Texture2D g_sceneColorBuffer : register(t0, space8);

// Narkowicz fit
// https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/
float3 ACESFilm(float3 x)
{
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

float4 main(FullScreenPSInput input) : SV_TARGET
{
    int2 coord = int2(input.pos.xy);
    float4 sceneColor = g_sceneColorBuffer.Load(int3(coord, 0));
    return float4(ACESFilm(sceneColor.rgb), 1.0f);
}
