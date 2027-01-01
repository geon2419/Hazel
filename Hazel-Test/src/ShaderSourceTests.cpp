#include "catch_amalgamated.hpp"

#include "Hazel/Renderer/ShaderSource.h"

#include <stdexcept>

namespace Hazel
{
TEST_CASE("Shader source splits vertex and fragment code at directive lines", "[ShaderSource]")
{
    const auto source = ShaderSource::Parse("// Flat color\n#type vertex\nV // #type fragment\n#type fragment\nF");
    REQUIRE(source.Vertex == "V // #type fragment\n");
    REQUIRE(source.Fragment == "F\n");
}

TEST_CASE("Shader source accepts reversed stages, CRLF and the pixel alias", "[ShaderSource]")
{
    const auto source = ShaderSource::Parse("#type pixel\r\nF\r\n\t#type\tvertex \r\nV\r\n");
    REQUIRE(source.Vertex == "V\n");
    REQUIRE(source.Fragment == "F\n");
}

TEST_CASE("Shader source requires both stages with non-empty bodies", "[ShaderSource]")
{
    REQUIRE_THROWS_AS(ShaderSource::Parse(""), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type vertex\nV"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type fragment\nF"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type vertex\n \t\n#type fragment\nF"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type vertex\nV\n#type fragment"), std::runtime_error);
}

TEST_CASE("Shader source rejects duplicate stages including aliased duplicates", "[ShaderSource]")
{
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type vertex\nV\n#type vertex\nW\n#type pixel\nF"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("#type vertex\nV\n#type fragment\nF\n#type pixel\nP"), std::runtime_error);
}

TEST_CASE("Shader source rejects unsupported or malformed directives", "[ShaderSource]")
{
    const std::string valid = "#type vertex\nV\n#type fragment\nF\n";
    REQUIRE_THROWS_AS(ShaderSource::Parse(valid + "#type geometry\nG"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse(valid + "#type"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse(valid + "#typevertex\nV"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse(valid + "#type pixel extra\nP"), std::runtime_error);
    REQUIRE_THROWS_AS(ShaderSource::Parse("code\n" + valid), std::runtime_error);
}

TEST_CASE("Shader source resolves Sandbox assets from the local build directory", "[ShaderSource][FileSystem]")
{
    const auto source = ShaderSource::ReadFile("assets/shaders/Texture.glsl");
    REQUIRE_FALSE(source.Vertex.empty());
    REQUIRE_FALSE(source.Fragment.empty());
}

TEST_CASE("Shader source reports unreadable files before compilation", "[ShaderSource]")
{
    REQUIRE_THROWS_AS(ShaderSource::ReadFile("missing-directory/nonexistent-shader.glsl"), std::runtime_error);
}
} // namespace Hazel
