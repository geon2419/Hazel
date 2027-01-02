#include "hzpch.h"
#include "ImGuiLayer.h"

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

#include "Hazel/Core/Application.h"

#include "GLFW/glfw3.h"

#include <stdexcept>

namespace Hazel
{
ImGuiLayer::ImGuiLayer() : Layer("ImGuiLayer")
{
}

void ImGuiLayer::OnAttach()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    Application& app = Application::Get();
    GLFWwindow* window = static_cast<GLFWwindow*>(app.GetWindow().GetNativeWindow());
    if (glfwGetWindowAttrib(window, GLFW_VISIBLE) == GLFW_TRUE)
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    else
        io.IniFilename = nullptr;
    io.ConfigDpiScaleFonts = true;
    io.ConfigDpiScaleViewports = true;

    ImGui::StyleColorsDark();

    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Scale padding once. The GLFW backend handles Retina framebuffer density and per-viewport font DPI.
    const float scale = ImGui_ImplGlfw_GetContentScaleForWindow(window);
    if (scale > 0.0f)
        style.ScaleAllSizes(scale);

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
        throw std::runtime_error("Failed to initialize ImGui GLFW backend");
    if (!ImGui_ImplOpenGL3_Init("#version 410"))
        throw std::runtime_error("Failed to initialize ImGui OpenGL backend");
}

void ImGuiLayer::OnDetach()
{
    // Attachment may have failed before either backend finished initialization.
    if (!ImGui::GetCurrentContext())
        return;
    const auto& io = ImGui::GetIO();
    if (io.BackendRendererUserData)
        ImGui_ImplOpenGL3_Shutdown();
    if (io.BackendPlatformUserData)
        ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiLayer::OnImGuiRender()
{
    static bool show = true;
    ImGui::ShowDemoWindow(&show);
}

void ImGuiLayer::Begin()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::End()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        GLFWwindow* previousContext = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(previousContext);
    }
}
} // namespace Hazel
