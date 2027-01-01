#!/usr/bin/env bash
set -euo pipefail

ALLOWED_TYPES='feat|fix|refactor|docs|test|build|ci|chore|perf|style|revert'
SUBJECT_REGEX="^(${ALLOWED_TYPES}): [^[:space:]].*$"
SCOPE_REGEX='^[a-z]+\([^)]*\):'

has_non_ascii() {
  local text="$1"
  printf '%s' "$text" | LC_ALL=C grep -q '[^ -~	]'
}

validate_subject() {
  local label="$1"
  local subject="$2"

  subject="${subject%$'\r'}"

  if [[ -z "$subject" ]]; then
    echo "ERROR: ${label} is empty." >&2
    return 1
  fi

  if has_non_ascii "$subject"; then
    echo "ERROR: ${label} must use English ASCII characters only." >&2
    echo "  Got: ${subject}" >&2
    return 1
  fi

  if [[ "$subject" =~ $SCOPE_REGEX ]]; then
    echo "ERROR: ${label} must not include a scope." >&2
    echo "  Expected: <type>: <description>" >&2
    echo "  Got:      ${subject}" >&2
    return 1
  fi

  if [[ ! "$subject" =~ $SUBJECT_REGEX ]]; then
    echo "ERROR: ${label} must match '<type>: <description>'." >&2
    echo "  Allowed types: feat, fix, refactor, docs, test, build, ci, chore, perf, style, revert" >&2
    echo "  Got:           ${subject}" >&2
    return 1
  fi

  if [[ "$subject" == *. ]]; then
    echo "ERROR: ${label} must not end with a period." >&2
    echo "  Got: ${subject}" >&2
    return 1
  fi

  return 0
}

validate_ascii_lines() {
  local label="$1"
  local content="$2"
  local line_num=0
  local line

  while IFS= read -r line || [[ -n "$line" ]]; do
    line_num=$((line_num + 1))
    line="${line%$'\r'}"
    if has_non_ascii "$line"; then
      echo "ERROR: ${label} must use English ASCII characters only (line ${line_num})." >&2
      echo "  Got: ${line}" >&2
      return 1
    fi
  done <<< "$content"

  return 0
}

validate_commit_text() {
  local label="$1"
  local raw="$2"
  local filtered=""
  local line
  local subject=""

  # Strip git comment lines and normalize CRLF.
  while IFS= read -r line || [[ -n "$line" ]]; do
    line="${line%$'\r'}"
    if [[ "$line" == \#* ]]; then
      continue
    fi
    if [[ -z "$subject" && -n "$line" ]]; then
      subject="$line"
    fi
    filtered+="${line}"$'\n'
  done <<< "$raw"

  validate_subject "${label} subject" "$subject" || return 1
  validate_ascii_lines "${label}" "$filtered" || return 1
  return 0
}

validate_commit_file() {
  local file_path="$1"
  if [[ ! -f "$file_path" ]]; then
    echo "ERROR: Commit message file not found: ${file_path}" >&2
    return 1
  fi

  local raw
  raw="$(cat "$file_path")"
  validate_commit_text "Commit message" "$raw"
}

validate_commit_range() {
  local range="$1"
  local commits
  local sha
  local failed=0

  commits="$(git rev-list --no-merges "$range")"
  if [[ -z "$commits" ]]; then
    echo "OK: No non-merge commits in range ${range}."
    return 0
  fi

  while IFS= read -r sha; do
    [[ -z "$sha" ]] && continue
    local short_sha
    short_sha="$(git rev-parse --short "$sha")"
    local msg
    msg="$(git log -1 --format=%B "$sha")"
    if ! validate_commit_text "Commit ${short_sha}" "$msg"; then
      failed=1
    fi
  done <<< "$commits"

  return "$failed"
}

strip_html_comments() {
  local file_path="$1"
  LC_ALL=C awk '
    BEGIN { in_comment = 0 }
    {
      line = $0
      sub(/\r$/, "", line)
      out = ""
      while (length(line) > 0) {
        if (in_comment) {
          pos = index(line, "-->")
          if (pos == 0) {
            line = ""
          } else {
            line = substr(line, pos + 3)
            in_comment = 0
          }
        } else {
          pos = index(line, "<!--")
          if (pos == 0) {
            out = out line
            line = ""
          } else {
            out = out substr(line, 1, pos - 1)
            line = substr(line, pos + 4)
            in_comment = 1
          }
        }
      }
      print out
    }
  ' "$file_path"
}

check_section_non_empty() {
  local content="$1"
  local section="$2"

  LC_ALL=C awk -v target="## ${section}" '
    BEGIN { found = 0; in_section = 0; has_content = 0 }
    {
      line = $0
      sub(/[[:space:]]+$/, "", line)
      if (line == target) {
        found = 1
        in_section = 1
        next
      }
      if (in_section && line ~ /^## /) {
        in_section = 0
      }
      if (in_section && line ~ /[^[:space:]]/ && line !~ /^[-*][[:space:]]*$/) {
        has_content = 1
      }
    }
    END {
      if (!found) exit 2
      if (!has_content) exit 3
      exit 0
    }
  ' <<< "$content"
}

validate_pr_body_file() {
  local file_path="$1"
  if [[ ! -f "$file_path" ]]; then
    echo "ERROR: PR body file not found: ${file_path}" >&2
    return 1
  fi

  local cleaned
  cleaned="$(strip_html_comments "$file_path")"
  local failed=0

  if ! validate_ascii_lines "PR body" "$cleaned"; then
    failed=1
  fi

  local section
  for section in "Summary" "Changes" "Verification"; do
    local rc=0
    check_section_non_empty "$cleaned" "$section" || rc=$?
    if [[ "$rc" -eq 2 ]]; then
      echo "ERROR: PR body is missing required section '## ${section}'." >&2
      failed=1
    elif [[ "$rc" -eq 3 ]]; then
      echo "ERROR: PR body section '## ${section}' must not be empty." >&2
      failed=1
    fi
  done

  return "$failed"
}

usage() {
  cat <<'EOF'
Usage:
  tools/check-conventions.sh --commit-msg <file>
  tools/check-conventions.sh --commit-range <base>..<head>
  tools/check-conventions.sh --pr-title <title>
  tools/check-conventions.sh --pr-body <file>
EOF
}

if [[ $# -ne 2 ]]; then
  usage >&2
  exit 1
fi

mode="$1"
arg="$2"

case "$mode" in
  --commit-msg)
    validate_commit_file "$arg"
    ;;
  --commit-range)
    validate_commit_range "$arg"
    ;;
  --pr-title)
    validate_subject "PR title" "$arg"
    ;;
  --pr-body)
    validate_pr_body_file "$arg"
    ;;
  *)
    usage >&2
    exit 1
    ;;
esac
