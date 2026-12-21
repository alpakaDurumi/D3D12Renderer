#include "pch.h"

#include "Path.h"

namespace Path
{
static std::filesystem::path s_rootPath;

void Init(std::filesystem::path rootPath)
{
    s_rootPath = rootPath;
}

const std::filesystem::path& GetRootPath()
{
    assert(!s_rootPath.empty());
    return s_rootPath;
}
} // namespace Path
