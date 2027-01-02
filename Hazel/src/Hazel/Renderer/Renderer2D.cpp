#include "hzpch.h"

#include "Renderer2D.h"

#include "Hazel/Core/Core.h"
#include "RenderCommand.h"
#include "Shader.h"
#include "VertexArray.h"

#include <array>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace Hazel
{

struct Renderer2DStorage
{
    Ref<VertexArray> QuadVertexArray;
    Ref<Shader> FlatColorShader;
};

static Scope<Renderer2DStorage> s_Data;

void Renderer2D::Init()
{
    auto data = std::make_unique<Renderer2DStorage>();

    data->QuadVertexArray = VertexArray::Create();

    constexpr std::array squareVertices = {
        -0.5f, -0.5f, 0.0f, // Bottom-left
        0.5f,  -0.5f, 0.0f, // Bottom-right
        0.5f,  0.5f,  0.0f, // Top-right
        -0.5f, 0.5f,  0.0f  // Top-left
    };

    auto squareVB = VertexBuffer::Create(squareVertices);
    squareVB->SetLayout({{ShaderDataType::Float3, "a_Position"}});
    data->QuadVertexArray->AddVertexBuffer(squareVB);

    constexpr std::array<uint32_t, 6> squareIndices = {0, 1, 2, 2, 3, 0};
    auto squareIB = IndexBuffer::Create(squareIndices);
    data->QuadVertexArray->SetIndexBuffer(squareIB);

    data->FlatColorShader = Shader::Create("assets/shaders/FlatColor.glsl");

    s_Data = std::move(data);
}

void Renderer2D::Shutdown()
{
    s_Data.reset();
}

void Renderer2D::BeginScene(const OrthographicCamera& camera)
{
    HZ_CORE_ASSERT(s_Data, "Renderer2D is not initialized!");

    s_Data->FlatColorShader->Bind();
    s_Data->FlatColorShader->SetMat4("u_ViewProjection", camera.GetViewProjectionMatrix());
}

void Renderer2D::EndScene()
{
}

void Renderer2D::DrawQuad(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color)
{
    DrawQuad({position.x, position.y, 0.0f}, size, color);
}

void Renderer2D::DrawQuad(const glm::vec3& position, const glm::vec2& size, const glm::vec4& color)
{
    HZ_CORE_ASSERT(s_Data, "Renderer2D is not initialized!");

    s_Data->FlatColorShader->Bind();
    s_Data->FlatColorShader->SetFloat4("u_Color", color);

    const glm::mat4 transform =
        glm::translate(glm::mat4(1.0f), position) * glm::scale(glm::mat4(1.0f), {size.x, size.y, 1.0f});
    s_Data->FlatColorShader->SetMat4("u_Transform", transform);

    s_Data->QuadVertexArray->Bind();
    RenderCommand::DrawIndexed(s_Data->QuadVertexArray);
}

} // namespace Hazel
