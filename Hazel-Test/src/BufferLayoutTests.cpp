#include "catch_amalgamated.hpp"

#include "hzpch.h"

#include "Hazel/Renderer/Buffer.h"
#include "Platform/OpenGL/OpenGLBuffer.h"

#include <array>
#include <type_traits>

namespace Hazel
{
static_assert(!std::is_copy_constructible_v<OpenGLVertexBuffer>);
static_assert(!std::is_copy_assignable_v<OpenGLVertexBuffer>);
static_assert(!std::is_copy_constructible_v<OpenGLIndexBuffer>);
static_assert(!std::is_copy_assignable_v<OpenGLIndexBuffer>);

TEST_CASE("Buffer factories accept const arrays and distinguish index count from bytes", "[Buffer]")
{
    constexpr std::array vertices = {0.0f, 0.5f, 1.0f};
    constexpr std::array<uint32_t, 6> indices = {0, 1, 2, 2, 3, 0};
    static_assert(std::is_same_v<decltype(VertexBuffer::Create(vertices)), Ref<VertexBuffer>>);
    static_assert(std::is_same_v<decltype(IndexBuffer::Create(indices)), Ref<IndexBuffer>>);
    const std::span<const uint32_t> indexView(indices);
    REQUIRE(indexView.size() == 6);
    REQUIRE(indexView.size_bytes() == 24);
    REQUIRE(std::span<const float>(vertices).size_bytes() == 12);
}

TEST_CASE("ShaderDataTypeSize maps each type to the expected byte size", "[Buffer]")
{
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Float) == 4);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Float2) == 8);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Float3) == 12);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Float4) == 16);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Mat3) == 36);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Mat4) == 64);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Int) == 4);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Int2) == 8);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Int3) == 12);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Int4) == 16);
    REQUIRE(ShaderDataTypeSize(ShaderDataType::Bool) == 1);
}

TEST_CASE("BufferElement returns expected component counts", "[Buffer]")
{
    REQUIRE(BufferElement(ShaderDataType::Float, "f").GetComponentCount() == 1);
    REQUIRE(BufferElement(ShaderDataType::Float2, "f2").GetComponentCount() == 2);
    REQUIRE(BufferElement(ShaderDataType::Float3, "f3").GetComponentCount() == 3);
    REQUIRE(BufferElement(ShaderDataType::Float4, "f4").GetComponentCount() == 4);
    REQUIRE(BufferElement(ShaderDataType::Mat3, "m3").GetComponentCount() == 9);
    REQUIRE(BufferElement(ShaderDataType::Mat4, "m4").GetComponentCount() == 16);
    REQUIRE(BufferElement(ShaderDataType::Int, "i").GetComponentCount() == 1);
    REQUIRE(BufferElement(ShaderDataType::Int2, "i2").GetComponentCount() == 2);
    REQUIRE(BufferElement(ShaderDataType::Int3, "i3").GetComponentCount() == 3);
    REQUIRE(BufferElement(ShaderDataType::Int4, "i4").GetComponentCount() == 4);
    REQUIRE(BufferElement(ShaderDataType::Bool, "b").GetComponentCount() == 1);
}

TEST_CASE("BufferLayout calculates element offsets and stride", "[Buffer]")
{
    BufferLayout layout = {{ShaderDataType::Float3, "a_Position"},
                           {ShaderDataType::Float2, "a_UV"},
                           {ShaderDataType::Float4, "a_Color"},
                           {ShaderDataType::Int, "a_EntityId"}};

    REQUIRE(layout.GetStride() == 40);

    const auto& elements = layout.GetElements();
    REQUIRE(elements.size() == 4);
    REQUIRE(elements[0].Name == "a_Position");
    REQUIRE(elements[0].Offset == 0);
    REQUIRE(elements[0].Size == 12);
    REQUIRE(elements[1].Name == "a_UV");
    REQUIRE(elements[1].Offset == 12);
    REQUIRE(elements[1].Size == 8);
    REQUIRE(elements[2].Name == "a_Color");
    REQUIRE(elements[2].Offset == 20);
    REQUIRE(elements[2].Size == 16);
    REQUIRE(elements[3].Name == "a_EntityId");
    REQUIRE(elements[3].Offset == 36);
    REQUIRE(elements[3].Size == 4);
}
TEST_CASE("Empty and packed layouts expose the correct byte boundaries", "[Buffer]")
{
    const BufferLayout empty;
    REQUIRE(empty.begin() == empty.end());
    REQUIRE(empty.GetStride() == 0);
    const BufferLayout layout = {{ShaderDataType::Mat3, "transform"}, {ShaderDataType::Int2, "id", true}};
    REQUIRE(layout.GetStride() == 44);
    const auto& last = layout.GetElements().back();
    REQUIRE(last.Offset == 36);
    REQUIRE(last.Normalized);
    REQUIRE(last.Offset + last.Size == layout.GetStride());
}
} // namespace Hazel
