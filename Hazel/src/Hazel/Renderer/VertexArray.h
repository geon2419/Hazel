#pragma once

#include "Hazel/Core/Pinned.h"

#include "Hazel/Renderer/Buffer.h"

#include <memory>
#include <vector>

namespace Hazel
{

class VertexArray : private Pinned
{
public:
    virtual ~VertexArray() = default;

    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;

    virtual void AddVertexBuffer(const Ref<VertexBuffer>& vertexBuffer) = 0;
    virtual void SetIndexBuffer(const Ref<IndexBuffer>& indexBuffer) = 0;

    [[nodiscard]] virtual const std::vector<Ref<VertexBuffer>>& GetVertexBuffers() const = 0;
    [[nodiscard]] virtual const Ref<IndexBuffer>& GetIndexBuffer() const = 0;

    [[nodiscard]] static Ref<VertexArray> Create();
};
} // namespace Hazel
