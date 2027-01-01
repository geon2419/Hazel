#pragma once

#include "Hazel/Core/Pinned.h"

#include <cstdint>
#include <string>

#include "Hazel/Core/Core.h"

namespace Hazel
{

class Texture : private Pinned
{
public:
    virtual ~Texture() = default;

    [[nodiscard]] virtual uint32_t GetWidth() const = 0;
    [[nodiscard]] virtual uint32_t GetHeight() const = 0;

    virtual void Bind(uint32_t slot = 0) const = 0;
};

class Texture2D : public Texture
{
public:
    [[nodiscard]] static Ref<Texture2D> Create(const std::string& path);
};

} // namespace Hazel
