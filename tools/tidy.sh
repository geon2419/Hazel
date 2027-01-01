#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

no_args "$@"
[[ -s .clang-tidy ]] || fail "Missing .clang-tidy."
clang-tidy --verify-config
./tools/generate.sh compilecommands
sdk="$(xcrun --sdk macosx --show-sdk-path)"
database="$OUT/tidy"
[[ ! -L "$database" && ! -L "$database/compile_commands.json" ]] || fail "Unexpected tidy database symlink."

# Analyze exactly the files validated by the normalizer. Keep compiler failures fatal.
python3 tools/normalize-compdb.py "$OUT/compile_commands.json" "$database" "$sdk" |
    xargs -0 clang-tidy --quiet -p "$database"
echo "clang-tidy: analysis completed (advisory)"
