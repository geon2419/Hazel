#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

no_args "$@"
check_tools
check_dependencies
./tools/format.sh --check
generate
for config in Debug Release; do
    build_all "$config"
    run_tests "$OUT/bin/$config-macosx-AARCH64/Hazel-Test/Hazel-Test"
done
echo "Hazel: Debug and Release checks passed."
