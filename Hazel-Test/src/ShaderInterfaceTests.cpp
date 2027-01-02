#include "catch_amalgamated.hpp"

#include "Hazel/Renderer/Renderer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace Hazel
{
namespace
{
class RecordingShader final : public Shader
{
public:
    void Bind() const override
    {
        Calls.emplace_back("Bind");
    }
    void Unbind() const override
    {
        Calls.emplace_back("Unbind");
    }
    void SetInt(const std::string&, int) override
    {
        FAIL("Unexpected SetInt");
    }
    void SetFloat3(const std::string&, const glm::vec3&) override
    {
        FAIL("Unexpected SetFloat3");
    }
    void SetFloat4(const std::string&, const glm::vec4&) override
    {
        FAIL("Unexpected SetFloat4");
    }
    void SetMat4(const std::string& name, const glm::mat4& value) override
    {
        Calls.push_back(name);
        Matrices.push_back(value);
    }
    [[nodiscard]] const std::string& GetName() const override
    {
        static const std::string name = "RecordingShader";
        return name;
    }

    mutable std::vector<std::string> Calls;
    std::vector<glm::mat4> Matrices;
};
} // namespace

TEST_CASE("Missing shader lookups leave the name available", "[ShaderLibrary]")
{
    ShaderLibrary library;
    REQUIRE_THROWS_AS(static_cast<void>(library.Get("alias")), std::out_of_range);
    auto shader = std::make_shared<RecordingShader>();
    library.Add("alias", shader);
    REQUIRE(library.Get("alias") == shader);
}

TEST_CASE("Duplicate registrations preserve the original shader", "[ShaderLibrary]")
{
    ShaderLibrary library;
    auto original = std::make_shared<RecordingShader>();
    library.Add(original);
    REQUIRE_THROWS_AS(library.Add(std::make_shared<RecordingShader>()), std::invalid_argument);
    REQUIRE(library.Get(original->GetName()) == original);
}

TEST_CASE("Neither shader registration overload accepts null", "[ShaderLibrary]")
{
    ShaderLibrary library;
    REQUIRE_THROWS_AS(library.Add("alias", nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(library.Add(nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(static_cast<void>(library.Get("alias")), std::out_of_range);
}

TEST_CASE("Renderer binds the shader before uploading scene and object matrices", "[ShaderInterface]")
{
    OrthographicCamera camera(-3.0f, 5.0f, -2.0f, 4.0f);
    camera.SetPosition({1.0f, -2.0f, 0.0f});
    camera.SetRotation(30.0f);
    const glm::mat4 viewProjection = camera.GetViewProjectionMatrix();
    const glm::mat4 translation = glm::translate(glm::mat4(1.0f), {2.0f, 3.0f, 0.0f});
    const glm::mat4 transform = glm::scale(translation, {0.5f, 1.5f, 1.0f});

    RecordingShader shader;
    Renderer::BeginScene(camera);
    // The scene keeps the camera matrix captured at BeginScene.
    camera.SetPosition({4.0f, 1.0f, 0.0f});
    Renderer::BindSceneShader(shader, transform);
    Renderer::EndScene();

    REQUIRE(shader.Calls.size() == 3);
    REQUIRE(shader.Calls[0] == "Bind");
    REQUIRE(shader.Calls[1] == "u_ViewProjection");
    REQUIRE(shader.Calls[2] == "u_Transform");
    REQUIRE(shader.Matrices.size() == 2);
    REQUIRE(shader.Matrices[0] == viewProjection);
    REQUIRE(shader.Matrices[1] == transform);
}
TEST_CASE("Shader aliases keep the same object alive until the library is destroyed", "[ShaderLibrary]")
{
    std::weak_ptr<Shader> observer;
    {
        ShaderLibrary library;
        auto shader = std::make_shared<RecordingShader>();
        observer = shader;
        library.Add(shader);
        library.Add("alias", shader);
        shader.reset();
        REQUIRE_FALSE(observer.expired());
        REQUIRE(library.Get("alias") == library.Get("RecordingShader"));
        REQUIRE_THROWS_AS(library.Add("alias", std::make_shared<RecordingShader>()), std::invalid_argument);
        REQUIRE(library.Get("alias") == observer.lock());
    }
    REQUIRE(observer.expired());
}
} // namespace Hazel
