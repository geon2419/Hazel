#pragma once

namespace Hazel
{
// Objects with a stable identity are owned through handles, never copied or relocated.
class Pinned
{
protected:
    Pinned() = default;
    ~Pinned() = default;
    Pinned(const Pinned&) = delete;
    Pinned& operator=(const Pinned&) = delete;
    Pinned(Pinned&&) = delete;
    Pinned& operator=(Pinned&&) = delete;
};
} // namespace Hazel
