#pragma once

#include <utility>

#include <d3d12.h>
#include <wrl/client.h>

class GpuResource
{
public:
    GpuResource() = default;

    GpuResource(const GpuResource&) = delete;
    GpuResource& operator=(const GpuResource&) = delete;
    GpuResource(GpuResource&&) = default;
    GpuResource& operator=(GpuResource&&) = default;

    explicit GpuResource(Microsoft::WRL::ComPtr<ID3D12Resource>&& existing)
        : m_resource(std::move(existing))
    {
    }

    ~GpuResource() = default;

    ID3D12Resource* Get() const
    {
        return m_resource.Get();
    }

    bool IsValid() const
    {
        return m_resource.Get() != nullptr;
    }

    void Reset()
    {
        m_resource.Reset();
    }

protected:
    Microsoft::WRL::ComPtr<ID3D12Resource> m_resource;
};
