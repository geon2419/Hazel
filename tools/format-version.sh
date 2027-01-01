#!/usr/bin/env bash
set -euo pipefail

expected="$(tr -d '\r\n' < "$(dirname "$0")/llvm-version.txt")"
if ! actual="$(clang-format --version)"; then
    echo "Install clang-format $expected and put it on PATH." >&2
    exit 1
fi
pattern='clang-format version ([^[:space:]]+)'
if [[ ! "$actual" =~ $pattern || "${BASH_REMATCH[1]}" != "$expected" ]]; then
    echo "Expected clang-format $expected on PATH, got: $actual" >&2
    exit 1
fi
echo "$actual"
