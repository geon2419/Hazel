#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$ROOT"
OUT="$ROOT/build/local-macos"

fail() {
    echo "Hazel: $*" >&2
    exit 1
}

usage() {
    echo "Usage: ./tools/${0##*/}${1:+ $1}"
    exit "$2"
}

no_args() {
    case "${1:-}" in -h|--help) usage "" 0 ;; esac
    [[ $# == 0 ]] || usage "" 2
}

check_tools() {
    [[ "$(uname -sm)" == "Darwin arm64" ]] || fail "Expected macOS arm64."
    echo "Bash $BASH_VERSION"
    git --version
    ./tools/setup-premake.sh
    xcodebuild -version
    xcrun --sdk macosx --find clang++
    ./tools/format-version.sh
}

check_dependencies() {
    local path expected file url
    for path in Hazel/vendor/{GLFW,glm,imgui,spdlog}; do
        expected="$(git rev-parse --verify "HEAD:$path")"
        [[ "$(git rev-parse --verify ":$path")" == "$expected" ]] ||
            fail "Staged submodule change: $path. Check git status."
        if [[ ! -e "$path/.git" ]]; then
            [[ "${1:-}" == "--init" ]] || fail "$path is missing. Run ./tools/setup.sh."
            case "$path" in
                Hazel/vendor/GLFW|Hazel/vendor/imgui)
                    # Older clones may have a fork URL cached in their shared Git config.
                    url="$(git config -f .gitmodules --get "submodule.$path.url")"
                    git -c "submodule.$path.url=$url" submodule update --init --recursive -- "$path"
                    ;;
                *) git submodule update --init --recursive -- "$path" ;;
            esac
        fi
        [[ -e "$path/.git" && "$(git -C "$path" rev-parse HEAD)" == "$expected" ]] ||
            fail "$path does not match $expected. Check git submodule status."
    done

    for file in GLFW/{include/GLFW/glfw3.h,src/context.c} glm/glm/glm.hpp \
        imgui/{imgui.h,imgui.cpp,imgui_demo.cpp,backends/imgui_impl_{glfw,opengl3}.cpp} spdlog/include/spdlog/spdlog.h \
        Glad/{include/glad/glad.h,include/KHR/khrplatform.h,src/glad.c,premake5.lua} \
        Catch2/catch_amalgamated.{hpp,cpp} stb_image/stb_image.{h,cpp}; do
        [[ -s "Hazel/vendor/$file" ]] || fail "Missing Hazel/vendor/$file. Check your checkout and run ./tools/setup.sh."
    done
}

parse_config() {
    case "${1:-}" in -h|--help) usage "Debug|Release" 0 ;; esac
    [[ $# == 1 && ( "$1" == Debug || "$1" == Release ) ]] || usage "Debug|Release" 2
}

generate() {
    local entry="$OUT/premake5.lua" file premake
    premake="$(./tools/setup-premake.sh --path)"
    [[ ! -L build && ! -L "$OUT" ]] || fail "Expected a real build/local-macos directory."
    mkdir -p "$OUT"
    if [[ ! -L "$entry" ]]; then
        [[ ! -e "$entry" ]] || fail "Unexpected $entry."
        ln -s ../../tools/local-xcode.lua "$entry"
    fi
    [[ "$(readlink "$entry")" == ../../tools/local-xcode.lua ]] || fail "Unexpected $entry."
    [[ ! -L "$OUT/compile_commands.json" ]] || fail "Will not write compile commands through a symlink."
    for file in "$OUT"/*.xcodeproj{,/project.pbxproj} "$OUT"/Hazel.xcworkspace{,/contents.xcworkspacedata}; do
        [[ ! -L "$file" ]] || fail "Will not generate through symlink: $file"
    done
    (cd "$OUT" && "$premake" "${1:-xcode4}")
}

build_target() {
    local config="$1" scheme="$2"
    echo "Building $scheme ($config)"
    xcodebuild -quiet -workspace "$OUT/Hazel.xcworkspace" -scheme "$scheme" \
        -configuration "$config" -derivedDataPath "$OUT/xcode" build
    [[ -x "$OUT/bin/$config-macosx-AARCH64/$scheme/$scheme" ]] || fail "Missing $scheme executable."
}

build_all() {
    build_target "$1" Hazel-Test
    build_target "$1" Sandbox
}

run_tests() {
    local result
    result="$("$1" --colour-mode none)" || { echo "$result" >&2; return 1; }
    echo "$result"
    # Require both a successful exit and a non-empty Catch2 console summary.
    grep -Eq '^All tests passed \([1-9][0-9]* assertions? in [1-9][0-9]* test cases?\)$' <<< "$result" ||
        fail "No passing Catch2 test cases reported."
}
