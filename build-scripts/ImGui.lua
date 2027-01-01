local imgui = path.getabsolute("../Hazel/vendor/imgui", _SCRIPT_DIR)
local backends = imgui .. "/backends/"

project "ImGui"
    language "C++"
    cppdialect "C++17"
    defines { "GLFW_INCLUDE_NONE" }
    includedirs { imgui }
    externalincludedirs { path.getabsolute("../Hazel/vendor/GLFW/include", _SCRIPT_DIR) }
    files
    {
        imgui .. "/*.h",
        imgui .. "/imgui.cpp", imgui .. "/imgui_draw.cpp", imgui .. "/imgui_tables.cpp",
        imgui .. "/imgui_widgets.cpp", imgui .. "/imgui_demo.cpp",
        backends .. "imgui_impl_glfw.h", backends .. "imgui_impl_glfw.cpp",
        backends .. "imgui_impl_opengl3.h", backends .. "imgui_impl_opengl3.cpp",
        backends .. "imgui_impl_opengl3_loader.h"
    }

    filter "system:linux"
        -- Match GLFW.lua even when the host also has Wayland headers.
        defines { "IMGUI_IMPL_GLFW_DISABLE_WAYLAND=" }

    filter {}
