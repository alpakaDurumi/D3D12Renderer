#include "PSInput.hlsli"
#include "SurfaceData.hlsli"
#include "CameraConstants.hlsli"

struct GBufferOutput
{
    float4 baseColor : SV_Target0;
    float4 normal : SV_Target1;
    float4 metallicRoughness : SV_Target2;
};

GBufferOutput main(MeshPSInput input)
{
    SurfaceData data = CalcSurfaceData(input, cameraPos);
    
    GBufferOutput output;
    
    // Pack
    output.baseColor = float4(data.baseColor, 1.0f);
    output.normal = float4(data.normalWorld, 0.0f);
    output.metallicRoughness = float4(data.metallic, data.roughness, 0.0f, 0.0f);
    
    return output;
}
