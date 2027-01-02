newoption {
	trigger = "windows-arch",
	value = "ARCH",
	description = "Windows target architecture (default: x64)",
	allowed = {
		{ "x64", "Windows x64" },
		{ "arm64", "Windows ARM64" }
	}
}

newoption {
	trigger = "sanitize",
	description = "Enable AddressSanitizer and UndefinedBehaviorSanitizer (macOS/Linux)"
}

newoption {
	trigger = "coverage",
	description = "Collect LLVM source coverage for Hazel-Test (macOS)"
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
VendorLibrary("stb_image")
VendorLibrary("Catch2")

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
		cppdialect "C++23"
		staticruntime "on"
		targetdir ("bin/" .. outputdir .. "/%{prj.name}")
		objdir ("bin-int/" .. outputdir .. "/%{prj.name}")
		files { "%{prj.name}/src/**.h", "%{prj.name}/src/**.cpp" }

	filter "system:macosx or linux"
		buildoptions {
			"-Wall", "-Wextra", "-Wpedantic", "-Werror",
			"-Wshadow", "-Woverloaded-virtual", "-Wimplicit-fallthrough", "-Wformat=2",
			"-Wundef", "-Wswitch-enum", "-Wold-style-cast", "-Wnon-virtual-dtor",
			"-Wconversion", "-Wsign-conversion", "-Wdouble-promotion", "-Wcast-qual",
			"-Wextra-semi", "-Wnull-dereference"
		}

	-- Xcode supplies the macro itself; only the standalone analysis database needs it explicitly.
	filter { "system:macosx", "configurations:Debug", "action:xcode4" }
		xcodebuildsettings { ["CLANG_CXX_STANDARD_LIBRARY_HARDENING"] = "debug" }

	filter { "system:macosx", "configurations:Debug", "action:compilecommands" }
		defines { "_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG" }

	filter { "system:linux", "configurations:Debug" }
		defines { "_GLIBCXX_ASSERTIONS" }

	filter { "system:macosx or linux", "options:sanitize" }
		buildoptions { "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-sanitize-recover=all" }
		if projectKind == "ConsoleApp" then
			linkoptions { "-fsanitize=address,undefined" }
		end

	filter { "system:macosx", "options:sanitize" }
		buildoptions { "-fsanitize=implicit-integer-conversion" }
		if projectKind == "ConsoleApp" then
			linkoptions { "-fsanitize=implicit-integer-conversion" }
		end

	filter { "system:macosx", "options:coverage" }
		buildoptions { "-fprofile-instr-generate", "-fcoverage-mapping" }
		if projectKind == "ConsoleApp" then
			linkoptions { "-fprofile-instr-generate" }
		end

	filter "system:windows"
		systemversion "latest"
		defines { "HZ_PLATFORM_WINDOWS" }
		warnings "Extra"
		externalwarnings "Off"
		fatalwarnings { "All" }
		buildoptions { "/utf-8", "/permissive-", "/Zc:__cplusplus" }

	filter "system:macosx"
		defines { "HZ_PLATFORM_MACOS", "GLFW_INCLUDE_NONE", "GL_SILENCE_DEPRECATION" }

	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX", "GLFW_INCLUDE_NONE" }
		buildoptions { "-pthread" }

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
	links { "GLFW", "Glad", "ImGui", "stb_image" }
	pchheader "hzpch.h"
	pchsource "Hazel/src/hzpch.cpp"

	filter "system:windows"
		defines { "HZ_BUILD_DLL", "GLFW_INCLUDE_NONE" }
		links { "opengl32.lib" }

	filter "system:macosx"
		pchheader "src/hzpch.h"

	-- Xcode precompiles the prefix header directly. The MSVC stub creates an empty archive member.
	filter "action:xcode4"
		removefiles { "Hazel/src/hzpch.cpp" }

	filter {}

local function ConsoleProject(name)
	FirstPartyProject(name, "ConsoleApp")
	includedirs { "Hazel/src" }
	externalincludedirs { "Hazel/vendor/spdlog/include", "Hazel/vendor", "%{IncludeDir.glm}" }
	links { "Hazel" }

	filter "system:windows"
		links { "gdi32" }

	filter "system:linux"
		links { "ImGui", "GLFW", "Glad", "stb_image", "GL", "X11", "dl", "m" }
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
	links { "Catch2" }
	externalincludedirs { "%{IncludeDir.Catch2}" }

	-- Use one coverage map for both profiles. Include inline calls made only by the
	-- client and count unreferenced engine objects instead of omitting them.
	filter { "system:macosx", "options:coverage" }
		files { "Sandbox/src/**.cpp" }
		defines { "HZ_COVERAGE_CLIENT_MAP" }
		linkoptions { "-Wl,-force_load,bin/" .. outputdir .. "/Hazel/libHazel.a" }

filter {}
