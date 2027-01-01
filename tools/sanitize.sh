#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

no_args "$@"
check_dependencies
# Never reuse ordinary Debug objects, PCHs or binaries for instrumented builds.
OUT="$OUT-sanitized"
generate "$generator" --sanitize
build_all Debug
run_tests "$OUT/bin/Debug-$suffix/Hazel-Test/Hazel-Test"
echo "Hazel: ASan and UBSan tests passed."
