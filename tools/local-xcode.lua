-- Loaded as build/local-macos/premake5.lua by GenerateProjects.sh.
-- Keep generated projects away from the tracked ImGui.xcodeproj.
local out = _WORKING_DIR
local root = path.getabsolute("../..", out)
include(root)

workspace "Hazel"
    location(out)

for _, name in ipairs({ "GLFW", "Glad", "ImGui", "Hazel-Config", "Hazel", "Hazel-Test", "Sandbox" }) do
    project(name)
        location(out)
        targetdir(path.join(out, "bin", outputdir, "%{prj.name}"))
        objdir(path.join(out, "bin-int", outputdir, "%{prj.name}"))
end

-- Xcode resolves the prefix header relative to the relocated project.
project "Hazel"
    filter "system:macosx"
        pchheader(path.join(root, "Hazel/src/hzpch.h"))
    filter {}
