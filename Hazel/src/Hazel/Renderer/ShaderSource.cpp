#include "hzpch.h"
#include "ShaderSource.h"

#include "Hazel/Core/FileSystem.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace Hazel
{
static ShaderSource ParseStages(std::istream& input, const std::string& name)
{
    ShaderSource stages;
    std::string* current = nullptr;
    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
#if defined(__cpp_lib_string_contains)
        if (line.contains('\0'))
#else
        if (line.find('\0') != std::string::npos)
#endif
            throw std::runtime_error(name + ": unexpected null byte");

        const auto first = line.find_first_not_of(" \t");
        if (first == std::string::npos)
            continue;

        if (line.compare(first, 5, "#type") == 0)
        {
            std::istringstream directive(line);
            std::string keyword, type, extra;
            if (!(directive >> keyword >> type) || keyword != "#type" || directive >> extra)
                throw std::runtime_error(name + ": malformed shader directive: " + line);
            if (current && current->empty())
                throw std::runtime_error(name + ": empty shader stage");

            if (type == "vertex")
                current = &stages.Vertex;
            else if (type == "fragment" || type == "pixel")
                current = &stages.Fragment;
            else
                throw std::runtime_error(name + ": unsupported shader stage: " + type);

            if (!current->empty())
                throw std::runtime_error(name + ": duplicate shader stage: " + type);
        }
        else if (current)
        {
            *current += line + '\n';
        }
        else if (line.compare(first, 2, "//") != 0)
        {
            throw std::runtime_error(name + ": expected #type before shader code");
        }
    }

    if (input.bad() || !input.eof())
        throw std::runtime_error(name + ": error reading shader source");
    if (stages.Vertex.empty() || stages.Fragment.empty())
        throw std::runtime_error(name + ": expected non-empty vertex and fragment stages");
    return stages;
}

ShaderSource ShaderSource::Parse(const std::string& source)
{
    std::istringstream input(source);
    return ParseStages(input, "Shader source");
}

ShaderSource ShaderSource::ReadFile(const std::string& filepath)
{
    const auto path = FileSystem::ResolvePath(filepath);
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Could not open shader: " + path.string());
    return ParseStages(input, path.string());
}
} // namespace Hazel
