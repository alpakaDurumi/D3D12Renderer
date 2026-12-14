#pragma once

#include <DirectXMath.h>
#include <Windows.h>

struct InstanceData
{
    DirectX::XMFLOAT4X4 world;
    DirectX::XMFLOAT4X4 inverseTranspose;
    UINT materialIndex;
};
