#pragma once

#include <filesystem>
#include <optional>
#include <vector>

#include "Asset.h"

class ContentBrowser
{
public:
    ContentBrowser(const ContentBrowser&) = delete;
    ContentBrowser& operator=(const ContentBrowser&) = delete;
    ContentBrowser(ContentBrowser&&) = delete;
    ContentBrowser& operator=(ContentBrowser&&) = delete;

    ContentBrowser() = default;
    ~ContentBrowser() = default;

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

    Directory ScanDirectory(const std::filesystem::path& path);
    // recursively build directory tree
    void BuildDirectory(Directory& directory);

    Directory m_gameRoot;
    // Directory m_engineRoot;     // TODO: separate engine core project with game project
    Directory* m_pCurrent = nullptr;

    std::optional<AssetEntry> m_selection;
};
