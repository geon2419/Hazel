#include "hzpch.h"
#include "OrthographicCameraController.h"

#include "Hazel/Core/Input.h"
#include "Hazel/Core/KeyCodes.h"

#include <cmath>

namespace Hazel
{

OrthographicCameraController::OrthographicCameraController(float aspectRatio, bool rotation)
    : m_AspectRatio(aspectRatio),
      m_Camera(-m_AspectRatio * m_ZoomLevel, m_AspectRatio * m_ZoomLevel, -m_ZoomLevel, m_ZoomLevel),
      m_Rotation(rotation)
{
}

void OrthographicCameraController::OnUpdate(Timestep ts)
{
    if (Input::IsKeyPressed(HZ_KEY_A))
    {
        m_CameraPosition.x -= m_CameraTranslationSpeed * ts;
    }
    else if (Input::IsKeyPressed(HZ_KEY_D))
    {
        m_CameraPosition.x += m_CameraTranslationSpeed * ts;
    }

    if (Input::IsKeyPressed(HZ_KEY_W))
    {
        m_CameraPosition.y += m_CameraTranslationSpeed * ts;
    }
    else if (Input::IsKeyPressed(HZ_KEY_S))
    {
        m_CameraPosition.y -= m_CameraTranslationSpeed * ts;
    }

    if (m_Rotation)
    {
        if (Input::IsKeyPressed(HZ_KEY_Q))
        {
            m_CameraRotation += m_CameraRotationSpeed * ts;
        }
        else if (Input::IsKeyPressed(HZ_KEY_E))
        {
            m_CameraRotation -= m_CameraRotationSpeed * ts;
        }

        m_Camera.SetRotation(m_CameraRotation);
    }

    m_Camera.SetPosition(m_CameraPosition);

    m_CameraTranslationSpeed = m_ZoomLevel;
}

void OrthographicCameraController::OnEvent(Event& e)
{
    EventDispatcher dispatcher(e);
    dispatcher.Dispatch<MouseScrolledEvent>(HZ_BIND_EVENT_FN(OrthographicCameraController::OnMouseScrolled));
    dispatcher.Dispatch<WindowResizeEvent>(HZ_BIND_EVENT_FN(OrthographicCameraController::OnWindowResized));
}

void OrthographicCameraController::SetZoomLevel(float level)
{
    if (!std::isfinite(level))
        return;

    m_ZoomLevel = std::max(level, 0.25f);
    UpdateProjection();
}

void OrthographicCameraController::UpdateProjection()
{
    m_Camera.SetProjection(-m_AspectRatio * m_ZoomLevel, m_AspectRatio * m_ZoomLevel, -m_ZoomLevel, m_ZoomLevel);
}

bool OrthographicCameraController::OnMouseScrolled(MouseScrolledEvent& e)
{
    SetZoomLevel(m_ZoomLevel - e.GetYOffset() * 0.25f);
    return false;
}

bool OrthographicCameraController::OnWindowResized(WindowResizeEvent& e)
{
    if (e.GetWidth() == 0 || e.GetHeight() == 0)
        return false;

    m_AspectRatio = static_cast<float>(e.GetWidth()) / static_cast<float>(e.GetHeight());
    UpdateProjection();
    return false;
}

} // namespace Hazel
