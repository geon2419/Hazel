#include "hzpch.h"
#include "OpenGLRendererAPI.h"

#include <glad/gl.h>
#include <glm/vec4.hpp>
#include <stdexcept>
#include <utility>

namespace Hazel
{
void OpenGLRendererAPI::Init()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void OpenGLRendererAPI::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    if (!std::in_range<GLint>(x) || !std::in_range<GLint>(y) || !std::in_range<GLsizei>(width) ||
        !std::in_range<GLsizei>(height))
        throw std::out_of_range("Viewport exceeds OpenGL limits");
    glViewport(static_cast<GLint>(x), static_cast<GLint>(y), static_cast<GLsizei>(width), static_cast<GLsizei>(height));
}

void OpenGLRendererAPI::SetClearColor(const glm::vec4& color)
{
    glClearColor(color.r, color.g, color.b, color.a);
}

void OpenGLRendererAPI::Clear()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGLRendererAPI::DrawIndexed(const Ref<VertexArray>& vertexArray)
{
    vertexArray->Bind();
    // OpenGLIndexBuffer validates the count against GLsizei at construction.
    const auto count = static_cast<GLsizei>(vertexArray->GetIndexBuffer()->GetCount());
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr);
}
} // namespace Hazel
