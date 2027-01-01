#include "hzpch.h"
#include "Shader.h"

#include "Platform/OpenGL/OpenGLShader.h"
#include "Renderer.h"

#include <stdexcept>

namespace Hazel
{
Ref<Shader> Shader::Create(const std::string& filepath)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11:
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    case RendererAPI::API::OpenGL:
        return std::make_shared<OpenGLShader>(filepath);
    }

    HZ_CORE_ASSERT(false, "Unknown RendererAPI!");
    return nullptr;
}

Ref<Shader> Shader::Create(const std::string& name, const std::string& vertexSource, const std::string& fragmentSource)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11:
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    case RendererAPI::API::OpenGL:
        return std::make_shared<OpenGLShader>(name, vertexSource, fragmentSource);
    }

    HZ_CORE_ASSERT(false, "Unknown RendererAPI!");
    return nullptr;
}

void ShaderLibrary::Add(const Ref<Shader>& shader)
{
    if (!shader)
        throw std::invalid_argument("Cannot register a null shader");
    Add(shader->GetName(), shader);
}

void ShaderLibrary::Add(const std::string& name, const Ref<Shader>& shader)
{
    if (!shader)
        throw std::invalid_argument("Cannot register a null shader: " + name);
    if (!m_Shaders.try_emplace(name, shader).second)
        throw std::invalid_argument("Shader already exists: " + name);
}

Ref<Shader> ShaderLibrary::Load(const std::string& filepath)
{
    auto shader = Shader::Create(filepath);
    Add(shader);
    return shader;
}

Ref<Shader> ShaderLibrary::Load(const std::string& name, const std::string& filepath)
{
    auto shader = Shader::Create(filepath);
    Add(name, shader);
    return shader;
}

Ref<Shader> ShaderLibrary::Get(const std::string& name) const
{
    const auto it = m_Shaders.find(name);
    if (it == m_Shaders.end())
        throw std::out_of_range("Shader not found: " + name);
    return it->second;
}

} // namespace Hazel
