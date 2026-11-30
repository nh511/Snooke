# Snooker Project State

Updated: 2026-11-30. This is a compact navigation snapshot, not live environment verification.
Task status authority: the main table in `docs/TASK_STATUS.md`; acceptance: `docs/EXECUTABLE_TASKS.md`.

## Repository and live checks

- Default branch: `main`; remote: `https://github.com/nh511/Snooke.git`.
- Implementation/health baseline: `8e13c28`; detailed handoff baseline: `4ae8027`.
- Those are reference commits, not a claim about the current HEAD.
- At session start: `git status --short --branch` and `git log -1 --oneline`.
- When remote freshness matters, use `git fetch origin` or `git ls-remote origin refs/heads/main` and report network failures as unverified. Cached `origin/main` alone is not fresh verification.
- `build/` and `build-evidence/` were removed on the original machine. Their presence is environment-dependent; regenerate rather than copy them.

## Project purpose and ownership

A Snooker 3D game targeting Unreal Engine 5.8.4; not a complete playable MVP.

- `PhysicsCore`: UE-independent C++17 physics, snapshots, events, faults and replay.
- `RulesCore`: UE-independent scoring, fouls, turns, frame state and rule transitions.
- `AICore`: read-only queries, candidates, physical evaluation and difficulty weighting.
- `UnrealProject`: UE assets, input, actors/components, UI, animation, audio and packaging.
- Stable constraints: `AGENTS.md`; decision rationale: `docs/DECISIONS.md` (read relevant sections only).

## Task status snapshot

- DONE: `66/121`
- REVIEW: `14`
- BLOCKED: `2` (`FND-002`, `FND-003`: original machine lacked UE environment/resource acceptance)
- TODO: `39`

The 39 unlisted tasks are `COR-007~010`, `INT-001~016`, `CHA-001~008`, `PRE-001~009`, `REL-003`, and `REL-005`.
The previously agreed standalone task set is implemented; UE acceptance remains separate. This does not mean no independent bug fixes or verification work can remain.

## Active slice and resume pointer

- Active UE development task: none; not yet started on the new machine.
- Active checkpoint: none. Template and lifecycle: [sessions/README.md](sessions/README.md).
- Next goal: on the UE-capable machine, verify the installed engine and FND-002 prerequisites.
- This card does not authorize new implementation, commits or pushes; follow the current user request.

## Next engineering chain

Current documented phase: UE integration preparation; project/plugin modules are still skeletons at the baseline above.

1. FND-002: generate/build/open the real UE project. FND-003: validate actual UE resources separately.
2. COR-007: minimal UE wrapper for `ISnookerPhysicsService`.
3. COR-008: FVector/FQuat/FTransform, units and handedness conversion tests.
4. COR-009: compile the same PhysicsCore/RulesCore sources into the plugin.
5. COR-010: compare UE and CLI events/final snapshots.
6. DAT-001~006 UE adapters, then VAL-001/002 UE acceptance.

Use direct upstream/downstream acceptance as design context; implement only the current agreed slice. Check task dependencies before treating this overview as a schedule.

## Historical health evidence, not a new test run

Recorded in `docs/TASK_STATUS.md` on 2026-11-20:

- `health-final-20261120`: working-tree Debug/Release CTest `94/94` each.
- `health-clean-20261120`: clean source-copy Debug/Release `94/94` each; this run preceded the final health-fix commit.
- Strict MSVC `/W4` core-library build reported passing without warnings after the health fixes.
- Core UE-header isolation, Node syntax and Chrome/CDP viewer checks passed in that audit.
- Local raw logs were deleted with the build directories; committed summaries remain in `docs/evidence/` and `docs/VALIDATION_ARCHIVE.md`.

Do not claim these tests ran in a new session. Revalidate changes and the new toolchain as required; do not copy old binaries.

## Blockers to recheck on the new machine

- The original machine had no verified UE5.8.4 environment; do not inherit that as a permanent fact about another machine.
- FND-002 needs real project generation, Editor Development/DebugGame builds and editor startup.
- FND-003 needs real assets; README placeholders are insufficient.

## Reading and maintenance

Read this card, its active checkpoint if set, the selected task-table row and matching acceptance section. Then use only the relevant subsection of `docs/UE5_NEW_MACHINE_HANDOFF.md` to locate code.
Avoid whole-repository, baseline CSV and historical-log dumps. Expand for concrete dependencies rather than blocking correct work at an arbitrary file count.
At a session boundary update the active slice/pointer, blockers, date and changed counts; preserve upstream/downstream contracts in the checkpoint. Keep this card short, do not append session history, and do not try to embed the hash of its own commit as "latest commit".
