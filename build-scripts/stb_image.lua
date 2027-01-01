local stb = path.getabsolute("../Hazel/vendor/stb_image", _SCRIPT_DIR)

project "stb_image"
    language "C++"
    cppdialect "C++20"
    files { stb .. "/stb_image.h", stb .. "/stb_image.cpp" }
    defines { "_CRT_SECURE_NO_WARNINGS" }

    -- GCC 13 rejects stb_image's SSE2 shift intrinsics in unoptimized x64 builds.
    filter { "system:linux", "architecture:x86_64" }
        defines { "STBI_NO_SIMD" }
    filter {}
