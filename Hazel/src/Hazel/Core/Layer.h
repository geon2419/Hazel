#pragma once

#include "Hazel/Core/Timestep.h"
#include "Hazel/Events/Event.h"

#include <string>

namespace Hazel
{
class Layer
{
public:
    Layer(const std::string& name = "Layer");
    virtual ~Layer();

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

    inline const std::string& GetName() const
    {
        return m_DebugName;
    }

private:
    std::string m_DebugName;
};
} // namespace Hazel
