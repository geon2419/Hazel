#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

usage_check() {
    echo "Usage: ./tools/check.sh [--report-status] [--smoke-test]"
}

report_status=0
smoke_arg=""
while (( $# )); do
    case "$1" in
        --report-status) report_status=1; shift ;;
        --smoke-test) smoke_arg=--smoke-test; shift ;;
        -h|--help) usage_check; exit 0 ;;
        *) usage_check >&2; exit 2 ;;
    esac
done

status_context="local/$platform"
status_sha=""
status_reported=0
status_pending_sent=0

report_on_exit() {
    local rc=$?
    if (( report_status && status_pending_sent && ! status_reported )); then
        status_reported=1
        if (( rc != 0 )); then
            ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
                --state failure --description "Quality checks failed (exit $rc)" || true
        fi
    fi
    return "$rc"
}

if (( report_status )); then
    status_sha="$(git rev-parse HEAD)"
    ./tools/report-status.sh --verify-only --sha "$status_sha" --context "$status_context"
    trap report_on_exit EXIT
    ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
        --state pending --description "Running $platform builds, tests, clang-tidy and sanitizers..."
    status_pending_sent=1
fi

check_tools
check_dependencies
./tools/format.sh --check
./tools/tidy.sh
generate
summary=""
for config in Debug Release; do
    build_all "$config"
    test_out="$(run_tests "$OUT/bin/$config-$suffix/Hazel-Test/Hazel-Test")"
    printf '%s\n' "$test_out"
    if [[ -n "$smoke_arg" ]]; then run_smoke "$config"; fi
    line="$(grep -E '^All tests passed \(' <<< "$test_out" | tail -n 1 || true)"
    if [[ -n "$line" ]]; then
        summary="$line"
    fi
done
./tools/sanitize.sh ${smoke_arg:+"$smoke_arg"}
if [[ "$platform" == macos-arm64 ]]; then
    ./tools/coverage.sh ${smoke_arg:+"$smoke_arg"}
fi
echo "Hazel: format, clang-tidy, Debug, Release and sanitizer checks passed."

if (( report_status )); then
    desc="Debug, Release, clang-tidy and sanitizers passed"
    if [[ -n "$summary" ]]; then
        desc="Debug, Release, tidy, ASan/UBSan: $summary"
    fi
    status_reported=1
    ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
        --state success --description "$desc"
fi
