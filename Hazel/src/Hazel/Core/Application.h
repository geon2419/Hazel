#pragma once

#include "Hazel/Core/Pinned.h"

#include "Window.h"

#include "Hazel/Events/ApplicationEvent.h"
#include "Hazel/Events/Event.h"
#include "Hazel/Core/LayerStack.h"

#include "Hazel/Core/Timestep.h"

#include "Hazel/ImGui/ImGuiLayer.h"

#include <stdexcept>

namespace Hazel
{

class Application : private Pinned
{
public:
    explicit Application(const WindowProps& props = {});
    virtual ~Application();

    void Run(unsigned int frameLimit = 0);

    void OnEvent(Event& e);

    void PushLayer(Scope<Layer> layer);
    void PushOverlay(Scope<Layer> layer);

    [[nodiscard]] inline static Application& Get()
    {
        if (!s_Instance)
            throw std::logic_error("No active application");
        return *s_Instance;
    }
    [[nodiscard]] inline Window& GetWindow()
    {
        return *m_Window;
    }

private:
    bool OnWindowClose(WindowCloseEvent& e);
    bool OnWindowResize(WindowResizeEvent& e);

private:
    Scope<Window> m_Window;
    ImGuiLayer* m_ImGuiLayer = nullptr; // Owned by m_LayerStack.
    bool m_Running = true;
    LayerStack m_LayerStack;
    float m_LastFrameTime = 0.0f;
    bool m_Minimized = false;

private:
    static Application* s_Instance;
};

// To be defined in CLIENT
[[nodiscard]] Scope<Application> CreateApplication(const WindowProps& props);
} // namespace Hazel
