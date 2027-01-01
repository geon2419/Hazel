#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

parse_config "$@"
check_dependencies
generate
build_all "$1"
