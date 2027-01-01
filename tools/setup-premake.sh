#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd -P)"
version=5.0.0
asset="premake-$version-macosx.tar.gz"
archive_sha=8952855a0d824f63ca22721f3f32ee947a4762c01008f9eddefeba133bafda0d
binary_sha=d67b299c0f4ccd20929a1f8befd0d8cc16ee2aba1a75eb40c1e1e3480e42bce8
cache="$root/build/premake/$version/macos-arm64"
bin="$cache/premake5"

fail() {
    echo "Premake: $*" >&2
    exit 1
}

verify_hash() {
    local actual
    actual="$(shasum -a 256 "$1")"
    [[ "${actual%% *}" == "$2" ]] || fail "SHA-256 mismatch: $1"
}

[[ $# -le 1 ]] || fail "Expected at most one option."
case "${1:-}" in
    --help|-h) echo "Usage: ./tools/setup-premake.sh [--download|--path]"; exit 0 ;;
    --download|--path|"") ;;
    *) fail "Unknown option: $1" ;;
esac
[[ "$(uname -sm)" == "Darwin arm64" ]] || fail "Expected macOS arm64."

if [[ "${1:-}" == --download && ! -e "$bin" ]]; then
    mkdir -p "$cache"
    temp="$(mktemp -d "$cache/tmp.XXXXXX")"
    trap 'rm -f "$temp/$asset" "$temp/premake5"; rmdir "$temp"' EXIT
    curl -fsSL --proto '=https' "https://github.com/premake/premake-core/releases/download/v$version/$asset" \
        -o "$temp/$asset"
    verify_hash "$temp/$asset" "$archive_sha"
    tar -xzf "$temp/$asset" -C "$temp" premake5
    verify_hash "$temp/premake5" "$binary_sha"
    chmod u+x "$temp/premake5"
    mv -n "$temp/premake5" "$bin"
fi

if [[ -e "$bin" ]]; then
    verify_hash "$bin" "$binary_sha"
else
    bin="$(type -P premake5)" || fail "Install Premake $version or run ./tools/setup-premake.sh --download."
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
