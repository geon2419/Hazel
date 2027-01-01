#pragma once

#include "Hazel/Core/Core.h"
#include "Hazel/Renderer/Shader.h"

#include <cstdint>
#include <string>
#include <glm/glm.hpp>

namespace Hazel
{

class OpenGLShader : public Shader
{
public:
    OpenGLShader(const std::string& filepath);
    OpenGLShader(const std::string& name, const std::string& vertexSource, const std::string& fragmentSource);
    ~OpenGLShader() override;
    OpenGLShader(const OpenGLShader&) = delete;
    OpenGLShader& operator=(const OpenGLShader&) = delete;

    virtual void Bind() const override;
    virtual void Unbind() const override;

    void SetInt(const std::string& name, int value) override;
    void SetFloat3(const std::string& name, const glm::vec3& value) override;
    void SetFloat4(const std::string& name, const glm::vec4& value) override;
    void SetMat4(const std::string& name, const glm::mat4& value) override;

    virtual const std::string& GetName() const override
    {
        return m_Name;
    }

    void UploadUniformInt(const std::string& name, int value);

    void UploadUniformFloat(const std::string& name, float value);
    void UploadUniformFloat2(const std::string& name, const glm::vec2& values);
    void UploadUniformFloat3(const std::string& name, const glm::vec3& values);
    void UploadUniformFloat4(const std::string& name, const glm::vec4& values);

    void UploadUniformMat3(const std::string& name, const glm::mat3& matrix);
    void UploadUniformMat4(const std::string& name, const glm::mat4& matrix);

private:
    void Compile(const std::string& vertexSource, const std::string& fragmentSource);

private:
    uint32_t m_RendererID = 0;
    std::string m_Name;
};
} // namespace Hazel
