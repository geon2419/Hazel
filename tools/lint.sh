#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

options="[--check|--fix]"
[[ $# -le 1 ]] || usage "$options" 2
case "${1:-}" in
    ""|--check) flags=(--dry-run --Werror) ;;
    --fix) flags=(-i) ;;
    --help|-h) usage "$options" 0 ;;
    *) usage "$options" 2 ;;
esac

[[ -s .clang-format ]] || fail "Missing .clang-format."
./tools/format-version.sh
find Hazel/src Hazel-Test/src Sandbox/src -type f -print0 | (
    files=()
    while IFS= read -r -d '' path; do
        case "$path" in
            *.h|*.hh|*.hpp|*.cpp|*.cc|*.cxx|*.inl) files+=("$path") ;;
        esac
    done
    [[ ${#files[@]} -gt 0 ]] || fail "No C/C++ files to format."
    clang-format --style=file "${flags[@]}" "${files[@]}"
    echo "clang-format ${1:---check}: ${#files[@]} file(s) passed"
)
