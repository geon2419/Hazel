#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

options="[--check|--fix]"
[[ $# -le 1 ]] || usage "$options" 2
[[ $# == 1 ]] || set -- --check
case "$1" in
    --check|--fix) ;;
    -h|--help) usage "$options" 0 ;;
    *) usage "$options" 2 ;;
esac

[[ -s .clang-format ]] || fail "Missing .clang-format."
for dir in Hazel/src Hazel-Test/src Sandbox/src; do
    [[ -d "$dir" ]] || fail "Missing $dir."
done
exec ./tools/lint.sh "$1"
