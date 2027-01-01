#include "hzpch.h"

#include "OpenGLVertexArray.h"

#include <glad/gl.h>
#include <stdexcept>
#include <utility>

namespace Hazel
{
static void CreateVertexArray(GLuint& rendererID)
{
    if (GLAD_GL_VERSION_4_5 && glCreateVertexArrays)
    {
        glCreateVertexArrays(1, &rendererID);
        return;
    }

    glGenVertexArrays(1, &rendererID);
}

static GLenum ShaderDataTypeToOpenGLBaseType(ShaderDataType type)
{
    switch (type)
    {
    case Hazel::ShaderDataType::None:
        HZ_CORE_ASSERT(false, "ShaderDataType::None has no OpenGL base type!");
        return 0;
    case Hazel::ShaderDataType::Float:
    case Hazel::ShaderDataType::Float2:
    case Hazel::ShaderDataType::Float3:
    case Hazel::ShaderDataType::Float4:
    case Hazel::ShaderDataType::Mat3:
    case Hazel::ShaderDataType::Mat4:
        return GL_FLOAT;
    case Hazel::ShaderDataType::Int:
    case Hazel::ShaderDataType::Int2:
    case Hazel::ShaderDataType::Int3:
    case Hazel::ShaderDataType::Int4:
        return GL_INT;
    case Hazel::ShaderDataType::Bool:
        return GL_BOOL;
    }
    HZ_CORE_ASSERT(false, "Unknown ShaderDataType!");
    return 0;
}

OpenGLVertexArray::OpenGLVertexArray()
{
    CreateVertexArray(m_RendererID);
}

OpenGLVertexArray::~OpenGLVertexArray()
{
    glDeleteVertexArrays(1, &m_RendererID);
}

void OpenGLVertexArray::Bind() const
{
    glBindVertexArray(m_RendererID);
}

void OpenGLVertexArray::Unbind() const
{
    glBindVertexArray(0);
}

void OpenGLVertexArray::AddVertexBuffer(const Ref<VertexBuffer>& vertexBuffer)
{
    HZ_CORE_ASSERT(vertexBuffer->GetLayout().GetElements().size(), "Vertex Buffer has no layout!");

    glBindVertexArray(m_RendererID);
    vertexBuffer->Bind();

    uint32_t index = 0;
    const auto& layout = vertexBuffer->GetLayout();
    if (!std::in_range<GLsizei>(layout.GetStride()))
        throw std::length_error("Vertex stride exceeds GLsizei");
    const auto stride = static_cast<GLsizei>(layout.GetStride());
    for (const auto& element : layout)
    {
        glEnableVertexAttribArray(index);
        glVertexAttribPointer(index, static_cast<GLint>(element.GetComponentCount()),
                              ShaderDataTypeToOpenGLBaseType(element.Type), element.Normalized ? GL_TRUE : GL_FALSE,
                              stride, reinterpret_cast<const void*>(static_cast<uintptr_t>(element.Offset)));
        index++;
    }

    m_VertexBuffers.push_back(vertexBuffer);
}

void OpenGLVertexArray::SetIndexBuffer(const Ref<IndexBuffer>& indexBuffer)
{
    glBindVertexArray(m_RendererID);
    indexBuffer->Bind();

    m_IndexBuffer = indexBuffer;
}
} // namespace Hazel
