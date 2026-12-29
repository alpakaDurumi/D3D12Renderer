#include "pch.h"

#include "ContentBrowser.h"

#include <d3d12.h>
#include <dxgiformat.h>

#include <imgui.h>

#include "D3DHelper.h"
#include "ImGuiDescriptorAllocator.h"
#include "ImGuiShaderResourceView.h"
#include "Path.h"
#include "Renderer.h"
#include "Utility.h"

static std::optional<AssetType> GetAssetType(const std::filesystem::path& extension)
{
    const auto lower = Utility::ToLower(extension.u8string());

    for (const char* ext : {".png", ".jpg", ".tga", ".hdr"})
        if (lower == ext)
            return AssetType::TEXTURE;

    return std::nullopt;
}

void ContentBrowser::Init(ID3D12Device* pDevice, Renderer* pRenderer, ImGuiDescriptorAllocator* pImguiDescriptorAllocator)
{
    m_pDevice = pDevice;
    m_pRenderer = pRenderer;
    m_pImguiDescriptorAllocator = pImguiDescriptorAllocator;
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

    static constexpr float thumbnailSize = 128.0f;
    const ImVec2 cellSize(thumbnailSize, thumbnailSize + ImGui::GetTextLineHeight());

    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const int columnCount = std::max(1, static_cast<int>((availWidth + spacing) / (cellSize.x + spacing)));

    int index = 0;
    for (const AssetEntry& asset : m_pCurrent->assets)
    {
        if (index % columnCount != 0) ImGui::SameLine();
        ++index;

        bool isSelected = m_selection && m_selection->id == asset.id;
        const ImVec2 cellMin = ImGui::GetCursorScreenPos();
        const ImVec2 cellMax(cellMin.x + cellSize.x, cellMin.y + cellSize.y);

        // a.png and a.jpg have the same name, so use id for the ImGui ID
        ImGui::PushID(asset.id.c_str());
        ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 1.0f));
        if (ImGui::Selectable(asset.name.c_str(), isSelected, ImGuiSelectableFlags_None, cellSize))
            m_selection = asset;
        ImGui::PopStyleVar();
        ImGui::SetItemTooltip("%s", asset.id.c_str());
        ImGui::PopID();

        auto it = m_thumbnailCache.find(asset.id);
        if (it == m_thumbnailCache.end())
        {
            Texture texture = m_pRenderer->CreateThumbnail(asset, thumbnailSize);
            ImGuiShaderResourceView srv(m_pImguiDescriptorAllocator->Allocate());
            srv.Init(m_pDevice, texture.Get(), D3DHelper::GetSrvDesc(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, 1));
            it = m_thumbnailCache.emplace(asset.id, Thumbnail{std::move(texture), std::move(srv)}).first;
        }

        const auto& thumbnail = it->second;
        if (thumbnail.texture.IsValid())
        {
            const D3D12_RESOURCE_DESC desc = thumbnail.texture.Get()->GetDesc();
            const float width = static_cast<float>(desc.Width);
            const float height = static_cast<float>(desc.Height);
            const ImVec2 imageMin(cellMin.x + (thumbnailSize - width) * 0.5f, cellMin.y + (thumbnailSize - height) * 0.5f);
            const ImVec2 imageMax(imageMin.x + width, imageMin.y + height);

            ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(thumbnail.srv.GetGpuHandle().ptr), imageMin, imageMax);
        }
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
