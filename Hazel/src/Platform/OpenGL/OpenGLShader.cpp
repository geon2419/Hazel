#include "hzpch.h"
#include "OpenGLShader.h"

#include "Hazel/Renderer/ShaderSource.h"

#include <filesystem>
#include <stdexcept>
#include <utility>

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

namespace Hazel
{
namespace
{
struct PendingProgram
{
    GLuint Program = glCreateProgram();
    GLuint Vertex = glCreateShader(GL_VERTEX_SHADER);
    GLuint Fragment = glCreateShader(GL_FRAGMENT_SHADER);

    PendingProgram() = default;
    PendingProgram(const PendingProgram&) = delete;
    PendingProgram& operator=(const PendingProgram&) = delete;
    PendingProgram(PendingProgram&&) = delete;
    PendingProgram& operator=(PendingProgram&&) = delete;

    ~PendingProgram()
    {
        if (Program)
            glDeleteProgram(Program);
        if (Vertex)
            glDeleteShader(Vertex);
        if (Fragment)
            glDeleteShader(Fragment);
    }
};

void CheckStatus(GLuint object, GLenum status, const std::string& message)
{
    const auto getStatus = status == GL_COMPILE_STATUS ? glGetShaderiv : glGetProgramiv;
    const auto getLog = status == GL_COMPILE_STATUS ? glGetShaderInfoLog : glGetProgramInfoLog;
    GLint success = GL_FALSE;
    getStatus(object, status, &success);
    if (success == GL_TRUE)
        return;

    GLint length = 0;
    getStatus(object, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        throw std::runtime_error(message);

    std::string log(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    getLog(object, length, &written, log.data());
    if (written < 0 || written > length)
        throw std::runtime_error(message);
    log.resize(static_cast<std::size_t>(written));
    throw std::runtime_error(message + ": " + log);
}

void CompileStage(GLuint shader, const std::string& source, const std::string& name)
{
    const GLchar* code = source.c_str();
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    CheckStatus(shader, GL_COMPILE_STATUS, name + " compilation failed");
}
} // namespace

OpenGLShader::OpenGLShader(const std::string& filepath) : m_Name(std::filesystem::path(filepath).stem().string())
{
    const auto source = ShaderSource::ReadFile(filepath);
    Compile(source.Vertex, source.Fragment);
}

OpenGLShader::OpenGLShader(const std::string& name, const std::string& vertexSource, const std::string& fragmentSource)
    : m_Name(name)
{
    Compile(vertexSource, fragmentSource);
}

OpenGLShader::~OpenGLShader()
{
    if (m_RendererID)
        glDeleteProgram(m_RendererID);
}

void OpenGLShader::Compile(const std::string& vertexSource, const std::string& fragmentSource)
{
    PendingProgram pending;
    if (!pending.Program || !pending.Vertex || !pending.Fragment)
        throw std::runtime_error(m_Name + ": could not create OpenGL shader objects");

    CompileStage(pending.Vertex, vertexSource, m_Name + ": vertex shader");
    CompileStage(pending.Fragment, fragmentSource, m_Name + ": fragment shader");
    glAttachShader(pending.Program, pending.Vertex);
    glAttachShader(pending.Program, pending.Fragment);
    glLinkProgram(pending.Program);
    CheckStatus(pending.Program, GL_LINK_STATUS, m_Name + ": shader link failed");

    glDetachShader(pending.Program, pending.Vertex);
    glDetachShader(pending.Program, pending.Fragment);
    m_RendererID = std::exchange(pending.Program, 0);
}

void OpenGLShader::Bind() const
{
    glUseProgram(m_RendererID);
}

void OpenGLShader::Unbind() const
{
    glUseProgram(0);
}

void OpenGLShader::SetInt(const std::string& name, int value)
{
    UploadUniformInt(name, value);
}

void OpenGLShader::SetFloat3(const std::string& name, const glm::vec3& value)
{
    UploadUniformFloat3(name, value);
}

void OpenGLShader::SetFloat4(const std::string& name, const glm::vec4& value)
{
    UploadUniformFloat4(name, value);
}

void OpenGLShader::SetMat4(const std::string& name, const glm::mat4& value)
{
    UploadUniformMat4(name, value);
}

void OpenGLShader::UploadUniformInt(const std::string& name, int value)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniform1i(location, value);
}

void OpenGLShader::UploadUniformFloat(const std::string& name, float value)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniform1f(location, value);
}

void OpenGLShader::UploadUniformFloat2(const std::string& name, const glm::vec2& values)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniform2f(location, values.x, values.y);
}

void OpenGLShader::UploadUniformFloat3(const std::string& name, const glm::vec3& values)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniform3f(location, values.x, values.y, values.z);
}

void OpenGLShader::UploadUniformFloat4(const std::string& name, const glm::vec4& values)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniform4f(location, values.x, values.y, values.z, values.w);
}

void OpenGLShader::UploadUniformMat3(const std::string& name, const glm::mat3& matrix)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(matrix));
}

void OpenGLShader::UploadUniformMat4(const std::string& name, const glm::mat4& matrix)
{
    GLint location = glGetUniformLocation(m_RendererID, name.c_str());
    glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matrix));
}

} // namespace Hazel
