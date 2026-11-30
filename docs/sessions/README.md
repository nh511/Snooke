# Session Checkpoints

This directory stores compact handoffs between coding sessions. A checkpoint is a summary of a vertical slice, not a copy of the chat history.

## Naming

```text
YYYY-MM-DD-<task-or-slice>-checkpoint.md
```

Examples:

```text
2026-11-30-cor-007-checkpoint.md
2026-12-01-dat-assets-checkpoint.md
```

## Required checkpoint format

```markdown
# <Task or vertical slice>

- Date:
- Branch:
- Commit:
- Status: DONE / REVIEW / BLOCKED / IN_PROGRESS

## Goal

## Completed

## Modified files

## Tests and evidence

- command:
- result:
- evidence path:

## Failures and root causes

## Remaining acceptance

## Direct upstream/downstream contracts

## Next session: read only

- file 1
- file 2

## Next session: do not read unless needed

- unrelated module
- build output
- large baseline CSV
```

## Rules

- Keep a checkpoint short; preserve task IDs, paths, commands, commit IDs, failures, and next files.
- Do not paste full build logs or full source files.
- If a fact was not verified, write `UNCONFIRMED` instead of guessing.
- Update `docs/PROJECT_STATE.md` when the project-wide phase, blocker, latest commit, or task statistics change.
