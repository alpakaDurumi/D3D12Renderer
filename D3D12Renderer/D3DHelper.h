#pragma once

#include <filesystem>
#include <vector>

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <sal.h>

namespace DirectX
{
class ScratchImage;
}

class TransientUploadAllocator;

namespace D3DHelper
{
void ThrowIfFailed(HRESULT hr);

void GetHardwareAdapter(_In_ IDXGIFactory1* pFactory, _Outptr_result_maybenull_ IDXGIAdapter1** ppAdapter, bool requestHighPerformanceAdapter = true);

bool CheckTearingSupport();

D3D12_CPU_DESCRIPTOR_HANDLE GetCpuDescriptorHandle(const D3D12_CPU_DESCRIPTOR_HANDLE& handle, UINT offsetInDescriptors, UINT descriptorIncrementSize);
D3D12_GPU_DESCRIPTOR_HANDLE GetGpuDescriptorHandle(const D3D12_GPU_DESCRIPTOR_HANDLE& handle, UINT offsetInDescriptors, UINT descriptorIncrementSize);

void DowngradeDescriptorRanges(const D3D12_DESCRIPTOR_RANGE1* src, UINT NumDescriptorRanges, D3D12_DESCRIPTOR_RANGE* dst);
void DowngradeRootDescriptor(const D3D12_ROOT_DESCRIPTOR1* src, D3D12_ROOT_DESCRIPTOR* dst);
void DowngradeRootParameters(const D3D12_ROOT_PARAMETER1* src, UINT numParameters, D3D12_ROOT_PARAMETER* dst, std::vector<D3D12_DESCRIPTOR_RANGE>& convertedRanges);

D3D12_RESOURCE_DESC1 GetTexture2DDesc(UINT64 width, UINT height, UINT16 arraySize, UINT16 mipLevels, DXGI_FORMAT format, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE);
D3D12_RESOURCE_DESC1 GetTexture3DDesc(UINT64 width, UINT height, UINT16 arraySize, UINT16 mipLevels, DXGI_FORMAT format, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE);

D3D12_RENDER_TARGET_VIEW_DESC GetRtvDesc(DXGI_FORMAT format, UINT mipSlice, UINT planeSlice = 0);
D3D12_RENDER_TARGET_VIEW_DESC GetRtvDesc2DArray(DXGI_FORMAT format, UINT mipSlice, UINT firstArraySlice, UINT arraySize, UINT planeSlice = 0);

D3D12_SHADER_RESOURCE_VIEW_DESC GetSrvDesc(DXGI_FORMAT format, UINT mipLevels, UINT planeSlice = 0);
D3D12_SHADER_RESOURCE_VIEW_DESC GetSrvDesc2DArray(DXGI_FORMAT format, UINT mipLevels, UINT arraySize, UINT planeSlice = 0);
D3D12_SHADER_RESOURCE_VIEW_DESC GetSrvDesc3D(DXGI_FORMAT format, UINT mipLevels);
D3D12_SHADER_RESOURCE_VIEW_DESC GetSrvDescCube(DXGI_FORMAT format, UINT mipLevels);

D3D12_DEPTH_STENCIL_VIEW_DESC GetDsvDesc(DXGI_FORMAT format, D3D12_DSV_FLAGS flags = D3D12_DSV_FLAG_NONE);
D3D12_DEPTH_STENCIL_VIEW_DESC GetDsvDesc2DArray(DXGI_FORMAT format, UINT arraySlice, D3D12_DSV_FLAGS flags = D3D12_DSV_FLAG_NONE);

void UpdateSubresources(
    ID3D12Device* pDevice,
    ID3D12GraphicsCommandList* pCommandList,
    ID3D12Resource* pDest,
    ID3D12Resource* pIntermediate,
    UINT64 offsetInIntermediate,
    void* intermediateCpuPtr,
    UINT firstSubresource,
    UINT numSubresources,
    D3D12_SUBRESOURCE_DATA* pSrcData);

D3D12_BARRIER_GROUP BufferBarrierGroup(UINT32 numBarriers, D3D12_BUFFER_BARRIER* pBarriers);
D3D12_BARRIER_GROUP TextureBarrierGroup(UINT32 numBarriers, D3D12_TEXTURE_BARRIER* pBarriers);
D3D12_BARRIER_GROUP GlobalBarrierGroup(UINT32 numBarriers, D3D12_GLOBAL_BARRIER* pBarriers);

UINT8 GetFormatPlaneCount(ID3D12Device* pDevice, DXGI_FORMAT format);

UINT GetSubresourceCount(ID3D12Device* pDevice, ID3D12Resource* pResource);
UINT GetSubresourceCount(ID3D12Device* pDevice, D3D12_RESOURCE_DESC desc);
UINT GetSubresourceCount(ID3D12Device* pDevice, D3D12_RESOURCE_DESC1 desc);

UINT CalcSubresourceIndex(
    UINT mipIndex,
    UINT arrayIndex,
    UINT planeIndex,
    UINT mipLevels,
    UINT arraySize);

HRESULT LoadImageFile(const std::filesystem::path& path, DirectX::ScratchImage& image);
void UploadTexture(
    ID3D12Device* pDevice,
    ID3D12GraphicsCommandList* pCommandList,
    TransientUploadAllocator& uploadAllocator,
    ID3D12Resource* pResource,
    std::vector<D3D12_SUBRESOURCE_DATA> subresources);

// flipImage: flips the image vertically. Use it for assets whose UV origin is at the bottom-left
// (OpenGL convention), since D3D places the UV origin at the top-left
void ConvertToDDS(
    const std::filesystem::path& srcFilePath,
    const std::filesystem::path& ddsFilePath,
    bool isSRGB,
    bool useBlockCompress,
    bool flipImage);

D3D12_CLEAR_VALUE CreateClearValue(DXGI_FORMAT format, float r, float g, float b, float a);
D3D12_CLEAR_VALUE CreateClearValue(DXGI_FORMAT format, float depth, UINT8 stencil);
} // namespace D3DHelper
