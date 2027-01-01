#pragma once

#if defined(HZ_PLATFORM_WINDOWS) || defined(HZ_PLATFORM_MACOS) || defined(HZ_PLATFORM_LINUX)

extern Hazel::Application* Hazel::CreateApplication();

int main(int, char**)
{
    Hazel::Log::Init();
    HZ_CORE_WARN("Initialized");

    auto app = Hazel::CreateApplication();
    app->Run();
    delete app;
}

#endif
