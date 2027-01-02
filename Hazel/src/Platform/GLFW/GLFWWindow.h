#pragma once

#include "Hazel/Renderer/GraphicsContext.h"
#include "Hazel/Core/Window.h"

#include <memory>
#include <string>

#include <GLFW/glfw3.h>

struct GLFWwindow;

namespace Hazel
{

class GLFWWindow : public Window
{
public:
    GLFWWindow(const WindowProps& props);
    ~GLFWWindow() override;

    void OnUpdate() override;

    [[nodiscard]] inline unsigned int GetWidth() const override
    {
        return m_Data.Width;
    }
    [[nodiscard]] inline unsigned int GetHeight() const override
    {
        return m_Data.Height;
    }

    // Window attributes
    inline void SetEventCallback(const EventCallbackFn& callback) override
    {
        m_Data.EventCallback = callback;
    }
    void SetVSync(bool enabled) override;
    [[nodiscard]] bool IsVSync() const override;

    [[nodiscard]] inline virtual void* GetNativeWindow() const override
    {
        return m_Window;
    }

private:
    virtual void Init(const WindowProps& props);
    virtual void Shutdown();

private:
    GLFWwindow* m_Window;
    bool m_CheckErrors = false;
    std::unique_ptr<GraphicsContext> m_Context;

    struct WindowData
    {
        std::string Title;
        unsigned int Width = 0, Height = 0;
        bool VSync = false;

        EventCallbackFn EventCallback;
    };

    WindowData m_Data;
};
} // namespace Hazel
