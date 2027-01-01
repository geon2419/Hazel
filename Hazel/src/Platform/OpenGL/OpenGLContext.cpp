#include "hzpch.h"
#include "OpenGLContext.h"

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <stdexcept>

namespace Hazel
{
OpenGLContext::OpenGLContext(GLFWwindow* windowHandle) : m_WindowHandle(windowHandle)
{
    if (!windowHandle)
        throw std::invalid_argument("OpenGL requires a valid GLFW window");
}

void OpenGLContext::Init()
{
    glfwMakeContextCurrent(m_WindowHandle);
    if (glfwGetCurrentContext() != m_WindowHandle)
        throw std::runtime_error("Could not make the OpenGL context current");
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        throw std::runtime_error("Failed to initialize GLAD");

    HZ_CORE_INFO("OpenGL Info:");
    HZ_CORE_INFO("- Vendor: {0}", reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
    HZ_CORE_INFO("- Renderer: {0}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    HZ_CORE_INFO("- Version: {0}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
}

void OpenGLContext::SwapBuffers()
{
    glfwSwapBuffers(m_WindowHandle);
}
} // namespace Hazel
