#include "catch_amalgamated.hpp"

#include "Hazel/Core/LayerStack.h"

#include <list>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace Hazel
{
static_assert(!std::is_copy_constructible_v<LayerStack>);
static_assert(!std::is_copy_assignable_v<LayerStack>);

class CountingLayer : public Layer
{
public:
    static inline int DestructorCallCount = 0;
    static inline int AttachCount = 0;
    static inline int DetachCount = 0;
    static inline std::list<std::string> Events;

    explicit CountingLayer(const std::string& name, bool fail = false)
        : Layer(name), m_Fail(fail), m_DestroyEvent{"destroy " + name}
    {
    }

    void OnAttach() override
    {
        ++AttachCount;
        Events.push_back("attach " + GetName());
        if (m_Fail)
            throw std::runtime_error("Failed attachment");
    }

    void OnDetach() override
    {
        ++DetachCount;
        Events.push_back("detach " + GetName());
    }

    ~CountingLayer() override
    {
        ++DestructorCallCount;
        // Transfer the preallocated event without allocating in the destructor.
        Events.splice(Events.end(), m_DestroyEvent);
    }

    static void Reset()
    {
        AttachCount = DetachCount = DestructorCallCount = 0;
        Events.clear();
    }

private:
    bool m_Fail;
    std::list<std::string> m_DestroyEvent;
};

static std::vector<Layer*> Snapshot(const LayerStack& stack)
{
    std::vector<Layer*> result;
    for (const auto& layer : stack)
        result.push_back(layer.get());
    return result;
}

TEST_CASE("LayerStack keeps layer and overlay insertion order", "[LayerStack]")
{
    LayerStack stack;
    auto* layer1 = stack.PushLayer(std::make_unique<Layer>("Layer1"));
    auto* layer2 = stack.PushLayer(std::make_unique<Layer>("Layer2"));
    auto* overlay1 = stack.PushOverlay(std::make_unique<Layer>("Overlay1"));
    auto* overlay2 = stack.PushOverlay(std::make_unique<Layer>("Overlay2"));

    REQUIRE(Snapshot(stack) == std::vector<Layer*>{layer1, layer2, overlay1, overlay2});
}

TEST_CASE("LayerStack pop removes only the target layer or overlay", "[LayerStack]")
{
    LayerStack stack;
    auto* layer1 = stack.PushLayer(std::make_unique<Layer>("Layer1"));
    auto* layer2 = stack.PushLayer(std::make_unique<Layer>("Layer2"));
    auto* overlay1 = stack.PushOverlay(std::make_unique<Layer>("Overlay1"));
    auto* overlay2 = stack.PushOverlay(std::make_unique<Layer>("Overlay2"));

    auto removedLayer = stack.PopLayer(layer1);
    REQUIRE(removedLayer.get() == layer1);
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{layer2, overlay1, overlay2});

    auto removedOverlay = stack.PopOverlay(overlay1);
    REQUIRE(removedOverlay.get() == overlay1);
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{layer2, overlay2});
}

TEST_CASE("LayerStack pop with missing pointer leaves stack unchanged", "[LayerStack]")
{
    LayerStack stack;
    stack.PushLayer(std::make_unique<Layer>("Layer1"));
    stack.PushLayer(std::make_unique<Layer>("Layer2"));
    stack.PushOverlay(std::make_unique<Layer>("Overlay1"));

    Layer missing;
    const auto before = Snapshot(stack);
    REQUIRE_FALSE(stack.PopLayer(&missing));
    REQUIRE_FALSE(stack.PopOverlay(&missing));
    REQUIRE(Snapshot(stack) == before);
}

TEST_CASE("LayerStack handles interleaved push and pop sequence", "[LayerStack]")
{
    LayerStack stack;
    auto* l1 = stack.PushLayer(std::make_unique<Layer>("L1"));
    auto* o1 = stack.PushOverlay(std::make_unique<Layer>("O1"));
    auto* l2 = stack.PushLayer(std::make_unique<Layer>("L2"));
    auto* o2 = stack.PushOverlay(std::make_unique<Layer>("O2"));
    auto* l3 = stack.PushLayer(std::make_unique<Layer>("L3"));

    REQUIRE(Snapshot(stack) == std::vector<Layer*>{l1, l2, l3, o1, o2});
    auto layer = stack.PopLayer(l2);
    auto overlay = stack.PopOverlay(o1);
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{l1, l3, o2});
    REQUIRE_FALSE(stack.PopLayer(l2));
    REQUIRE_FALSE(stack.PopOverlay(o1));
    stack.PushLayer(std::move(layer));
    stack.PushOverlay(std::move(overlay));
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{l1, l3, l2, o2, o1});
}

