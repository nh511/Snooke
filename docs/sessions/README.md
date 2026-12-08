# Session Checkpoints

This directory stores compact handoffs between coding sessions. A checkpoint summarizes a vertical slice, not the chat history, and does not grant permission for unrelated implementation or publication.

## Naming

```text
YYYY-MM-DD-<task-or-slice>-checkpoint.md
```

Examples: `2026-11-30-cor-007-checkpoint.md`, `2026-12-01-dat-assets-checkpoint.md`.

## Required template

```markdown
# <Task or vertical slice>

- Date:
- Branch:
- Baseline commit (not necessarily current HEAD):
- Working-tree changes/uncommitted files:
- Remote verification (command + date, or UNCONFIRMED):
- Status: DONE / REVIEW / BLOCKED / IN_PROGRESS

## Goal

## Completed

## Modified files

## Tests and evidence

- command:
- result and tested commit/worktree:
- evidence path (present / removed / archived):

## Failures and root causes

- Initial failure:
- Repair retries used: 0/3
- Next action / required external change:

## Remaining acceptance

## Direct upstream/downstream contracts

- Upstream input and invariants:
- Downstream outputs, API/format versions and remaining integration test:
- Current slice non-goals:

## Next session: start here

- file 1
- file 2

## Next session: do not read unless needed

- unrelated module
- build output
- large baseline CSV

## Next-session prompt

Paste the exact copyable prompt from the user-facing final response here.
```

## Rules

- Keep a checkpoint short; preserve task IDs, paths, commands, baseline/current commit information, failures, attempt counts, contracts and next files.
- Do not paste full build logs or full source files. Keep the full log on disk and copy only the first relevant error and nearby lines.
- If a fact was not verified, write `UNCONFIRMED` instead of guessing.
- Start the next session by checking live Git state, then read the active checkpoint rather than every file in this directory.
- Reconcile checkpoint facts with current code and user instructions; do not automatically rerun old commands or trust stale clean/synced flags.
- Prefer about 40-100 lines. Expand only when a concrete handoff needs more detail.
- Update `docs/PROJECT_STATE.md` with the active checkpoint path when the active slice, phase, blocker or task count changes. Do not write a self-referential "latest commit" into the state card.
- End the user-facing final response for every project task with a short, standalone, copyable prompt in a fenced text block. Include the skill, live Git check, state/checkpoint, task ID or next action, and scope. Copy that same prompt into the checkpoint when one is used. A suggested next task is for a new session to authorize and run.
