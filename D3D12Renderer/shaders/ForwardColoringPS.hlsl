#include "Lighting.hlsli"
#include "PSInput.hlsli"
#include "SurfaceData.hlsli"
#include "CameraConstants.hlsli"

float4 main(MeshPSInput input) : SV_TARGET
{
    SurfaceData data = CalcSurfaceData(input, cameraPos);
    return float4(CalcLighting(data, input.pos.xy, input.pos.w, input.posWorld), 1.0f);
}
