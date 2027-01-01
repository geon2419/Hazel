#include "hzpch.h"
#include "Buffer.h"
#include "Hazel/Core/Core.h"

#include "Renderer.h"
#include "RendererAPI.h"

#include "Platform/OpenGL/OpenGLBuffer.h"

namespace Hazel
{
Ref<VertexBuffer> VertexBuffer::Create(std::span<const float> vertices)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11: {
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    }
    case RendererAPI::API::OpenGL: {
        return std::make_shared<OpenGLVertexBuffer>(vertices);
    }
    }

    HZ_CORE_ASSERT(false, "Unknown Renderer API!");
    return nullptr;
}

Ref<IndexBuffer> IndexBuffer::Create(std::span<const uint32_t> indices)
{
    switch (Renderer::GetAPI())
    {
    case RendererAPI::API::None:
    case RendererAPI::API::DX11: {
        HZ_CORE_ASSERT(false, "Unsupported renderer API!");
        return nullptr;
    }
    case RendererAPI::API::OpenGL: {
        return std::make_shared<OpenGLIndexBuffer>(indices);
    }
    }

    HZ_CORE_ASSERT(false, "Unknown Renderer API!");
    return nullptr;
}
} // namespace Hazel
