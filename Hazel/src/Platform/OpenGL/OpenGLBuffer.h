#pragma once

#include "Hazel/Renderer/Buffer.h"

namespace Hazel
{

class OpenGLVertexBuffer : public VertexBuffer
{
public:
    explicit OpenGLVertexBuffer(std::span<const float> vertices);
    virtual ~OpenGLVertexBuffer() override;

    virtual void Bind() const override;
    virtual void Unbind() const override;

    [[nodiscard]] virtual const BufferLayout& GetLayout() const override
    {
        return m_Layout;
    }
    virtual void SetLayout(const BufferLayout& layout) override
    {
        m_Layout = layout;
    }

private:
    uint32_t m_RendererID = 0;
    BufferLayout m_Layout;
};

class OpenGLIndexBuffer : public IndexBuffer
{
public:
    explicit OpenGLIndexBuffer(std::span<const uint32_t> indices);
    virtual ~OpenGLIndexBuffer() override;

    virtual void Bind() const override;
    virtual void Unbind() const override;

    [[nodiscard]] virtual uint32_t GetCount() const override
    {
        return m_Count;
    }

private:
    uint32_t m_RendererID = 0;
    uint32_t m_Count = 0;
};
} // namespace Hazel
