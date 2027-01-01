#pragma once

#include <filesystem>

namespace Hazel
{

class FileSystem
{
public:
    [[nodiscard]] static std::filesystem::path ResolvePath(const std::filesystem::path& path);
};

} // namespace Hazel
