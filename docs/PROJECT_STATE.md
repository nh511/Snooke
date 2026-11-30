# Snooker Project State

Updated: 2026-11-30

## Repository

- Branch: `main`
- Latest local commit: `4ae8027` (`文档: 添加UE5新电脑开发交接索引`)
- Remote: `origin/main` was synchronized at the last successful push.
- Working tree: clean at the start of this state snapshot.
- Build directories are intentionally absent; regenerate them when needed.

## Project purpose

A Snooker 3D game targeting Unreal Engine 5.8.4.

- `PhysicsCore`: deterministic, UE-independent C++17 physics.
- `RulesCore`: UE-independent scoring and match rules.
- `AICore`: read-only state queries, candidate generation, physical evaluation, and difficulty weighting.
- `UnrealProject`: UE presentation, assets, input, actors, components, UI, animation, audio, and packaging.

The project is not a complete playable MVP yet.

## Task status

- DONE: `66/121`
- REVIEW: `14`
- BLOCKED: `2` (`FND-002`, `FND-003`, UE environment/resource acceptance)
- TODO: `39`

The 39 unlisted tasks are `COR-007~010`, `INT-001~016`, `CHA-001~008`, `PRE-001~009`, `REL-003`, and `REL-005`; these require UE5, UE editor/runtime, packaging, or target hardware.

## Current phase

Prepare and execute UE5 integration on a machine with Unreal Engine 5.8.4.
The UE project and plugin are currently module skeletons. The next engineering chain is:

1. FND-002/FND-003: generate, build, and open the real UE project.
2. COR-007: minimal UE wrapper around `ISnookerPhysicsService`.
3. COR-008: FVector/FQuat/FTransform and unit/handedness conversion tests.
4. COR-009: compile the same PhysicsCore/RulesCore sources into the plugin.
5. COR-010: compare UE and CLI events/final snapshots.
6. DAT-001~006, then VAL-001/002.

## Recent health evidence

The latest completed health pass before the build-directory cleanup had:

- Debug CTest: `94/94`
- Release CTest: `94/94`
- Clean source-copy Debug/Release: `94/94`
- Strict MSVC `/W4` core-library build: passed with no warnings after `/EHsc` and signedness/shadowing fixes.
- Core directories contain no Unreal headers.
- Node/JavaScript syntax checks passed.

These are historical evidence summaries; regenerate local build output on the new machine rather than copying old build directories.

## Current blockers

- UE5.8.4 must be installed and accessible.
- FND-002 requires real project-file generation, Editor Development/DebugGame builds, and editor startup.
- FND-003 requires real UE resource validation; README placeholders are insufficient.

## Reading policy

For a new session, read this file first, then only the current task entry in `docs/TASK_STATUS.md`, the matching task section in `docs/EXECUTABLE_TASKS.md`, and the minimal files listed in `docs/UE5_NEW_MACHINE_HANDOFF.md`.
Do not scan `build`, `build-evidence`, all baselines, or all historical logs.
