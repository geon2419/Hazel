#pragma once

#include "Hazel/Core/Pinned.h"

namespace Hazel
{
class GraphicsContext : private Pinned
{
public:
    virtual ~GraphicsContext() = default;
    virtual void Init() = 0;
    virtual void SwapBuffers() = 0;
};
} // namespace Hazel
