#include "pch.h"

#include "Material.h"

#include "SceneManager.h"

using namespace DirectX;

Material::Material(DescriptorAllocation&& allocation)
    : m_cbv(std::move(allocation))
{
    m_textureAddressingModes.fill(TextureAddressingMode::WRAP);

    SetTexture(TextureSlot::ALBEDO, "builtin://texture/white");
    SetTexture(TextureSlot::NORMALMAP, "builtin://texture/flat_normal");
    SetTexture(TextureSlot::HEIGHTMAP, "builtin://texture/black");

    m_constantData.SetAmbient(XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f));
    m_constantData.SetSpecular(XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
    m_constantData.shininess = 1.0f;
    m_renderingPath = RenderingPath::DEFERRED;
}

void Material::SetAmbient(DirectX::XMFLOAT4 ambient)
{
    m_constantData.SetAmbient(ambient);
}

void Material::SetSpecular(DirectX::XMFLOAT4 specular)
{
    m_constantData.SetSpecular(specular);
}

void Material::SetShininess(float shininess)
{
    m_constantData.shininess = shininess;
}

void Material::SetTexture(TextureSlot slot, const AssetID& id)
{
    m_textures[static_cast<UINT>(slot)] = id;
    m_textureChanged = true;
}

void Material::SetTextureAddressingMode(TextureSlot textureSlot, TextureAddressingMode addressingMode)
{
    m_textureAddressingModes[static_cast<UINT>(textureSlot)] = addressingMode;
}

void Material::SetTextureAddressingModes(TextureAddressingMode albedoAddressingMode, TextureAddressingMode normalMapAddressingMode, TextureAddressingMode heightMapAddressingMode)
{
    SetTextureAddressingMode(TextureSlot::ALBEDO, albedoAddressingMode);
    SetTextureAddressingMode(TextureSlot::NORMALMAP, normalMapAddressingMode);
    SetTextureAddressingMode(TextureSlot::HEIGHTMAP, heightMapAddressingMode);
}

void Material::BuildSamplerIndices(TextureFiltering filtering)
{
    for (UINT i = 0; i < static_cast<UINT>(TextureSlot::NUM_TEXTURE_SLOTS); ++i)
    {
        m_constantData.samplerIndices[i] = CalcSamplerIndex(filtering, m_textureAddressingModes[i]);
    }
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

void Material::SetTextureTileScales(float albedo, float normal, float height)
{
    SetTextureTileScale(TextureSlot::ALBEDO, albedo);
    SetTextureTileScale(TextureSlot::NORMALMAP, normal);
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
    m_textureAddressingModes = src.m_textureAddressingModes;
    m_renderingPath = src.m_renderingPath;
    m_textureChanged = true;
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
