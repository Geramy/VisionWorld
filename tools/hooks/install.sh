#!/usr/bin/env sh
# Point this clone (and its worktrees) at the versioned hooks in tools/hooks/.
set -eu

ROOT=$(git rev-parse --show-toplevel)
chmod +x "$ROOT/tools/hooks/commit-msg" \
         "$ROOT/tools/hooks/pre-commit" \
         "$ROOT/tools/hooks/post-commit" \
         "$ROOT/tools/hooks/pre-push"

git config core.hooksPath tools/hooks
echo "Configured core.hooksPath = tools/hooks"

if command -v bd >/dev/null 2>&1; then
    bd setup claude --project >/dev/null 2>&1 || true
fi
