#pragma once

#include "Hazel/Core/Pinned.h"
#include "Hazel/Core/Timestep.h"
#include "Hazel/Events/Event.h"

#include <string>

namespace Hazel
{
class Layer : private Pinned
{
public:
    Layer(const std::string& name = "Layer");
    virtual ~Layer() = default;

    // Each attachment has one matching detach, including rollback if OnAttach throws.
    virtual void OnAttach()
    {
    }
    // Release partially initialized resources here. Cleanup must not throw.
    virtual void OnDetach()
    {
    }
    virtual void OnUpdate(Timestep)
    {
    }
    virtual void OnImGuiRender()
    {
    }
    virtual void OnEvent(Event&)
    {
    }

    [[nodiscard]] inline const std::string& GetName() const
    {
        return m_DebugName;
    }

private:
    std::string m_DebugName;
};
} // namespace Hazel
