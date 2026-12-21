#pragma once

#include <filesystem>

namespace Path
{
void Init(std::filesystem::path rootPath);
const std::filesystem::path& GetRootPath();
} // namespace Path
