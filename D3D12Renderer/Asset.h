#pragma once

#include <string>

using AssetID = std::string;

enum class AssetType
{
    TEXTURE,
    MATERIAL
};

struct AssetEntry
{
    // File path relative to the game project root.
    // TODO: Until the engine and game projects are separated, it is relative to the "assets" directory.
    AssetID id;
    AssetType type;
    std::string name;   // file stem (without path or extension)
};
