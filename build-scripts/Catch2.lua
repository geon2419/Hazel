local catch = path.getabsolute("../Hazel/vendor/Catch2", _SCRIPT_DIR)

project "Catch2"
    language "C++"
    cppdialect "C++20"
    files { catch .. "/catch_amalgamated.hpp", catch .. "/catch_amalgamated.cpp" }
    filter "system:windows"
        -- MSVC selects mainCRTStartup before extracting the static library's entry point.
        defines { "DO_NOT_USE_WMAIN" }
        buildoptions { "/utf-8", "/permissive-", "/Zc:__cplusplus" }
    filter {}
