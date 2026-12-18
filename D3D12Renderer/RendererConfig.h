#pragma once

#include <cassert>

#include <Windows.h>
#include <dxgiformat.h>

#include "SharedConfig.h"

inline constexpr UINT FrameCount = 2;

// Swap chain
inline constexpr DXGI_FORMAT BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
inline constexpr DXGI_FORMAT BackBufferRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

// Intermediate render targets
inline constexpr DXGI_FORMAT SceneColorBufferFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
inline constexpr DXGI_FORMAT ToneMappedBufferFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
inline constexpr DXGI_FORMAT MaskBufferFormat = DXGI_FORMAT_R8_UNORM;

// Main depth stencil buffer
inline constexpr DXGI_FORMAT DepthStencilBufferFormat = DXGI_FORMAT_R24G8_TYPELESS;
inline constexpr DXGI_FORMAT DepthStencilBufferDsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
inline constexpr DXGI_FORMAT DepthStencilBufferSrvFormat = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;

// Shadow depth buffer (for all light types)
inline constexpr DXGI_FORMAT ShadowDepthBufferFormat = DXGI_FORMAT_R32_TYPELESS;
inline constexpr DXGI_FORMAT ShadowDepthBufferDsvFormat = DXGI_FORMAT_D32_FLOAT;
inline constexpr DXGI_FORMAT ShadowDepthBufferSrvFormat = DXGI_FORMAT_R32_FLOAT;

// Point light shadow map
inline constexpr DXGI_FORMAT PointShadowMapFormat = DXGI_FORMAT_R32_TYPELESS;
inline constexpr DXGI_FORMAT PointShadowMapRtvFormat = DXGI_FORMAT_R32_FLOAT;
inline constexpr DXGI_FORMAT PointShadowMapSrvFormat = DXGI_FORMAT_R32_FLOAT;

enum class TextureFiltering
{
    POINT,
    BILINEAR,
    ANISOTROPIC_X2,
    ANISOTROPIC_X4,
    ANISOTROPIC_X8,
    ANISOTROPIC_X16,
    NUM_TEXTURE_FILTERINGS
};

enum class TextureAddressingMode
{
    WRAP,
    MIRROR,
    CLAMP,
    BORDER,
    MIRROR_ONCE,
    NUM_TEXTURE_ADDRESSING_MODES
};

inline UINT CalcSamplerIndex(TextureFiltering filtering, TextureAddressingMode addressingMode)
{
    return static_cast<UINT>(TextureAddressingMode::NUM_TEXTURE_ADDRESSING_MODES) * static_cast<UINT>(filtering) + static_cast<UINT>(addressingMode);
}

inline DXGI_FORMAT GetGBufferFormat(GBufferSlot slot)
{
    switch (slot)
    {
    case GBufferSlot::ALBEDO:
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    case GBufferSlot::NORMAL:
        return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case GBufferSlot::MATERIAL_AMBIENT:
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    case GBufferSlot::MATERIAL_SPECULAR:
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    default:
        assert(false);
        return DXGI_FORMAT_UNKNOWN;
    }
}
