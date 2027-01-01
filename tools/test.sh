#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

parse_config "$@"
check_dependencies
generate
build_target "$1" Hazel-Test
run_tests "$OUT/bin/$1-macosx-AARCH64/Hazel-Test/Hazel-Test"
