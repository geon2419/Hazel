#pragma once

#include "Hazel/Core/Pinned.h"

#include "Hazel/Core/Core.h"

#include <glm/fwd.hpp>
#include <string>
#include <unordered_map>

namespace Hazel
{

class Shader : private Pinned
{
public:
    virtual ~Shader() = default;

    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;

    // Bind the shader before setting uniforms.
    virtual void SetInt(const std::string& name, int value) = 0;
    virtual void SetFloat3(const std::string& name, const glm::vec3& value) = 0;
    virtual void SetFloat4(const std::string& name, const glm::vec4& value) = 0;
    virtual void SetMat4(const std::string& name, const glm::mat4& value) = 0;

    [[nodiscard]] virtual const std::string& GetName() const = 0;

    [[nodiscard]] static Ref<Shader> Create(const std::string& filepath);
    [[nodiscard]] static Ref<Shader> Create(const std::string& name, const std::string& vertexSource,
                                            const std::string& fragmentSource);
};

class ShaderLibrary
{
public:
    // Null shaders and duplicate names throw std::invalid_argument without changing the library.
    void Add(const Ref<Shader>& shader);
    void Add(const std::string& name, const Ref<Shader>& shader);
    Ref<Shader> Load(const std::string& filepath);
    Ref<Shader> Load(const std::string& name, const std::string& filepath);
    // Throws std::out_of_range for an unknown name.
    [[nodiscard]] Ref<Shader> Get(const std::string& name) const;

private:
    std::unordered_map<std::string, Ref<Shader>> m_Shaders;
};
} // namespace Hazel
