#pragma once

#include "OrthographicCamera.h"
#include "RendererAPI.h"
#include "Shader.h"
#include "VertexArray.h"

#include <glm/mat4x4.hpp>

namespace Hazel
{

class Renderer
{
public:
    static void Init();
    static void Shutdown();
    static void OnWindowResize(uint32_t width, uint32_t height);

    static void BeginScene(const OrthographicCamera& camera);
    static void EndScene();

    static void BindSceneShader(Shader& shader, const glm::mat4& transform);
    static void Submit(const Ref<Shader>& shader, const Ref<VertexArray>& vertexArray,
                       const glm::mat4& transform = glm::mat4(1.0f));

    [[nodiscard]] inline static RendererAPI::API GetAPI()
    {
        return RendererAPI::GetAPI();
    }

private:
    struct SceneData
    {
        glm::mat4 ViewProjectionMatrix{1.0f};
    };

    static SceneData s_SceneData;
};
} // namespace Hazel
