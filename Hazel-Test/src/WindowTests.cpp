#include "catch_amalgamated.hpp"

#include "Hazel/Core/Window.h"

#include <type_traits>

namespace Hazel
{
namespace
{
class TestWindow final : public Window
{
public:
    explicit TestWindow(int& destructions) : m_Destructions(destructions)
    {
    }

    ~TestWindow() override
    {
        ++m_Destructions;
    }

    void OnUpdate() override
    {
    }
    [[nodiscard]] unsigned int GetWidth() const override
    {
        return 0;
    }
    [[nodiscard]] unsigned int GetHeight() const override
    {
        return 0;
    }
    void SetEventCallback(const EventCallbackFn&) override
    {
    }
    void SetVSync(bool) override
    {
    }
    [[nodiscard]] bool IsVSync() const override
    {
        return false;
    }
    [[nodiscard]] void* GetNativeWindow() const override
    {
        return nullptr;
    }

private:
    int& m_Destructions;
};
} // namespace

TEST_CASE("Window ownership destroys the derived object exactly once", "[Window]")
{
    static_assert(std::has_virtual_destructor_v<Window>);
    int destructions = 0;
    {
        std::unique_ptr<Window> window = std::make_unique<TestWindow>(destructions);
        REQUIRE(destructions == 0);
    }
    REQUIRE(destructions == 1);
}
} // namespace Hazel
