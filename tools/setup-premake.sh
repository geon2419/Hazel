#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd -P)"
version=5.0.0

fail() {
    echo "Premake: $*" >&2
    exit 1
}

verify_hash() {
    local actual
    actual="$("${hash_command[@]}" "$1")"
    [[ "${actual%% *}" == "$2" ]] || fail "SHA-256 mismatch: $1"
}

[[ $# -le 1 ]] || fail "Expected at most one option."
case "${1:-}" in
    --help|-h) echo "Usage: ./tools/setup-premake.sh [--download|--path]"; exit 0 ;;
    --download|--path|"") ;;
    *) fail "Unknown option: $1" ;;
esac
case "$(uname -sm)" in
    "Darwin arm64")
        platform=macos-arm64
        asset="premake-$version-macosx.tar.gz"
        archive_sha=8952855a0d824f63ca22721f3f32ee947a4762c01008f9eddefeba133bafda0d
        binary_sha=d67b299c0f4ccd20929a1f8befd0d8cc16ee2aba1a75eb40c1e1e3480e42bce8
        hash_command=(shasum -a 256)
        ;;
    "Linux x86_64")
        platform=linux-x64
        asset="premake-$version-linux.tar.gz"
        archive_sha=8e50e143402de3ce0f0fefe4bb3f4f6a7db46c7d66203dc9f134c0348ebfe6c5
        binary_sha=e1e598d3ec583964b40fbf45f9c8d6960359cc9aadc82d0bd1869fc92890c9b4
        hash_command=(sha256sum)
        ;;
    "Linux aarch64")
        platform=linux-arm64
        asset="premake-core-$version.tar.gz"
        archive_sha=ed52d17463112d6b93bc6e34bb6e15c6332e1f313ad5259fdde60e270aa30aec
        hash_command=(sha256sum)
        ;;
    *) fail "Expected macOS arm64 or Linux x86_64/aarch64." ;;
esac
cache="$root/build/premake/$version/$platform"
bin="$cache/premake5"

if [[ "${1:-}" == --download && ! -e "$bin" ]]; then
    mkdir -p "$cache"
    temp="$(mktemp -d "$cache/tmp.XXXXXX")"
    trap 'rm -rf -- "$temp"' EXIT
    url="https://github.com/premake/premake-core/releases/download/v$version/$asset"
    if [[ "$platform" == linux-arm64 ]]; then
        url="https://codeload.github.com/premake/premake-core/tar.gz/refs/tags/v$version"
    fi
    curl -fsSL --proto '=https' "$url" -o "$temp/$asset"
    verify_hash "$temp/$asset" "$archive_sha"
    if [[ "$platform" == linux-arm64 ]]; then
        # Upstream publishes Linux binaries only for x86_64. Pin the source instead.
        tar -xzf "$temp/$asset" -C "$temp"
        src="$temp/premake-core-$version"
        make -C "$src" -f Bootstrap.mak linux PREMAKE_OPTS=--curl-src=none
        cp "$src/bin/release/premake5" "$temp/premake5"
        (cd "$temp" && sha256sum premake5 > premake5.sha256)
        mv -f "$temp/premake5.sha256" "$cache/premake5.sha256"
    else
        tar -xzf "$temp/$asset" -C "$temp" premake5
        verify_hash "$temp/premake5" "$binary_sha"
    fi
    chmod u+x "$temp/premake5"
    mv -n "$temp/premake5" "$bin"
fi

if [[ -e "$bin" ]]; then
    if [[ "$platform" == linux-arm64 ]]; then
        read -r binary_sha _ < "$cache/premake5.sha256" || fail "Missing checksum for $bin"
    fi
    verify_hash "$bin" "$binary_sha"
else
    bin="$(type -P premake5)" || fail "Install Premake $version on PATH. See README.md for download options."
    bin="$(cd "$(dirname "$bin")" && pwd -P)/premake5"
fi

# Even --version loads premake5.lua in the current directory.
actual="$(cd "$root/tools" && "$bin" --version)"
[[ "$actual" == "premake5 (Premake Build Script Generator) $version" ]] ||
    fail "Expected $version, got '$actual'. Run ./tools/setup-premake.sh --download."
if [[ "${1:-}" == --path ]]; then
    echo "$bin"
else
    echo "$actual"
fi
