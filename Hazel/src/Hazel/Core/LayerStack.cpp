#include "hzpch.h"
#include "Hazel/Core/LayerStack.h"

#include <stdexcept>

namespace Hazel
{
LayerStack::~LayerStack()
{
    Clear();
}

Layer* LayerStack::PushLayer(Scope<Layer> layer)
{
    return Push(std::move(layer), false);
}

Layer* LayerStack::PushOverlay(Scope<Layer> overlay)
{
    return Push(std::move(overlay), true);
}

Layer* LayerStack::Push(Scope<Layer> layer, bool overlay)
{
    if (!layer)
        throw std::invalid_argument("Cannot attach a null layer");

    Layer* observer = layer.get();
    auto position = overlay ? m_Layers.end() : m_Layers.begin() + m_LayerInsertIndex;
    m_Layers.insert(position, std::move(layer));
    if (!overlay)
        ++m_LayerInsertIndex;

    try
    {
        observer->OnAttach();
    }
    catch (...)
    {
        // OnAttach may have caused the vector to reallocate. Find the original object again.
        Pop(observer, m_Layers.begin(), m_Layers.end());
        throw;
    }
    return observer;
}

Scope<Layer> LayerStack::PopLayer(Layer* layer)
{
    return Pop(layer, m_Layers.begin(), m_Layers.begin() + m_LayerInsertIndex);
}

Scope<Layer> LayerStack::PopOverlay(Layer* overlay)
{
    return Pop(overlay, m_Layers.begin() + m_LayerInsertIndex, m_Layers.end());
}

Scope<Layer> LayerStack::Pop(Layer* layer, Layers::iterator first, Layers::iterator last)
{
    auto it = std::find_if(first, last, [layer](const auto& item) { return item.get() == layer; });
    if (it == last)
        return {};
    return Remove(it);
}

Scope<Layer> LayerStack::Remove(Layers::iterator position)
{
    if (position < m_Layers.begin() + m_LayerInsertIndex)
        --m_LayerInsertIndex;
    auto layer = std::move(*position);
    m_Layers.erase(position);
    layer->OnDetach();
    return layer;
}

void LayerStack::Clear()
{
    // Release normal layers first, then overlays in reverse order (ImGui was pushed first).
    while (m_LayerInsertIndex > 0)
        Remove(m_Layers.begin() + (m_LayerInsertIndex - 1));
    while (!m_Layers.empty())
        Remove(m_Layers.end() - 1);
}
} // namespace Hazel
