#include "catch_amalgamated.hpp"

#include "Hazel/Renderer/OrthographicCameraController.h"

#include <cmath>
#include <limits>

namespace Hazel
{
static void RequireProjection(const OrthographicCameraController& controller, float aspect, float zoom)
{
    const auto& projection = controller.GetCamera().GetProjectionMatrix();
    REQUIRE(controller.GetZoomLevel() == Catch::Approx(zoom));
    REQUIRE(projection[0][0] == Catch::Approx(1.0f / (aspect * zoom)));
    REQUIRE(projection[1][1] == Catch::Approx(1.0f / zoom));
    for (int column = 0; column < 4; ++column)
        for (int row = 0; row < 4; ++row)
            REQUIRE(std::isfinite(projection[column][row]));
}

TEST_CASE("Camera resize changes the aspect ratio without accumulating zoom", "[Camera]")
{
    OrthographicCameraController controller(1.0f);
    controller.SetZoomLevel(2.0f);
    WindowResizeEvent wide(1280, 720);
    WindowResizeEvent square(720, 720);

    controller.OnEvent(wide);
    RequireProjection(controller, 16.0f / 9.0f, 2.0f);
    controller.OnEvent(wide);
    RequireProjection(controller, 16.0f / 9.0f, 2.0f);
    controller.OnEvent(square);
    RequireProjection(controller, 1.0f, 2.0f);
}

TEST_CASE("Camera keeps its last valid projection when minimized", "[Camera]")
{
    OrthographicCameraController controller(16.0f / 9.0f);
    MouseScrolledEvent scroll(0.0f, 1.0f);
    controller.OnEvent(scroll);
    const auto before = controller.GetCamera().GetProjectionMatrix();

    for (auto event : {WindowResizeEvent(0, 720), WindowResizeEvent(1280, 0), WindowResizeEvent(0, 0)})
    {
        controller.OnEvent(event);
        RequireProjection(controller, 16.0f / 9.0f, 0.75f);
        REQUIRE(controller.GetCamera().GetProjectionMatrix() == before);
    }

    controller.OnEvent(scroll);
    RequireProjection(controller, 16.0f / 9.0f, 0.5f);
}

TEST_CASE("Camera ignores non-finite zoom and clamps finite zoom to the scroll minimum", "[Camera]")
{
    OrthographicCameraController controller(1.0f);
    controller.SetZoomLevel(std::numeric_limits<float>::infinity());
    controller.SetZoomLevel(std::numeric_limits<float>::quiet_NaN());
    RequireProjection(controller, 1.0f, 1.0f);

    controller.SetZoomLevel(0.0f);
    RequireProjection(controller, 1.0f, 0.25f);
    controller.SetZoomLevel(-1.0f);
    RequireProjection(controller, 1.0f, 0.25f);
}
TEST_CASE("Horizontal scrolling leaves zoom alone and vertical scrolling recovers from the minimum", "[Camera]")
{
    OrthographicCameraController controller(2.0f);
    MouseScrolledEvent horizontal(10.0f, 0.0f);
    MouseScrolledEvent in(0.0f, 100.0f);
    MouseScrolledEvent out(0.0f, -2.0f);
    controller.OnEvent(horizontal);
    REQUIRE(controller.GetZoomLevel() == 1.0f);
    controller.OnEvent(in);
    REQUIRE(controller.GetZoomLevel() == 0.25f);
    controller.OnEvent(out);
    RequireProjection(controller, 2.0f, 0.75f);
    REQUIRE_FALSE(out.IsHandled());
}
} // namespace Hazel
