#pragma once

#include "Hazel/Core/Pinned.h"

#include "Hazel/Core/Core.h"

#include <utility>

namespace Hazel
{

class Input : private Pinned
{
public:
    virtual ~Input() = default;

    [[nodiscard]] inline static bool IsKeyPressed(int keycode)
    {
        return Instance().IsKeyPressedImpl(keycode);
    }
    [[nodiscard]] inline static bool IsMouseButtonPressed(int button)
    {
        return Instance().IsMouseButtonPressedImpl(button);
    }
    [[nodiscard]] inline static float GetMouseX()
    {
        return Instance().GetMouseXImpl();
    }
    [[nodiscard]] inline static float GetMouseY()
    {
        return Instance().GetMouseYImpl();
    }
    [[nodiscard]] inline static std::pair<float, float> GetMousePosition()
    {
        return Instance().GetMousePositionImpl();
    }

protected:
    virtual bool IsKeyPressedImpl(int keycode) = 0;
    virtual bool IsMouseButtonPressedImpl(int button) = 0;
    virtual float GetMouseXImpl() = 0;
    virtual float GetMouseYImpl() = 0;
    virtual std::pair<float, float> GetMousePositionImpl() = 0;

private:
    static Input& Instance();
};
} // namespace Hazel
