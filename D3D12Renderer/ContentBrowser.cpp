#include "pch.h"

#include "ContentBrowser.h"

#include <cctype>

#include <imgui.h>

#include "Path.h"

static std::optional<AssetType> GetAssetType(const std::filesystem::path& extension)
{
    std::string lower = extension.u8string();
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    for (const char* ext : {".png", ".jpg", ".tga", ".hdr"})
        if (lower == ext)
            return AssetType::TEXTURE;

    return std::nullopt;
}

void ContentBrowser::Refresh()
{
    m_gameRoot = ScanDirectory(Path::GetRootPath());
    m_pCurrent = &m_gameRoot;
}

ContentBrowser::Directory ContentBrowser::ScanDirectory(const std::filesystem::path& path)
{
    const auto root = Path::GetRootPath();

    Directory directory = {path.filename().u8string(), {}, {}};

    std::error_code ec;
    std::filesystem::directory_iterator it(path, ec);
    const std::filesystem::directory_iterator end;

    // Use increment() instead of ++, because ++ throws exception and increment() records error_code
    for (; !ec && it != end; it.increment(ec))
    {
        std::error_code typeEc;
        if (it->is_directory(typeEc))
        {
            directory.children.push_back(ScanDirectory(it->path()));
            continue;
        }

        const std::optional<AssetType> type = GetAssetType(it->path().extension());
        if (!type.has_value()) continue;
        const auto relative = it->path().lexically_relative(root);
        directory.assets.push_back({relative.generic_u8string(), *type, relative.stem().u8string()});
    }

    auto byName = [](const auto& lhs, const auto& rhs) {
        return lhs.name < rhs.name;
    };
    std::sort(directory.children.begin(), directory.children.end(), byName);
    std::sort(directory.assets.begin(), directory.assets.end(), byName);

    return directory;
}

void ContentBrowser::Build()
{
    ImGui::Begin("Content Browser");

    const bool refresh = ImGui::Button("Refresh");
    if (refresh || !m_pCurrent) Refresh();

    const float treeWidth = ImGui::GetContentRegionAvail().x * 0.25f;
    ImGui::BeginChild("Directories", ImVec2(treeWidth, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
    BuildDirectory(m_gameRoot);
    ImGui::EndChild();

    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("Assets", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    for (const AssetEntry& asset : m_pCurrent->assets)
    {
        bool isSelected = m_selection && m_selection->id == asset.id;

        // a.png and a.jpg have the same name, so use id for the ImGui ID
        ImGui::PushID(asset.id.c_str());
        if (ImGui::Selectable(asset.name.c_str(), isSelected))
            m_selection = asset;
        ImGui::SetItemTooltip("%s", asset.id.c_str());
        ImGui::PopID();
    }
    ImGui::EndChild();

    ImGui::End();
}

void ContentBrowser::BuildDirectory(Directory& directory)
{
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (directory.children.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
    if (&directory == m_pCurrent) flags |= ImGuiTreeNodeFlags_Selected;
    if (&directory == &m_gameRoot) flags |= ImGuiTreeNodeFlags_DefaultOpen;

    const bool isOpen = ImGui::TreeNodeEx(directory.name.c_str(), flags, "%s", directory.name.c_str());

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
        m_pCurrent = &directory;

    if (isOpen)
    {
        for (Directory& child : directory.children)
            BuildDirectory(child);
        ImGui::TreePop();
    }
}
