# Contributing

## Commit and PR Rules

All commit messages, PR titles, and PR descriptions must be written in English (ASCII characters only) and must not include a scope.

### Format

```text
type: description
```

### Allowed Types

- `feat`: add a new feature
- `fix`: fix a bug
- `refactor`: restructure code without changing behavior
- `docs`: update documentation or diagrams
- `test`: add or update tests
- `build`: change build configuration or dependencies
- `ci`: update CI workflows or checks
- `chore`: routine maintenance (for example, submodule updates)
- `perf`: improve performance
- `style`: formatting-only changes
- `revert`: revert a previous change

### Rules

- Do not include a scope (for example, `fix(premake): ...` is rejected).
- Do not end the title or commit subject with a period.
- Use English ASCII characters only across commit messages, PR titles, and PR bodies.
- Use the imperative mood in the description (for example, `feat: add Sandbox2D layer`).

### PR Body

Every PR must include the following non-empty sections in English (see `.github/PULL_REQUEST_TEMPLATE.md`):

- `## Summary`
- `## Changes`
- `## Verification`

`## Notes / Unverified` is optional.

## Enforcement

- Local hook: `.githooks/commit-msg` validates commit messages before a commit is created.
  - Enable repository hooks with `git config core.hooksPath .githooks`.
  - If an editor or tool manages `core.hooksPath` (for example, Cursor agent hooks), update its chained original hooks path to `.githooks` instead of overwriting it.
- CI check: `.github/workflows/ci-conventions.yml` (`ci/conventions`) validates the PR title, PR body, and every non-merge commit message in the PR.
