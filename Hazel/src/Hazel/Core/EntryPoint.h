#pragma once

#if defined(HZ_PLATFORM_WINDOWS) || defined(HZ_PLATFORM_MACOS) || defined(HZ_PLATFORM_LINUX)

#include "Hazel/Core/Application.h"

#include <exception>
#include <iostream>

int main(int, char**)
{
    try
    {
        Hazel::Log::Init();
        HZ_CORE_WARN("Initialized");
        auto app = Hazel::CreateApplication();
        app->Run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Hazel: " << error.what() << '\n';
        return 1;
    }
    catch (...)
    {
        std::cerr << "Hazel: unknown application error\n";
        return 1;
    }
    return 0;
}

#endif
