-- Shared local entry for Xcode, GNU Make and compilecommands.
-- Keep this filename for existing build/local-macos/premake5.lua symlinks.
-- Keep generated projects and binaries together, outside the submodules.
local out = _WORKING_DIR
local root = path.getabsolute("../..", out)
include(root)

workspace "Hazel"
    location(out)

if _ACTION ~= "compilecommands" then
    project "Hazel-Config"
        location(out)
end

for _, name in ipairs({ "GLFW", "Glad", "ImGui", "stb_image", "Catch2", "Hazel", "Hazel-Test", "Sandbox" }) do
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
