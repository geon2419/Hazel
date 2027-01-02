#include "catch_amalgamated.hpp"

#include "Hazel/Events/ApplicationEvent.h"
#include "Hazel/Events/KeyEvent.h"
#include "Hazel/Events/MouseEvent.h"

#include <sstream>

namespace Hazel
{

TEST_CASE("EventDispatcher dispatches matching event type", "[Event]")
{
    WindowResizeEvent event(1280, 720);
    Event& baseEvent = event;
    EventDispatcher dispatcher(baseEvent);

    const bool dispatched = dispatcher.Dispatch<WindowResizeEvent>(
        [](WindowResizeEvent& e) { return e.GetWidth() == 1280 && e.GetHeight() == 720; });

    REQUIRE(dispatched);
    REQUIRE(event.IsHandled());
}

TEST_CASE("EventDispatcher keeps handled false when callback returns false", "[Event]")
{
    WindowResizeEvent event(1920, 1080);
    Event& baseEvent = event;
    EventDispatcher dispatcher(baseEvent);

    const bool dispatched = dispatcher.Dispatch<WindowResizeEvent>([](WindowResizeEvent&) { return false; });

    REQUIRE(dispatched);
    REQUIRE_FALSE(event.IsHandled());
}

TEST_CASE("EventDispatcher ignores non-matching event type", "[Event]")
{
    WindowResizeEvent event(800, 600);
    Event& baseEvent = event;
    EventDispatcher dispatcher(baseEvent);
    bool callbackCalled = false;

    const bool dispatched = dispatcher.Dispatch<KeyPressedEvent>([&callbackCalled](KeyPressedEvent&) {
        callbackCalled = true;
        return true;
    });

    REQUIRE_FALSE(dispatched);
    REQUIRE_FALSE(callbackCalled);
    REQUIRE_FALSE(event.IsHandled());
}

TEST_CASE("Event category flags and type metadata are consistent", "[Event]")
{
    KeyPressedEvent keyEvent(65, 2);
    MouseMovedEvent mouseEvent(20.0f, 10.0f);
    WindowCloseEvent closeEvent;

    REQUIRE(keyEvent.GetEventType() == EventType::KeyPressed);
    REQUIRE(std::string(keyEvent.GetName()) == "KeyPressed");
    REQUIRE(keyEvent.IsInCategory(EventCategoryKeyboard));
    REQUIRE(keyEvent.IsInCategory(EventCategoryInput));
    REQUIRE_FALSE(keyEvent.IsInCategory(EventCategoryMouse));

    REQUIRE(mouseEvent.GetEventType() == EventType::MouseMoved);
    REQUIRE(mouseEvent.IsInCategory(EventCategoryMouse));
    REQUIRE(mouseEvent.IsInCategory(EventCategoryInput));
    REQUIRE_FALSE(mouseEvent.IsInCategory(EventCategoryApplication));

    REQUIRE(closeEvent.GetEventType() == EventType::WindowClose);
    REQUIRE(closeEvent.IsInCategory(EventCategoryApplication));
    REQUIRE_FALSE(closeEvent.IsInCategory(EventCategoryInput));
}

TEST_CASE("Event ToString and stream output include payload", "[Event]")
{
    KeyPressedEvent keyEvent(70, 3);
    WindowResizeEvent resizeEvent(1024, 768);
    MouseScrolledEvent scrollEvent(1.5f, -2.0f);

    REQUIRE(keyEvent.ToString() == "KeyPressedEvent: 70 (3 repeats)");
    REQUIRE(resizeEvent.ToString() == "WindowResizeEvent: 1024, 768");
    REQUIRE(scrollEvent.ToString() == "MouseScrolledEvent: 1.5, -2");

    std::stringstream stream;
    stream << resizeEvent;
    REQUIRE(stream.str() == "WindowResizeEvent: 1024, 768");
}
TEST_CASE("Key events distinguish repeats, release and typed code points", "[Event]")
{
    KeyPressedEvent press(65, 2);
    KeyReleasedEvent release(65);
    KeyTypedEvent typed(0xAC00);
    REQUIRE(press.GetRepeatCount() == 2);
    REQUIRE(release.GetKeyCode() == press.GetKeyCode());
    REQUIRE(release.GetEventType() == EventType::KeyReleased);
    REQUIRE(release.ToString() == "KeyReleasedEvent: 65");
    REQUIRE(typed.GetKeyCode() == 0xAC00);
    REQUIRE(typed.GetEventType() == EventType::KeyTyped);
    REQUIRE(typed.ToString() == "KeyTypedEvent: 44032");
}

TEST_CASE("Mouse button release cannot trigger a press handler", "[Event]")
{
    MouseButtonPressedEvent press(2);
    MouseButtonReleasedEvent release(2);
    REQUIRE(press.GetMouseButton() == release.GetMouseButton());
    REQUIRE(press.IsInCategory(EventCategoryMouse));
    REQUIRE(release.IsInCategory(EventCategoryInput));
    REQUIRE(press.ToString() == "MouseButtonPressedEvent: 2");
    REQUIRE(release.ToString() == "MouseButtonReleasedEvent: 2");
    EventDispatcher dispatcher(release);
    REQUIRE_FALSE(dispatcher.Dispatch<MouseButtonPressedEvent>([](const auto&) { return true; }));
    REQUIRE(dispatcher.Dispatch<MouseButtonReleasedEvent>([](const auto& e) { return e.GetMouseButton() == 2; }));
    REQUIRE(release.IsHandled());
}

TEST_CASE("Mouse movement and scrolling preserve signed fractional coordinates", "[Event]")
{
    MouseMovedEvent move(-2.5f, 0.25f);
    MouseScrolledEvent scroll(1.5f, -0.5f);
    REQUIRE(move.GetX() == -2.5f);
    REQUIRE(move.GetY() == 0.25f);
    REQUIRE(move.ToString() == "MouseMovedEvent: -2.5, 0.25");
    REQUIRE(scroll.GetXOffset() == 1.5f);
    REQUIRE(scroll.GetYOffset() == -0.5f);
}
} // namespace Hazel
