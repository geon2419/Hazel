#include "catch_amalgamated.hpp"

#include "Hazel/Core/Application.h"
#include "Hazel/Core/Input.h"
#include "Hazel/Events/ApplicationEvent.h"
#include "Platform/OpenGL/OpenGLBuffer.h"
#include "Platform/OpenGL/OpenGLRendererAPI.h"
#include "Platform/OpenGL/OpenGLShader.h"
#include "Platform/OpenGL/OpenGLTexture.h"
#include "Platform/OpenGL/OpenGLVertexArray.h"

#include <limits>
#include <stdexcept>
#include <type_traits>

namespace Hazel
{
template <typename T>
constexpr bool UniqueResource = !std::is_copy_constructible_v<T> && !std::is_copy_assignable_v<T> &&
                                !std::is_move_constructible_v<T> && !std::is_move_assignable_v<T>;

static_assert(UniqueResource<OpenGLTexture2D>);
static_assert(UniqueResource<OpenGLVertexArray>);
static_assert(UniqueResource<OpenGLVertexBuffer>);
static_assert(UniqueResource<OpenGLIndexBuffer>);
static_assert(UniqueResource<OpenGLShader>);
static_assert(UniqueResource<Application>);
static_assert(UniqueResource<Layer>);
static_assert(UniqueResource<LayerStack>);
static_assert(UniqueResource<ImGuiLayer>);
static_assert(UniqueResource<OpenGLRendererAPI>);
static_assert(!std::is_copy_assignable_v<Window>);
static_assert(!std::is_move_assignable_v<Window>);
static_assert(std::is_copy_constructible_v<BufferLayout> && std::is_move_assignable_v<BufferLayout>);
static_assert(std::is_copy_constructible_v<WindowResizeEvent> && std::is_move_assignable_v<WindowResizeEvent>);
static_assert(std::has_virtual_destructor_v<Event>);
static_assert(std::has_virtual_destructor_v<Input>);

TEST_CASE("Copied resize events keep independent dispatch state", "[ResourceSafety][Event]")
{
    const WindowResizeEvent original(1280, 720);
    auto copy = original;
    EventDispatcher dispatcher(copy);
    REQUIRE(dispatcher.Dispatch<WindowResizeEvent>([](WindowResizeEvent&) { return true; }));
    REQUIRE(copy.IsHandled());
    REQUIRE_FALSE(original.IsHandled());
    REQUIRE(copy.GetWidth() == original.GetWidth());
    REQUIRE(copy.GetHeight() == original.GetHeight());
}

TEST_CASE("Invalid texture paths fail before creating a GPU object", "[ResourceSafety]")
{
    REQUIRE_THROWS_AS(OpenGLTexture2D("assets/textures/nonexistent-hazel-test.png"), std::runtime_error);
}

TEST_CASE("Invalid viewport dimensions are rejected before calling OpenGL", "[ResourceSafety]")
{
    OpenGLRendererAPI api;
    constexpr auto tooLarge = (std::numeric_limits<uint32_t>::max)();
    REQUIRE_THROWS_AS(api.SetViewport(0, 0, tooLarge, 1), std::out_of_range);
    REQUIRE_THROWS_AS(api.SetViewport(tooLarge, 0, 1, 1), std::out_of_range);
}

TEST_CASE("Dispatch accepts handlers with exclusive ownership", "[Event]")
{
    WindowCloseEvent event;
    EventDispatcher dispatcher(event);
    const auto handler = [value = std::make_unique<bool>(true)](WindowCloseEvent&) { return *value; };
    REQUIRE(dispatcher.Dispatch<WindowCloseEvent>(handler));
    REQUIRE(event.IsHandled());
}
} // namespace Hazel
