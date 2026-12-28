#include "pch.h"

#include "Utility.h"

#include <algorithm>
#include <cctype>

namespace Utility
{
UINT CeilPowerOfTwo(UINT x)
{
    if (x <= 1)
        return 1;
    --x;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;

    return x + 1;
}

std::size_t Align(std::size_t value, std::size_t alignment)
{
    return (value + (alignment - 1)) & ~(alignment - 1);
}

std::string ToLower(std::string str)
{
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    return str;
}
} // namespace Utility
