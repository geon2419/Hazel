#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "$0")/.." && pwd -P)"
report_script="$repo_root/tools/report-status.sh"
check_script="$repo_root/tools/check.sh"
parallels_script="$repo_root/tools/build-parallels.sh"

tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT

expect_fail() {
    local label="$1"
    shift
    if "$@" >/dev/null 2>&1; then
        echo "FAIL: expected failure for: $label" >&2
        exit 1
    fi
    echo "passed: $label"
}

expect_eq() {
    local label="$1" expected="$2" actual="$3"
    if [[ "$expected" != "$actual" ]]; then
        echo "FAIL: $label" >&2
        echo "  expected: $expected" >&2
        echo "  actual:   $actual" >&2
        exit 1
    fi
    echo "passed: $label"
}

git init -q "$tmp/repo"
(
    cd "$tmp/repo"
    git config user.name "Test User"
    git config user.email "test@example.com"
    git remote add origin "https://github.com/octocat/hello-world.git"
    printf 'hello\n' > README.md
    git add README.md
    git commit -qm "init"
    sha="$(git rev-parse HEAD)"

    out="$("$report_script" --dry-run --context "local/macos-arm64" --state success --description "ok")"
    expect_eq "https dry-run" "DRY-RUN: repo=octocat/hello-world sha=$sha state=success context=local/macos-arm64 description=ok" "$out"

    git remote set-url origin "git@github.com:octocat/hello-world.git"
    out="$("$report_script" --dry-run --context "local/windows-x64" --state pending --description "running")"
    expect_eq "ssh dry-run" "DRY-RUN: repo=octocat/hello-world sha=$sha state=pending context=local/windows-x64 description=running" "$out"

    long_desc="$(printf 'a%.0s' $(seq 1 160))"
    truncated="$(printf 'a%.0s' $(seq 1 137))..."
    out="$("$report_script" --dry-run --context "local/windows-arm64" --state success --description "$long_desc")"
    expect_eq "description truncation" "DRY-RUN: repo=octocat/hello-world sha=$sha state=success context=local/windows-arm64 description=$truncated" "$out"

    expect_fail "invalid state" "$report_script" --dry-run --context "local/test" --state bogus
    expect_fail "missing context" "$report_script" --dry-run --state success
    expect_fail "invalid sha" "$report_script" --dry-run --context "local/test" --state success --sha "not-a-sha"

    printf 'dirty\n' >> README.md
    expect_fail "dirty worktree rejected" "$report_script" --dry-run --context "local/test" --state success
    out="$("$report_script" --dry-run --allow-dirty --context "local/test" --state failure --description "failed")"
    expect_eq "allow-dirty override" "DRY-RUN: repo=octocat/hello-world sha=$sha state=failure context=local/test description=failed" "$out"
)

"$check_script" --help >/dev/null
echo "passed: check.sh --help"
expect_fail "check.sh unknown flag" "$check_script" --unknown-flag
expect_fail "build-parallels.sh --report-status without --test" "$parallels_script" --report-status
echo "passed: all report-status tests"
