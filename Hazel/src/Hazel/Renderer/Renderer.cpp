#include "hzpch.h"

#include "RenderCommand.h"
#include "Renderer.h"
#include "Renderer2D.h"
#include "VertexArray.h"

namespace Hazel
{

Renderer::SceneData Renderer::s_SceneData;

void Renderer::Init()
{
    RenderCommand::Init();
    Renderer2D::Init();
}

void Renderer::Shutdown()
{
    Renderer2D::Shutdown();
}

void Renderer::OnWindowResize(uint32_t width, uint32_t height)
{
    RenderCommand::SetViewport(0, 0, width, height);
}

void Renderer::BeginScene(const OrthographicCamera& camera)
{
    s_SceneData.ViewProjectionMatrix = camera.GetViewProjectionMatrix();
}

void Renderer::EndScene()
{
}

void Renderer::BindSceneShader(Shader& shader, const glm::mat4& transform)
{
    shader.Bind();
    shader.SetMat4("u_ViewProjection", s_SceneData.ViewProjectionMatrix);
    shader.SetMat4("u_Transform", transform);
}

void Renderer::Submit(const Ref<Shader>& shader, const Ref<VertexArray>& vertexArray, const glm::mat4& transform)
{
    BindSceneShader(*shader, transform);
    vertexArray->Bind();
    RenderCommand::DrawIndexed(vertexArray);
}
} // namespace Hazel
