#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

parse_smoke "$@"
[[ "$platform" == macos-arm64 ]] || fail "LLVM coverage requires macOS arm64 and Xcode."
check_dependencies
OUT="$OUT-coverage"
generate "$generator" --coverage
build_target Debug Hazel-Test
binary="$OUT/bin/Debug-$suffix/Hazel-Test/Hazel-Test"
if (( smoke )); then
    build_target Debug Sandbox
fi

# Use only this run's profile, even if an earlier run was interrupted.
report="$(mktemp -d "$OUT/report.XXXXXX")"
LLVM_PROFILE_FILE="$report/tests.profraw" run_tests "$binary"
xcrun llvm-profdata merge -sparse "$report/tests.profraw" -o "$report/tests.profdata"
args=("$binary" "-instr-profile=$report/tests.profdata" "$ROOT/Hazel/src")
if (( smoke )); then
    xcrun llvm-cov report "${args[@]}" | tee "$report/unit.txt"
    xcrun llvm-cov export -summary-only "${args[@]}" > "$report/unit.json"
    LLVM_PROFILE_FILE="$report/sandbox.profraw" run_smoke Debug
    xcrun llvm-profdata merge -sparse "$report/tests.profraw" "$report/sandbox.profraw" -o "$report/combined.profdata"
    args=("$binary" "-instr-profile=$report/combined.profdata" "$ROOT/Hazel/src")
fi
xcrun llvm-cov export -summary-only "${args[@]}" > "$report/coverage.json"
python3 tools/coverage-modules.py "$report" | tee "$report/modules.md"
xcrun llvm-cov report "${args[@]}" | tee "$report/summary.txt"
xcrun llvm-cov show -format=html -output-dir="$report/html" "${args[@]}"
echo "Hazel: coverage report: $report/html/index.html"
