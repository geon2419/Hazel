newoption {
	trigger = "windows-arch",
	value = "ARCH",
	description = "Windows target architecture (default: x64)",
	allowed = {
		{ "x64", "Windows x64" },
		{ "arm64", "Windows ARM64" }
	}
}

workspace "Hazel"
	configurations
	{
		"Debug",
		"Release",
		"Dist"
	}

	startproject "Sandbox"

outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

-- Include directories relative to root folder (solution directory)
IncludeDir = {}
IncludeDir["GLFW"] = "Hazel/vendor/GLFW/include"
IncludeDir["Glad"] = "Hazel/vendor/Glad/include"
IncludeDir["ImGui"] = "Hazel/vendor/imgui"
IncludeDir["glm"] = "Hazel/vendor/glm"
IncludeDir["Catch2"] = "Hazel/vendor/Catch2"
IncludeDir["stb_image"] = "Hazel/vendor/stb_image"

local function DisableVcpkg(prj)
	premake.w('<VcpkgEnabled>false</VcpkgEnabled>')
end

if _ACTION and _ACTION:find("^vs") then
	require("vstudio")
	premake.override(premake.vstudio.vc2010.elements, "globals", function(base, prj)
		local calls = base(prj)
		table.insert(calls, DisableVcpkg)
		return calls
	end)
end

filter "system:windows"
	architecture (_OPTIONS["windows-arch"] == "arm64" and "ARM64" or "x64")

filter "system:macosx"
	architecture "ARM64"

filter "system:linux"
	architecture (_OPTIONS["arch"] or os.hostarch())

filter {}

local function VendorLibrary(name)
	project(name)
		location("build/projects/" .. name)
		kind "StaticLib"
		staticruntime "on"
		targetdir ("bin/" .. outputdir .. "/%{prj.name}")
		objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

	filter "system:windows"
		systemversion "latest"

	filter "configurations:Debug"
		runtime "Debug"
		symbols "on"

	filter "configurations:Release or Dist"
		runtime "Release"
		optimize "on"

	filter {}
	include("build-scripts/" .. name .. ".lua")
end

VendorLibrary("GLFW")
include "Hazel/vendor/Glad"
VendorLibrary("ImGui")

-- The compilation database only supports targets that compile source files.
if _ACTION ~= "compilecommands" then
	project "Hazel-Config"
		location "."
		kind "Utility"
		language "C++"
		files { ".clang-format", "premake5.lua", "tools/lint.ps1" }
end

local function FirstPartyProject(name, projectKind)
	project(name)
		location(name)
		kind(projectKind)
		language "C++"
		cppdialect "C++20"
		staticruntime "on"
		targetdir ("bin/" .. outputdir .. "/%{prj.name}")
		objdir ("bin-int/" .. outputdir .. "/%{prj.name}")
		files { "%{prj.name}/src/**.h", "%{prj.name}/src/**.cpp" }

	filter "system:windows"
		systemversion "latest"
		defines { "HZ_PLATFORM_WINDOWS" }
		warnings "Extra"
		externalwarnings "Off"
		buildoptions { "/utf-8", "/permissive-", "/Zc:__cplusplus" }

	filter "system:macosx"
		defines { "HZ_PLATFORM_MACOS", "GLFW_INCLUDE_NONE", "GL_SILENCE_DEPRECATION" }
		buildoptions { "-Wall", "-Wextra", "-Wpedantic" }

	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX", "GLFW_INCLUDE_NONE" }
		buildoptions { "-Wall", "-Wextra", "-Wpedantic", "-pthread" }

	filter "configurations:Debug"
		defines { "HZ_DEBUG", "HZ_ENABLE_ASSERTS" }
		runtime "Debug"
		symbols "on"

	filter "configurations:Release"
		defines { "HZ_RELEASE" }
		runtime "Release"
		optimize "on"

	filter "configurations:Dist"
		defines { "HZ_DIST" }
		runtime "Release"
		optimize "on"

	filter {}
end

FirstPartyProject("Hazel", "StaticLib")
	files
	{
		"Hazel/vendor/stb_image/**.h",
		"Hazel/vendor/stb_image/**.cpp",
		"Hazel/vendor/glm/glm/**.hpp",
		"Hazel/vendor/glm/glm/**.inl"
	}

	defines { "_CRT_SECURE_NO_WARNINGS" }
	includedirs { "Hazel/src" }
	externalincludedirs
	{
		"Hazel/vendor/spdlog/include",
		"%{IncludeDir.GLFW}",
		"%{IncludeDir.Glad}",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.stb_image}"
	}
	links { "GLFW", "Glad", "ImGui" }
	pchheader "hzpch.h"
	pchsource "Hazel/src/hzpch.cpp"

	filter "system:windows"
		defines { "HZ_BUILD_DLL", "GLFW_INCLUDE_NONE" }
		links { "opengl32.lib" }

	filter "system:macosx"
		pchheader "src/hzpch.h"

	-- GCC 13 rejects stb_image's SSE2 shift intrinsics in unoptimized x64 builds.
	filter { "system:linux", "architecture:x86_64" }
		defines { "STBI_NO_SIMD" }

	filter {}

local function ConsoleProject(name)
	FirstPartyProject(name, "ConsoleApp")
	includedirs { "Hazel/src" }
	externalincludedirs { "Hazel/vendor/spdlog/include", "Hazel/vendor", "%{IncludeDir.glm}" }
	links { "Hazel" }

	filter "system:windows"
		links { "gdi32" }

	filter "system:linux"
		links { "ImGui", "GLFW", "Glad", "GL", "X11", "dl", "m" }
		linkoptions { "-pthread" }

	filter "system:macosx"
		links { "Cocoa.framework", "IOKit.framework", "QuartzCore.framework", "CoreFoundation.framework",
		        "CoreVideo.framework", "OpenGL.framework" }

	filter {}
end

ConsoleProject("Sandbox")
	files { "Sandbox/assets/shaders/**.glsl", "Sandbox/packages.config" }
	filter "system:not linux"
		links { "ImGui" }
	filter {}

ConsoleProject("Hazel-Test")
	files { "%{IncludeDir.Catch2}/catch_amalgamated.cpp" }
	externalincludedirs { "%{IncludeDir.Catch2}" }

filter {}
