#include "hzpch.h"
#include "Application.h"

#include "Core.h"
#include "Hazel/ImGui/ImGuiLayer.h"
#include "Hazel/Renderer/Renderer.h"

#include <GLFW/glfw3.h>

namespace Hazel
{

Application* Application::s_Instance = nullptr;

Application::Application()
{
    if (s_Instance)
        throw std::logic_error("Application already exists");
    m_Window = Window::Create();
    m_Window->SetEventCallback([this](Event& event) { OnEvent(event); });

    Renderer::Init();

    s_Instance = this; // ImGui needs the window during attachment.
    try
    {
        auto imgui = std::make_unique<ImGuiLayer>();
        auto* observer = imgui.get();
        PushOverlay(std::move(imgui));
        m_ImGuiLayer = observer;
    }
    catch (...)
    {
        Renderer::Shutdown();
        s_Instance = nullptr;
        throw;
    }
}

Application::~Application()
{
    // Layers and renderers still need Application::Get() and the window's current GL context.
    m_ImGuiLayer = nullptr;
    m_LayerStack.Clear();
    Renderer::Shutdown();
    s_Instance = nullptr;
}

void Application::PushLayer(Scope<Layer> layer)
{
    m_LayerStack.PushLayer(std::move(layer));
}

void Application::PushOverlay(Scope<Layer> layer)
{
    m_LayerStack.PushOverlay(std::move(layer));
}

void Application::OnEvent(Event& e)
{
    EventDispatcher dispatcher(e);
    dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent& event) { return OnWindowClose(event); });
    dispatcher.Dispatch<WindowResizeEvent>([this](WindowResizeEvent& event) { return OnWindowResize(event); });

    for (auto it = m_LayerStack.end(); it != m_LayerStack.begin();)
    {
        (*--it)->OnEvent(e);
        if (e.IsHandled())
            break;
    }
}

void Application::Run()
{
    while (m_Running)
    {
        float time = static_cast<float>(glfwGetTime()); // TODO: Platform::GetTime()
        Timestep timestep = time - m_LastFrameTime;
        m_LastFrameTime = time;

        if (!m_Minimized)
        {
            for (const auto& layer : m_LayerStack)
                layer->OnUpdate(timestep);
        }

        // TODO: you need to use another thread
        m_ImGuiLayer->Begin();
        for (const auto& layer : m_LayerStack)
            layer->OnImGuiRender();
        m_ImGuiLayer->End();

        m_Window->OnUpdate();
    }
}

bool Application::OnWindowClose(WindowCloseEvent&)
{
    m_Running = false;
    return true;
}

bool Application::OnWindowResize(WindowResizeEvent& e)
{
    if (e.GetWidth() == 0 || e.GetHeight() == 0)
    {
        m_Minimized = true;
        return false;
    }

    m_Minimized = false;
    Renderer::OnWindowResize(e.GetWidth(), e.GetHeight());

    return false;
}

} // namespace Hazel
