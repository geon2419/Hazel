#pragma once

#include <string>

namespace Hazel
{
struct ShaderSource
{
    std::string Vertex;
    std::string Fragment;

    static ShaderSource Parse(const std::string& source);
    static ShaderSource ReadFile(const std::string& filepath);
};
} // namespace Hazel
