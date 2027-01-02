#pragma once

#if defined(HZ_PLATFORM_WINDOWS) || defined(HZ_PLATFORM_MACOS) || defined(HZ_PLATFORM_LINUX)

#include "Hazel/Core/Application.h"

#include <charconv>
#include <exception>
#include <iostream>
#include <string_view>

namespace Hazel
{
int RunClient(int argc, char** argv)
{
    unsigned int frames = 0;
    if (argc == 2 && std::string_view(argv[1]) == "--smoke-test")
        frames = 10;
    else if (argc == 4 && std::string_view(argv[1]) == "--smoke-test" && std::string_view(argv[2]) == "--frames")
    {
        const std::string_view count(argv[3]);
        const auto [end, error] = std::from_chars(count.data(), count.data() + count.size(), frames);
        if (error != std::errc{} || end != count.data() + count.size() || frames == 0)
        {
            std::cerr << "Hazel: expected a positive frame count\n";
            return 2;
        }
    }
    else if (argc != 1)
    {
        std::cerr << "Usage: Sandbox [--smoke-test [--frames N]]\n";
        return 2;
    }
    try
    {
        Hazel::Log::Init();
        HZ_CORE_WARN("Initialized");
        Hazel::WindowProps props;
        props.Visible = frames == 0;
        auto app = Hazel::CreateApplication(props);
        app->Run(frames);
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
    if (frames != 0)
        std::cout << "Hazel: smoke test passed (" << frames << " frames)\n";
    return 0;
}
} // namespace Hazel

// The coverage target maps RunClient but keeps Catch2 as its only entry point.
#ifndef HZ_COVERAGE_CLIENT_MAP
int main(int argc, char** argv)
{
    return Hazel::RunClient(argc, argv);
}
#endif

#endif
