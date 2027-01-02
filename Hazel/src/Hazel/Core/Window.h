#pragma once

#include "Hazel/Core/Pinned.h"

#include "hzpch.h"

#include "Hazel/Core/Core.h"
#include "Hazel/Events/Event.h"

namespace Hazel
{

struct WindowProps
{
    std::string Title;
    unsigned int Width;
    unsigned int Height;
    bool Visible = true;

    WindowProps(const std::string& title = "Hazel Engine", unsigned int width = 1600, unsigned int height = 900)
        : Title(title), Width(width), Height(height)
    {
    }
};

class Window : private Pinned
{
public:
    using EventCallbackFn = std::function<void(Event&)>;

    virtual ~Window() = default;

    virtual void OnUpdate() = 0;

    [[nodiscard]] virtual unsigned int GetWidth() const = 0;
    [[nodiscard]] virtual unsigned int GetHeight() const = 0;

    // NOTE: Window attributes
    virtual void SetEventCallback(const EventCallbackFn& callback) = 0;
    virtual void SetVSync(bool enabled) = 0;
    [[nodiscard]] virtual bool IsVSync() const = 0;

    [[nodiscard]] virtual void* GetNativeWindow() const = 0;

    [[nodiscard]] static std::unique_ptr<Window> Create(const WindowProps& props = WindowProps());
};
} // namespace Hazel
