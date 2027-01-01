#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf '%s\n' \
        'Usage: tools/report-status.sh --context CONTEXT --state pending|success|failure|error' \
        '                              [--description TEXT] [--sha SHA] [--repo OWNER/REPO]' \
        '                              [--target-url URL] [--allow-dirty] [--verify-only] [--dry-run]' \
        '' \
        'Publishes a GitHub Commit Status for the current repository using gh api.' \
        'Refuses to run when the working tree or submodules have uncommitted changes' \
        'unless --allow-dirty is given.'
}

parse_repo_from_url() {
    local url="$1"
    url="${url%.git}"
    case "$url" in
        https://github.com/*/*)
            printf '%s\n' "${url#https://github.com/}"
            ;;
        http://github.com/*/*)
            printf '%s\n' "${url#http://github.com/}"
            ;;
        git@github.com:*/*)
            printf '%s\n' "${url#git@github.com:}"
            ;;
        ssh://git@github.com/*/*)
            printf '%s\n' "${url#ssh://git@github.com/}"
            ;;
        *)
            return 1
            ;;
    esac
}

context=""
state=""
description=""
sha=""
repo=""
target_url=""
allow_dirty=0
verify_only=0
dry_run=0

while (( $# )); do
    case "$1" in
        --context|--state|--description|--sha|--repo|--target-url)
            [[ $# -ge 2 ]] || { usage >&2; exit 2; }
            case "$1" in
                --context) context="$2" ;;
                --state) state="$2" ;;
                --description) description="$2" ;;
                --sha) sha="$2" ;;
                --repo) repo="$2" ;;
                --target-url) target_url="$2" ;;
            esac
            shift 2
            ;;
        --allow-dirty) allow_dirty=1; shift ;;
        --verify-only) verify_only=1; shift ;;
        --dry-run) dry_run=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
done

[[ -n "$context" ]] || { echo "Hazel: --context is required." >&2; exit 2; }
if (( ! verify_only )); then
    case "$state" in
        pending|success|failure|error) ;;
        *) echo "Hazel: --state must be pending, success, failure, or error." >&2; exit 2 ;;
    esac
fi

if (( ! dry_run )); then
    command -v gh >/dev/null || { echo "Hazel: gh CLI is required for --report-status." >&2; exit 1; }
fi

git rev-parse --is-inside-work-tree >/dev/null || { echo "Hazel: Not inside a Git repository." >&2; exit 1; }

if (( ! allow_dirty )); then
    dirty="$(git status --porcelain --ignore-submodules=none)"
    if [[ -n "$dirty" ]]; then
        echo "Hazel: Refusing to report status with uncommitted changes:" >&2
        printf '%s\n' "$dirty" >&2
        exit 1
    fi
fi

if [[ -z "$sha" ]]; then
    sha="$(git rev-parse HEAD)"
fi
[[ "$sha" =~ ^[0-9a-fA-F]{40}$ ]] || { echo "Hazel: Invalid commit SHA: $sha" >&2; exit 1; }

if [[ -z "$repo" ]]; then
    origin_url="$(git remote get-url origin 2>/dev/null || true)"
    if [[ -z "$origin_url" ]]; then
        echo "Hazel: Cannot determine repository; missing origin remote." >&2
        exit 1
    fi
    repo="$(parse_repo_from_url "$origin_url" || true)"
    if [[ -z "$repo" || ! "$repo" =~ ^[^/]+/[^/]+$ ]]; then
        echo "Hazel: Unsupported origin URL for GitHub status reporting: $origin_url" >&2
        exit 1
    fi
fi
[[ "$repo" =~ ^[^/]+/[^/]+$ ]] || { echo "Hazel: Invalid repository format (expected OWNER/REPO): $repo" >&2; exit 1; }

# GitHub Commit Status API limits description length to 140 characters.
if (( ${#description} > 140 )); then
    description="${description:0:137}..."
fi

if (( verify_only )); then
    echo "Hazel: status reporting ready ($repo@$sha [$context])."
    exit 0
fi

args=(
    api --method POST "repos/$repo/statuses/$sha"
    -f "state=$state"
    -f "context=$context"
)
if [[ -n "$description" ]]; then
    args+=(-f "description=$description")
fi
if [[ -n "$target_url" ]]; then
    args+=(-f "target_url=$target_url")
fi

if (( dry_run )); then
    printf 'DRY-RUN: repo=%s sha=%s state=%s context=%s description=%s' "$repo" "$sha" "$state" "$context" "$description"
    if [[ -n "$target_url" ]]; then
        printf ' target_url=%s' "$target_url"
    fi
    printf '\n'
    exit 0
fi

gh "${args[@]}" >/dev/null
echo "Hazel: reported $state for $context on ${sha:0:7}."
