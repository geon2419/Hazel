#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

[[ $# -le 1 ]] || usage "[--extended]" 2
checks=""
case "${1:-}" in
    "") ;;
    --extended)
        checks="clang-analyzer-core.*,clang-analyzer-cplusplus.*,bugprone-narrowing-conversions"
        ;;
    -h|--help) usage "[--extended]" 0 ;;
    *) usage "[--extended]" 2 ;;
esac
[[ -s .clang-tidy ]] || fail "Missing .clang-tidy."
expected="$(tr -d '\r\n' < tools/llvm-version.txt)"
actual="$(clang-tidy --version)"
pattern='version ([^[:space:]]+)'
[[ "$actual" =~ $pattern && "${BASH_REMATCH[1]}" == "$expected" ]] ||
    fail "Expected clang-tidy $expected; found $actual"
jobs="${HAZEL_TIDY_JOBS:-2}"
[[ "$jobs" =~ ^[1-9][0-9]*$ ]] || fail "HAZEL_TIDY_JOBS must be a positive integer."
set -- --quiet
if [[ -n "$checks" ]]; then set -- "$@" --checks="$checks"; fi
clang-tidy --verify-config "$@"
./tools/generate.sh compilecommands
sdk=""
if [[ "$platform" == macos-arm64 ]]; then
    sdk="$(xcrun --sdk macosx --show-sdk-path)"
    [[ -d "$sdk" ]] || fail "Missing macOS SDK."
fi
database="$OUT/tidy"
[[ ! -L "$database" && ! -L "$database/compile_commands.json" ]] || fail "Unexpected tidy database symlink."

# Analyze exactly the files validated by the normalizer. Keep compiler failures fatal.
python3 tools/normalize-compdb.py "$OUT/compile_commands.json" "$database" "$sdk" |
    xargs -0 -n 1 -P "$jobs" clang-tidy "$@" -p "$database"
echo "clang-tidy: required checks passed"