TEST_CASE("LayerStack owns only entries still stored in the stack", "[LayerStack]")
{
    CountingLayer::Reset();
    Scope<Layer> removed;
    {
        LayerStack stack;
        stack.PushLayer(std::make_unique<CountingLayer>("Retained"));
        auto* layer = stack.PushLayer(std::make_unique<CountingLayer>("Removed"));
        removed = stack.PopLayer(layer);
        REQUIRE(removed.get() == layer);
        REQUIRE(CountingLayer::AttachCount == 2);
        REQUIRE(CountingLayer::DetachCount == 1);
        REQUIRE(CountingLayer::DestructorCallCount == 0);
    }

    REQUIRE(CountingLayer::DestructorCallCount == 1);
    REQUIRE(removed->GetName() == "Removed");
    removed.reset();
    REQUIRE(CountingLayer::DetachCount == 2);
    REQUIRE(CountingLayer::DestructorCallCount == 2);
}

TEST_CASE("LayerStack rejects wrong-segment pops without moving the insertion boundary", "[LayerStack]")
{
    LayerStack stack;
    auto* overlay = stack.PushOverlay(std::make_unique<Layer>("Overlay"));
    REQUIRE_FALSE(stack.PopLayer(overlay));
    auto* first = stack.PushLayer(std::make_unique<Layer>("First"));
    REQUIRE_FALSE(stack.PopOverlay(first));
    REQUIRE_FALSE(stack.PopLayer(overlay));
    auto* next = stack.PushLayer(std::make_unique<Layer>("Next"));
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{first, next, overlay});
}

TEST_CASE("LayerStack detaches each attachment once across removal and reinsertion", "[LayerStack]")
{
    CountingLayer::Reset();
    {
        LayerStack stack;
        auto* observer = stack.PushOverlay(std::make_unique<CountingLayer>("Reused"));
        auto owned = stack.PopOverlay(observer);
        REQUIRE(owned.get() == observer);
        REQUIRE_FALSE(stack.PopOverlay(observer));
        REQUIRE(CountingLayer::DetachCount == 1);
        auto* reinserted = stack.PushLayer(std::move(owned));
        REQUIRE(reinserted == observer);
        REQUIRE_FALSE(owned);
        REQUIRE(CountingLayer::AttachCount == 2);
        REQUIRE(CountingLayer::DestructorCallCount == 0);
    }
    REQUIRE(CountingLayer::DetachCount == 2);
    REQUIRE(CountingLayer::DestructorCallCount == 1);
}

TEST_CASE("LayerStack releases normal layers before overlays and ImGui last", "[LayerStack]")
{
    CountingLayer::Reset();
    {
        LayerStack stack;
        stack.PushOverlay(std::make_unique<CountingLayer>("ImGui"));
        stack.PushLayer(std::make_unique<CountingLayer>("Scene"));
        stack.PushOverlay(std::make_unique<CountingLayer>("Overlay"));
        stack.Clear();
        REQUIRE(Snapshot(stack).empty());
        stack.Clear();
    }
    const std::list<std::string> expected = {"attach ImGui",    "attach Scene",  "attach Overlay",
                                             "detach Scene",    "destroy Scene", "detach Overlay",
                                             "destroy Overlay", "detach ImGui",  "destroy ImGui"};
    REQUIRE(CountingLayer::Events == expected);
    REQUIRE(CountingLayer::DestructorCallCount == 3);
}

TEST_CASE("LayerStack rolls back failed attachments and keeps the insertion boundary", "[LayerStack]")
{
    CountingLayer::Reset();
    LayerStack stack;
    auto* overlay = stack.PushOverlay(std::make_unique<Layer>("Overlay"));
    REQUIRE_THROWS_AS(stack.PushLayer(nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(stack.PushOverlay(nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(stack.PushLayer(std::make_unique<CountingLayer>("Broken", true)), std::runtime_error);
    REQUIRE_THROWS_AS(stack.PushOverlay(std::make_unique<CountingLayer>("Broken", true)), std::runtime_error);
    REQUIRE(CountingLayer::AttachCount == 2);
    REQUIRE(CountingLayer::DetachCount == 2);
    REQUIRE(CountingLayer::DestructorCallCount == 2);
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{overlay});
    auto* next = stack.PushLayer(std::make_unique<Layer>("Next"));
    REQUIRE(Snapshot(stack) == std::vector<Layer*>{next, overlay});
}
} // namespace Hazel
