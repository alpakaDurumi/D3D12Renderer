#include "pch.h"

#include "Material.h"

#include "SceneManager.h"

using namespace DirectX;

Material::Material(DescriptorAllocation&& allocation)
    : m_cbv(std::move(allocation))
{
    SetTexture(TextureSlot::BASE_COLOR, "builtin://texture/white");
    SetTexture(TextureSlot::NORMALMAP, "builtin://texture/flat_normal");
    SetTexture(TextureSlot::METALLIC_ROUGHNESS, "builtin://texture/white");
    SetTexture(TextureSlot::HEIGHTMAP, "builtin://texture/white");

    SetTextureAddressingModes(TextureAddressingMode::WRAP, TextureAddressingMode::WRAP, TextureAddressingMode::WRAP, TextureAddressingMode::WRAP);

    m_renderingPath = RenderingPath::DEFERRED;
}

void Material::SetBaseColorFactor(DirectX::XMFLOAT3 baseColorFactor)
{
    m_constantData.baseColorFactor = baseColorFactor;
}

void Material::SetMetallicFactor(float metallicFactor)
{
    m_constantData.metallicFactor = metallicFactor;
}

void Material::SetRoughnessFactor(float roughnessFactor)
{
    m_constantData.roughnessFactor = roughnessFactor;
}

void Material::SetTexture(TextureSlot slot, const AssetID& id)
{
    m_textures[static_cast<UINT>(slot)] = id;
    m_textureChanged = true;
}

void Material::SetTextureAddressingMode(TextureSlot textureSlot, TextureAddressingMode addressingMode)
{
    m_constantData.textureAddressingModes[static_cast<UINT>(textureSlot)] = static_cast<UINT>(addressingMode);
}

void Material::SetTextureAddressingModes(
    TextureAddressingMode baseColorAddressingMode,
    TextureAddressingMode normalMapAddressingMode,
    TextureAddressingMode metallicRoughnessAddressingMode,
    TextureAddressingMode heightMapAddressingMode)
{
    SetTextureAddressingMode(TextureSlot::BASE_COLOR, baseColorAddressingMode);
    SetTextureAddressingMode(TextureSlot::NORMALMAP, normalMapAddressingMode);
    SetTextureAddressingMode(TextureSlot::METALLIC_ROUGHNESS, metallicRoughnessAddressingMode);
    SetTextureAddressingMode(TextureSlot::HEIGHTMAP, heightMapAddressingMode);
}

void Material::UpdateTextureIndices(const SceneManager& sceneManager)
{
    if (m_textureChanged)
        BuildTextureIndices(sceneManager);
}

void Material::SetTextureTileScale(TextureSlot textureSlot, float tileScale)
{
    m_constantData.textureTileScales[static_cast<UINT>(textureSlot)] = tileScale;
}

void Material::SetTextureTileScales(float baseColor, float normal, float metallicRoughness, float height)
{
    SetTextureTileScale(TextureSlot::BASE_COLOR, baseColor);
    SetTextureTileScale(TextureSlot::NORMALMAP, normal);
    SetTextureTileScale(TextureSlot::METALLIC_ROUGHNESS, metallicRoughness);
    SetTextureTileScale(TextureSlot::HEIGHTMAP, height);
}

MaterialConstantData* Material::GetConstantDataPtr()
{
    return &m_constantData;
}

D3D12_CPU_DESCRIPTOR_HANDLE Material::GetCbvHandle() const
{
    return m_cbv.GetHandle();
}

void Material::InitCbv(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS gpuPtr)
{
    m_cbv.Init(pDevice, gpuPtr, sizeof(MaterialConstantData));
}

void Material::CopyDataFrom(const Material& src)
{
    m_constantData = src.m_constantData;
    m_textures = src.m_textures;
    m_textureChanged = true;
    m_renderingPath = src.m_renderingPath;
}

RenderingPath Material::GetRenderingPath() const
{
    return m_renderingPath;
}

void Material::SetRenderingPath(RenderingPath path)
{
    m_renderingPath = path;
}

void Material::BuildTextureIndices(const SceneManager& sceneManager)
{
    for (UINT i = 0; i < static_cast<UINT>(TextureSlot::NUM_TEXTURE_SLOTS); ++i)
        m_constantData.textureIndices[i] = sceneManager.GetAssetTextureIndex(m_textures[i]);
    m_textureChanged = false;
}
