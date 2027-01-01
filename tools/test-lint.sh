#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/common.sh"

# Never reuse an index inherited from a parent Git process.
unset $(git rev-parse --local-env-vars)
mkdir -p build
fixture="$(mktemp -d "$ROOT/build/lint-test.XXXXXX")"
trap 'rm -rf -- "$fixture"' EXIT
git init -q "$fixture"
mkdir -p "$fixture"/{tools,.githooks,Hazel/src,Hazel-Test/src,Sandbox/src}
cp .clang-format "$fixture/"
cp .githooks/pre-commit "$fixture/.githooks/"
cp tools/{common.sh,format-version.sh,llvm-version.txt,lint.sh,lint-precommit.sh} "$fixture/tools/"
cd "$fixture"

path="Hazel/src/공백 파일.cpp"
good='int value = 1;'
bad='int   value=1;'

snapshot() {
    git write-tree
    if [[ -f "$path" ]]; then
        git hash-object --no-filters -- "$path"
    else
        echo absent
    fi
}

expect() {
    local label="$1" expected="$2" status=0 before output
    shift 2
    before="$(snapshot)"
    output="$("$@" 2>&1)" || status=$?
    [[ "$before" == "$(snapshot)" ]] || fail "$label changed the worktree or index"
    if [[ "$status" != "$expected" ]]; then
        echo "$output" >&2
        fail "$label: expected $expected, got $status"
    fi
    echo "passed: $label"
}

# Set a local fixture baseline without invoking any commit hooks.
baseline() {
    local commit
    commit="$(git -c user.name=Fixture -c user.email=fixture@example.invalid commit-tree "$(git write-tree)" -m test)"
    git update-ref HEAD "$commit"
}

expect "empty index" 0 bash .githooks/pre-commit
printf '%s\n' "$good" > "$path"
git add -- "$path"
printf '%s\n' "$bad" > "$path"
expect "staged good, worktree bad" 0 bash .githooks/pre-commit
expect "non-writing format default" 1 bash tools/lint.sh
git add -- "$path"
printf '%s\n' "$good" > "$path"
expect "staged bad, worktree good" 1 bash .githooks/pre-commit
rm -- "$path"
expect "staged bad, working copy missing" 1 bash tools/lint-precommit.sh
printf '%s\n' "$bad" > "$path"
baseline
git mv -- "$path" "Sandbox/src/이름 변경.cpp"
path="Sandbox/src/이름 변경.cpp"
expect "rename of unformatted blob" 1 bash .githooks/pre-commit
printf '%s\n' "$good" > "$path"
git add -- "$path"
expect "formatted rename" 0 bash .githooks/pre-commit
expect "failed blob read" 1 bash -c 'git() { if [[ "$1" == cat-file ]]; then return 1; fi; command git "$@"; }; source "$0"' tools/lint-precommit.sh
baseline
git rm -q -- "$path"
expect "staged deletion" 0 bash .githooks/pre-commit
