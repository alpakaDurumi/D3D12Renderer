#pragma once

#include <filesystem>
#include <optional>
#include <unordered_map>
#include <vector>

#include "Asset.h"
#include "ImGuiShaderResourceView.h"
#include "Texture.h"

class ID3D12Device;
class Renderer;
class ImGuiDescriptorAllocator;

class ContentBrowser
{
public:
    ContentBrowser(const ContentBrowser&) = delete;
    ContentBrowser& operator=(const ContentBrowser&) = delete;
    ContentBrowser(ContentBrowser&&) = delete;
    ContentBrowser& operator=(ContentBrowser&&) = delete;

    ContentBrowser() = default;
    ~ContentBrowser() = default;

    void Init(ID3D12Device* pDevice, Renderer* pRenderer, ImGuiDescriptorAllocator* pImguiDescriptorAllocator);
    void Refresh();
    void Build();
    const std::optional<AssetEntry>& GetSelection() const
    {
        return m_selection;
    }

private:
    struct Directory
    {
        std::string name;
        std::vector<Directory> children;
        std::vector<AssetEntry> assets;
    };

    struct Thumbnail
    {
        Texture texture;
        ImGuiShaderResourceView srv;
    };

    Directory ScanDirectory(const std::filesystem::path& path);
    // recursively build directory tree
    void BuildDirectory(Directory& directory);

    Directory m_gameRoot;
    // Directory m_engineRoot;     // TODO: separate engine core project with game project
    Directory* m_pCurrent = nullptr;

    std::optional<AssetEntry> m_selection;

    std::unordered_map<AssetID, Thumbnail> m_thumbnailCache;

    ID3D12Device* m_pDevice = nullptr;
    Renderer* m_pRenderer = nullptr;
    ImGuiDescriptorAllocator* m_pImguiDescriptorAllocator = nullptr;
};
