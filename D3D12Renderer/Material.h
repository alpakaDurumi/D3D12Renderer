#pragma once

#include <array>
#include <cstddef>

#include <DirectXMath.h>
#include <Windows.h>
#include <d3d12.h>

#include "Asset.h"
#include "ConstantData.h"
#include "RendererConfig.h"
#include "View.h"

enum class TextureSlot
{
    BASE_COLOR,
    NORMALMAP,
    METALLIC_ROUGHNESS,
    HEIGHTMAP,
    NUM_TEXTURE_SLOTS
};

enum class RenderingPath
{
    FORWARD,
    DEFERRED,
    NUM_RENDERING_PATHS
};

class DescriptorAllocation;
class SceneManager;

class Material
{
public:
    Material(DescriptorAllocation&& allocation);

    void SetBaseColorFactor(DirectX::XMFLOAT3 baseColorFactor);    // linear color
    void SetMetallicFactor(float metallicFactor);
    void SetRoughnessFactor(float roughnessFactor);

    void SetTexture(TextureSlot slot, const AssetID& id);
    void SetTextureAddressingMode(TextureSlot textureSlot, TextureAddressingMode addressingMode);
    void SetTextureAddressingModes(
        TextureAddressingMode baseColorAddressingMode,
        TextureAddressingMode normalMapAddressingMode,
        TextureAddressingMode metallicRoughnessAddressingMode,
        TextureAddressingMode heightMapAddressingMode);

    void UpdateTextureIndices(const SceneManager& sceneManager);

    void SetTextureTileScale(TextureSlot textureSlot, float tileScale);
    void SetTextureTileScales(float baseColor, float normal, float metallicRoughness, float height);

    MaterialConstantData* GetConstantDataPtr();

    D3D12_CPU_DESCRIPTOR_HANDLE GetCbvHandle() const;

    void InitCbv(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS gpuPtr);

    void CopyDataFrom(const Material& src);

    RenderingPath GetRenderingPath() const;

    void SetRenderingPath(RenderingPath path);

private:
    void BuildTextureIndices(const SceneManager& sceneManager);

    MaterialConstantData m_constantData;
    ConstantBufferView m_cbv;

    std::array<AssetID, static_cast<std::size_t>(TextureSlot::NUM_TEXTURE_SLOTS)> m_textures;
    bool m_textureChanged = false;

    RenderingPath m_renderingPath;
};
