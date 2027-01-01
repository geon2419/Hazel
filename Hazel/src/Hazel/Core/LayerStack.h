#pragma once

#include "Hazel/Core/Core.h"
#include "Hazel/Core/Layer.h"

#include <vector>

namespace Hazel
{
class LayerStack
{
public:
    LayerStack() = default;
    ~LayerStack();
    LayerStack(const LayerStack&) = delete;
    LayerStack& operator=(const LayerStack&) = delete;

    // Returned pointers are observers. Only Pop transfers ownership back to the caller.
    Layer* PushLayer(Scope<Layer> layer);
    Layer* PushOverlay(Scope<Layer> overlay);
    [[nodiscard]] Scope<Layer> PopLayer(Layer* layer);
    [[nodiscard]] Scope<Layer> PopOverlay(Layer* overlay);
    void Clear();

    auto begin() const
    {
        return m_Layers.begin();
    }
    auto end() const
    {
        return m_Layers.end();
    }

private:
    using Layers = std::vector<Scope<Layer>>;
    Layer* Push(Scope<Layer> layer, bool overlay);
    Scope<Layer> Pop(Layer* layer, Layers::iterator first, Layers::iterator last);
    Scope<Layer> Remove(Layers::iterator position);

    Layers m_Layers;
    std::size_t m_LayerInsertIndex = 0;
};
} // namespace Hazel
