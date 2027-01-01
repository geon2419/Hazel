#include "hzpch.h"
#include "Buffer.h"
#include "Hazel/Core/Core.h"

#include "Renderer.h"
#include "RendererAPI.h"

#include "Platform/OpenGL/OpenGLBuffer.h"

namespace Hazel
{
VertexBuffer* VertexBuffer::Create(float* vertices, uint32_t size)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11: {
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    }
    case RendererAPI::API::OpenGL: {
        return new OpenGLVertexBuffer(vertices, size);
    }
    }

    HZ_CORE_ASSERT(false, "Unknown Renderer API!");
    return nullptr;
}

IndexBuffer* IndexBuffer::Create(uint32_t* indices, uint32_t count)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11: {
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    }
    case RendererAPI::API::OpenGL: {
        return new OpenGLIndexBuffer(indices, count);
    }
    }

    HZ_CORE_ASSERT(false, "Unknown Renderer API!");
    return nullptr;
}
} // namespace Hazel
