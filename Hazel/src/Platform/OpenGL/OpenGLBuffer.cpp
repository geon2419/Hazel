#include "hzpch.h"
#include "OpenGLBuffer.h"

#include <glad/glad.h>
#include <stdexcept>
#include <utility>

namespace Hazel
{
static GLsizeiptr CheckedByteSize(std::size_t bytes)
{
    if (!std::in_range<GLsizeiptr>(bytes))
        throw std::length_error("Buffer size exceeds GLsizeiptr");
    return static_cast<GLsizeiptr>(bytes);
}

static void CreateBuffer(GLuint& rendererID)
{
    if (GLAD_GL_VERSION_4_5 && glCreateBuffers)
    {
        glCreateBuffers(1, &rendererID);
        return;
    }

    glGenBuffers(1, &rendererID);
}

/* Vertex Buffer */

OpenGLVertexBuffer::OpenGLVertexBuffer(std::span<const float> vertices)
{
    const auto bytes = CheckedByteSize(vertices.size_bytes());
    CreateBuffer(m_RendererID);
    glBindBuffer(GL_ARRAY_BUFFER, m_RendererID);
    glBufferData(GL_ARRAY_BUFFER, bytes, vertices.data(), GL_STATIC_DRAW);
}

OpenGLVertexBuffer::~OpenGLVertexBuffer()
{
    glDeleteBuffers(1, &m_RendererID);
}

void OpenGLVertexBuffer::Bind() const
{
    glBindBuffer(GL_ARRAY_BUFFER, m_RendererID);
}

void OpenGLVertexBuffer::Unbind() const
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

/* Index Buffer */

OpenGLIndexBuffer::OpenGLIndexBuffer(std::span<const uint32_t> indices)
{
    // glDrawElements accepts a signed GLsizei, even though GetCount returns uint32_t.
    if (!std::in_range<GLsizei>(indices.size()) || !std::in_range<uint32_t>(indices.size()))
        throw std::length_error("Index count exceeds the draw limit");
    const auto bytes = CheckedByteSize(indices.size_bytes());
    m_Count = static_cast<uint32_t>(indices.size());
    CreateBuffer(m_RendererID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytes, indices.data(), GL_STATIC_DRAW);
}

OpenGLIndexBuffer::~OpenGLIndexBuffer()
{
    glDeleteBuffers(1, &m_RendererID);
}

void OpenGLIndexBuffer::Bind() const
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID);
}

void OpenGLIndexBuffer::Unbind() const
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
} // namespace Hazel
