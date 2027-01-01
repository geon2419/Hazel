#pragma once

#include "Hazel/Core/Core.h"
#include "hzpch.h"

namespace Hazel
{
enum class EventType
{
    None = 0,
    WindowClose,
    WindowResize,
    WindowFocus,
    WindowLostFocus,
    WindowMoved,
    AppTick,
    AppUpdate,
    AppRender,
    KeyPressed,
    KeyReleased,
    KeyTyped,
    MouseButtonPressed,
    MouseButtonReleased,
    MouseMoved,
    MouseScrolled
};

enum EventCategory
{
    None = 0,
    EventCategoryApplication = BIT(0),
    EventCategoryInput = BIT(1),
    EventCategoryKeyboard = BIT(2),
    EventCategoryMouse = BIT(3),
    EventCategoryMouseButton = BIT(4)
};

#define EVENT_CLASS_TYPE(type)                                                                                         \
    [[nodiscard]] static EventType GetStaticType()                                                                     \
    {                                                                                                                  \
        return EventType::type;                                                                                        \
    }                                                                                                                  \
    [[nodiscard]] virtual EventType GetEventType() const override                                                      \
    {                                                                                                                  \
        return GetStaticType();                                                                                        \
    }                                                                                                                  \
    [[nodiscard]] virtual const char* GetName() const override                                                         \
    {                                                                                                                  \
        return #type;                                                                                                  \
    }

#define EVENT_CLASS_CATEGORY(category)                                                                                 \
    [[nodiscard]] virtual int GetCategoryFlags() const override                                                        \
    {                                                                                                                  \
        return category;                                                                                               \
    }

class Event
{
    friend class EventDispatcher;

public:
    virtual ~Event() = default;
    [[nodiscard]] virtual EventType GetEventType() const = 0;
    [[nodiscard]] virtual const char* GetName() const = 0;
    [[nodiscard]] virtual int GetCategoryFlags() const = 0;
    [[nodiscard]] virtual std::string ToString() const
    {
        return GetName();
    }

    [[nodiscard]] inline bool IsInCategory(EventCategory category) const
    {
        return GetCategoryFlags() & category;
    }

    [[nodiscard]] inline bool IsHandled() const
    {
        return m_Handled;
    }

protected:
    // Concrete events carry values. Do not allow assignment through an Event reference.
    Event() = default;
    Event(const Event&) = default;
    Event& operator=(const Event&) = default;
    Event(Event&&) = default;
    Event& operator=(Event&&) = default;

    bool m_Handled = false;
};

class EventDispatcher
{
public:
    EventDispatcher(Event& event) : m_Event(event)
    {
    }

    template <typename T, typename F> bool Dispatch(F&& func)
    {
        if (m_Event.GetEventType() == T::GetStaticType())
        {
            m_Event.m_Handled = std::invoke(std::forward<F>(func), static_cast<T&>(m_Event));
            return true;
        }
        return false;
    }

private:
    Event& m_Event;
};

inline std::ostream& operator<<(std::ostream& os, const Event& e)
{
    return os << e.ToString();
}
} // namespace Hazel
