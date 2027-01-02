#include "hzpch.h"
#include "GLFWWindow.h"

#include "Hazel/Events/ApplicationEvent.h"
#include "Hazel/Events/KeyEvent.h"
#include "Hazel/Events/MouseEvent.h"

#include "Platform/OpenGL/OpenGLContext.h"

#include <glad/gl.h>
#include <stdexcept>
#include <utility>

namespace Hazel
{

static unsigned int s_WindowCount = 0;

static void GLFWErrorCallback(int error, const char* description)
{
    HZ_CORE_ERROR("GLFW Error ({0}): {1}", error, description);
}

std::unique_ptr<Window> Window::Create(const WindowProps& props)
{
    return std::make_unique<GLFWWindow>(props);
}

GLFWWindow::GLFWWindow(const WindowProps& props) : m_Window(nullptr)
{
    try
    {
        Init(props);
    }
    catch (...)
    {
        Shutdown();
        throw;
    }
}

GLFWWindow::~GLFWWindow()
{
    Shutdown();
}

void GLFWWindow::Init(const WindowProps& props)
{
    if (!std::in_range<int>(props.Width) || !std::in_range<int>(props.Height))
        throw std::out_of_range("Window dimensions exceed GLFW limits");

    m_Data.Title = props.Title;
    m_Data.Width = props.Width;
    m_Data.Height = props.Height;

    HZ_CORE_INFO("Creating window {0} ({1}, {2})", props.Title, props.Width, props.Height);

    if (s_WindowCount == 0)
    {
        if (!glfwInit())
            throw std::runtime_error("Could not initialize GLFW");
        glfwSetErrorCallback(GLFWErrorCallback);
    }

#if defined(HZ_PLATFORM_MACOS) || defined(HZ_PLATFORM_LINUX)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif
#ifdef HZ_PLATFORM_MACOS
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    glfwWindowHint(GLFW_VISIBLE, props.Visible ? GLFW_TRUE : GLFW_FALSE);
    m_Window = glfwCreateWindow(static_cast<int>(props.Width), static_cast<int>(props.Height), m_Data.Title.c_str(),
                                nullptr, nullptr);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

    if (!m_Window)
        throw std::runtime_error("Failed to create GLFW window");
    ++s_WindowCount;

    m_Context = std::make_unique<OpenGLContext>(m_Window);
    m_Context->Init();

    glfwSetWindowUserPointer(m_Window, &m_Data);
    SetVSync(props.Visible);
    m_CheckErrors = !props.Visible;

    // NOTE: Set GLFW callbacks
    glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));

        if (width < 0 || height < 0)
            return;
        data.Width = static_cast<unsigned int>(width);
        data.Height = static_cast<unsigned int>(height);

        WindowResizeEvent event(data.Width, data.Height);
        data.EventCallback(event);
    });

    glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));
        WindowCloseEvent event;
        data.EventCallback(event);
    });

    glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int, int action, int) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));

        switch (action)
        {
        case GLFW_PRESS: {
            KeyPressedEvent event(key, 0);
            data.EventCallback(event);
            break;
        }
        case GLFW_RELEASE: {
            KeyReleasedEvent event(key);
            data.EventCallback(event);
            break;
        }
        case GLFW_REPEAT: {
            KeyPressedEvent event(key, 1);
            data.EventCallback(event);
            break;
        }
        }
    });

    glfwSetCharCallback(m_Window, [](GLFWwindow* window, unsigned int keycode) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));
        if (!std::in_range<int>(keycode))
            return;
        KeyTypedEvent event(static_cast<int>(keycode));
        data.EventCallback(event);
    });

    glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));

        switch (action)
        {
        case GLFW_PRESS: {
            MouseButtonPressedEvent event(button);
            data.EventCallback(event);
            break;
        }
        case GLFW_RELEASE: {
            MouseButtonReleasedEvent event(button);
            data.EventCallback(event);
            break;
        }
        }
    });

    glfwSetScrollCallback(m_Window, [](GLFWwindow* window, double xOffset, double yOffset) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));

        MouseScrolledEvent event(static_cast<float>(xOffset), static_cast<float>(yOffset));
        data.EventCallback(event);
    });

    glfwSetCursorPosCallback(m_Window, [](GLFWwindow* window, double xPos, double yPos) {
        WindowData& data = *static_cast<WindowData*>(glfwGetWindowUserPointer(window));

        MouseMovedEvent event(static_cast<float>(xPos), static_cast<float>(yPos));
        data.EventCallback(event);
    });
}

void GLFWWindow::Shutdown()
{
    m_Context.reset();
    if (m_Window)
    {
        glfwDestroyWindow(m_Window);
        m_Window = nullptr;
        --s_WindowCount;
    }
    if (s_WindowCount == 0)
        glfwTerminate();
}

void GLFWWindow::OnUpdate()
{
    glfwPollEvents();
    m_Context->SwapBuffers();
    if (m_CheckErrors)
    {
        if (const auto error = glGetError(); error != GL_NO_ERROR)
            throw std::runtime_error("OpenGL error: " + std::to_string(error));
        const char* message = nullptr;
        if (glfwGetError(&message) != GLFW_NO_ERROR)
            throw std::runtime_error(message ? message : "GLFW error");
    }
}

void GLFWWindow::SetVSync(bool enabled)
{
    if (enabled)
        glfwSwapInterval(1);
    else
        glfwSwapInterval(0);

    m_Data.VSync = enabled;
}

bool GLFWWindow::IsVSync() const
{
    return m_Data.VSync;
}

} // namespace Hazel
