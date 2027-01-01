#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

# Keep path names NUL-delimited and the staged bytes out of shell variables.
git diff --cached --name-only --diff-filter=ACMR -z -- Hazel/src Hazel-Test/src Sandbox/src | (
    count=0
    while IFS= read -r -d '' path; do
        case "$path" in
            *.h|*.hh|*.hpp|*.cpp|*.cc|*.cxx|*.inl) ;;
            *) continue ;;
        esac
        if [[ "$count" == 0 ]]; then
            [[ -s .clang-format ]] || fail "Missing .clang-format."
            ./tools/format-version.sh
        fi
        if ! git cat-file blob ":$path" |
            clang-format --dry-run --Werror --style=file --assume-filename="$path"; then
            fail "Could not verify staged content: $path"
        fi
        count=$((count + 1))
    done
    echo "pre-commit: checked $count staged file(s)"
)
