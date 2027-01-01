#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

no_args "$@"
check_dependencies
generate
