#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

options="[$generator|compilecommands]"
[[ $# -le 1 ]] || usage "$options" 2
case "${1:-$generator}" in
    "$generator"|compilecommands) ;;
    --help|-h) usage "$options" 0 ;;
    *) usage "$options" 2 ;;
esac
check_dependencies
generate "$@"
