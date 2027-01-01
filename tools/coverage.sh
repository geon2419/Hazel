#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

no_args "$@"
[[ "$platform" == macos-arm64 ]] || fail "LLVM coverage requires macOS arm64 and Xcode."
check_dependencies
OUT="$OUT-coverage"
generate "$generator" --coverage
build_target Debug Hazel-Test
binary="$OUT/bin/Debug-$suffix/Hazel-Test/Hazel-Test"

# Use only this run's profile, even if an earlier run was interrupted.
report="$(mktemp -d "$OUT/report.XXXXXX")"
LLVM_PROFILE_FILE="$report/tests.profraw" run_tests "$binary"
xcrun llvm-profdata merge -sparse "$report/tests.profraw" -o "$report/tests.profdata"
args=("$binary" "-instr-profile=$report/tests.profdata" "$ROOT/Hazel/src")
xcrun llvm-cov report "${args[@]}" | tee "$report/summary.txt"
xcrun llvm-cov show -format=html -output-dir="$report/html" "${args[@]}"
echo "Hazel: coverage report: $report/html/index.html"
