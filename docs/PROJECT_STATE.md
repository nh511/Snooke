# Snooker Project State

Updated: 2026-12-17. This card points to verified evidence and the next task. The main table in [TASK_STATUS.md](TASK_STATUS.md) owns task status, and [EXECUTABLE_TASKS.md](EXECUTABLE_TASKS.md) owns acceptance criteria.

## Repository and environment

- Default branch: main. Remote: [nh511/Snooke](https://github.com/nh511/Snooke.git).
- Independent core health baseline: 8e13c28. New-machine handoff baseline: 4ae8027. FND-004 clone and Editor acceptance input: 2b6a272. The final standalone regression also includes the portable bundle export fix listed in the checkpoint.
- On this machine the installed release is UE 5.8.4 CL 58902052. The VS2022, MSVC, SDK and CMake versions are in the [toolchain and Editor acceptance](evidence/fnd002-20261130.md).
- At each session start, check git status and current HEAD. Verify GitHub freshness with git fetch or git ls-remote. The cached tracking ref can lag the actual branch.
- Build outputs and verification logs are machine-local. Recreate them in a fresh checkout when verifying recovery.
- Apply `$project-harness` throughout each project task. See the [project rules](../AGENTS.md#project-harness) for the installation source and invocation.

## Task status

| Status | Tasks |
|---|---:|
| DONE | 103/121 |
| REVIEW | 1 |
| IN_PROGRESS | 0 |
| BLOCKED | 0 |
| TODO | 17 |

Stage A has accepted FND-002 (project, Editor builds and module loading), FND-003 (real example resources) and FND-004 (clean clone, LFS and Plugin recovery). The clone passed Development, actual Editor loading, and standalone Debug and Release CTest 94/94 each. See the [FND-004 checkpoint](sessions/2026-11-30-fnd-004-checkpoint.md).

FND-006 is also accepted: the existing logger forwards to six native UE categories with filtering, ShotId/UTF-8 and production reduction. Actual UE5.8.4 Development/Shipping builds and seven real Editor logging cases passed; core Debug/Release CTest passed 94/94 each. See the [FND-006 evidence](evidence/fnd006-20261130.md).

FND-007 is accepted: fresh-source core Debug/Release CTest passed 94/94 each; intentional numeric failures returned raw 1 and CTest 8 in both configurations. A fresh UE5.8.4 Editor build and two real Automation tests passed with Editor/driver exits 0 and cold DDC. See the [FND-007 evidence](evidence/fnd007-20261130.md) and [test entry points](UE_AUTOMATION.md).

## Resume point

The active checkpoint is [PRE-002](sessions/2026-12-17-pre-002-checkpoint.md). The [approach camera](DECISIONS.md#approach-camera-pre-002-2026-12-17) keeps both balls in view while moving behind the cue ball. In [lab walk mode](../UnrealProject/Content/Snooker/Maps/README.md#approach-the-shot), wait for both balls to settle, press 2 then E and use Q to return. Development and DebugGame each passed 16/16. Standalone Debug and Release each passed 96/96. See the [PRE-002 evidence](evidence/pre002-20261217.md). Check C drive space before the next UE build and confirm the next task before implementation.

[PRE-001](sessions/2026-12-17-pre-001-checkpoint.md) provides the [free observation camera](DECISIONS.md#free-observation-camera-pre-001-2026-12-17) that keeps the target centered as the camera retracts. Press V in [lab walk mode](../UnrealProject/Content/Snooker/Maps/README.md#switch-the-walking-view) to switch views. Development and DebugGame each passed 11/11. Standalone Debug and Release each passed 96/96. See the [PRE-001 evidence](evidence/pre001-20261217.md).

[INT-016](sessions/2026-12-17-int-016-checkpoint.md) provides [settled shot review](DECISIONS.md#settled-shot-review-int-016-2026-12-17). It keeps controls locked until the world service settles, publishes a RulesCore result once and restores walking after dismissal. Development and DebugGame each passed 25/25. Both standalone configurations passed 96/96. See the [INT-016 evidence](evidence/int016-20261217.md).

[INT-015](sessions/2026-12-16-int-015-checkpoint.md) provides [shot submission](DECISIONS.md#shot-submission-int-015-2026-12-16) that captures the pre-shot state and sends one released input to the world service. Both Editor configurations passed 20/20. All 96 standalone cases passed in each configuration after one Debug timeout retry. See the [INT-015 evidence](evidence/int015-20261216.md).

[INT-014](sessions/2026-12-16-int-014-checkpoint.md) provides [forward stroke sampling](DECISIONS.md#forward-stroke-sampling-int-014-2026-12-16) for effective speed and release time. With equal pullback, doubling the sampled speed doubled the uncapped impulse. See the [INT-014 evidence](evidence/int014-20261216.md).

[INT-013](sessions/2026-12-16-int-013-checkpoint.md) provides [pullback input](DECISIONS.md#pullback-input-int-013-2026-12-16) that maps mouse drag and trigger travel to the active cue's limit and blocks early release. See the [INT-013 evidence](evidence/int013-20261216.md).

[INT-012](sessions/2026-12-16-int-012-checkpoint.md) provides the [practice stroke](DECISIONS.md#practice-stroke-int-012-2026-12-16) that offsets the visible cue along its axis from the selected contact point. See the [INT-012 evidence](evidence/int012-20261216.md).

[INT-011](sessions/2026-12-16-int-011-checkpoint.md) provides the [strike validation check](DECISIONS.md#strike-validation-int-011-2026-12-16) that blocks unreachable points before CommitShot. Training explains the reason. See the [INT-011 evidence](evidence/int011-20261216.md).

[INT-010](sessions/2026-12-16-int-010-checkpoint.md) provides the [cue ball strike point widget](DECISIONS.md#cue-ball-strike-point-int-010-2026-12-16) that binds the projected selection to ShotInput and moves the actual mesh tip to the ball surface. See the [INT-010 evidence](evidence/int010-20261216.md).

[INT-009](sessions/2026-12-16-int-009-checkpoint.md) provides [aim sensitivity](DECISIONS.md#aim-sensitivity-int-009-2026-12-16) for mouse and gamepad. Fine motion preserves the coarse centre. See the [INT-009 evidence](evidence/int009-20261216.md).

[INT-008](sessions/2026-12-16-int-008-checkpoint.md) provides [cue aiming](DECISIONS.md#cue-aiming-int-008-2026-12-16) using the draft ShotInput direction to place the cue for mouse and gamepad input. See the [INT-008 evidence](evidence/int008-20261216.md).

[INT-007](sessions/2026-12-16-int-007-checkpoint.md) provides the [reachability query](DECISIONS.md#stance-reachability-int-007-2026-12-16), which returns a feasible stance or a failure reason without moving the pawn. See the [INT-007 evidence](evidence/int007-20261216.md).

[INT-006](sessions/2026-12-16-int-006-checkpoint.md) provides [walking candidates](DECISIONS.md#stance-candidates-int-006-2026-12-16) with feet positions and facing along the shot line. See the [INT-006 evidence](evidence/int006-20261216.md).

[INT-005](sessions/2026-12-16-int-005-checkpoint.md) provides [camera lock and release](../UnrealProject/Content/Snooker/Maps/README.md#lock-the-walking-camera) in Map_PhysicsLab walk mode. Target changes preserved the physics snapshot. See the [INT-005 evidence](evidence/int005-20261216.md).

[INT-004](sessions/2026-12-16-int-004-checkpoint.md) provides the walking stance controls. Hold C to crouch and release to stand when clear. See the [INT-004 evidence](evidence/int004-20261216.md).

[INT-003](sessions/2026-12-16-int-003-checkpoint.md) provides free walking around the table. UE5.8.4 Development and DebugGame each passed 4/4 Editor tests. Standalone Debug and Release each passed 96/96. See the [INT-003 evidence](evidence/int003-20261216.md).

[INT-002](sessions/2026-12-11-int-002-checkpoint.md) loads the [keyboard and mouse mappings](../UnrealProject/Content/Snooker/Data/README.md) for local players. UE5.8.4 Development and DebugGame each passed 10/10 Editor tests, including eight independent PIE action tests. See the [INT-002 evidence](evidence/int002-20261211.md).

[INT-001](sessions/2026-12-11-int-001-checkpoint.md) provides the nine-phase player interaction state machine and permission checks. See the [INT-001 evidence](evidence/int001-20261211.md).

[VAL-002](sessions/2026-12-10-val-002-checkpoint.md) provides world, overhead and timeline views of the same recorded shot. See the [VAL-002 evidence](evidence/val002-20261210.md) and [lab controls](../UnrealProject/Content/Snooker/Maps/README.md).

[VAL-001](sessions/2026-12-10-val-001-checkpoint.md) provides the saved six-pocket lab table and four console presets driven by the world physics service. See the [map evidence](evidence/val001-20261210.md).

[DAT-006](sessions/2026-12-09-dat-006-checkpoint.md) remains accepted. Both Editor configurations reloaded the cue profiles and verified pullback, speed and offset limits. See the [DAT-006 evidence](evidence/dat006-20261209.md).

[DAT-005](sessions/2026-12-09-dat-005-checkpoint.md) remains accepted. Independent capture depth tuning and UE5.8.4 pocket asset reloads passed. See the [DAT-005 evidence](evidence/dat005-20261209.md).

[DAT-004](sessions/2026-12-09-dat-004-checkpoint.md) remains accepted. Mixed rail materials and UE5.8.4 cushion asset reloads passed. See the [DAT-004 evidence](evidence/dat004-20261209.md).

[DAT-003](sessions/2026-12-09-dat-003-checkpoint.md) remains accepted. The standalone dry/damp comparison and UE5.8.4 cloth asset reloads passed. See the [DAT-003 evidence](evidence/dat003-20261208.md).

[DAT-002](sessions/2026-12-08-dat-002-checkpoint.md) remains accepted. Standard and training table assets matched CLI output byte for byte in both UE configurations. See the [DAT-002 evidence](evidence/dat002-20261208.md).

DAT-001 remains accepted. UBallDefinitionAsset imports all eight ball types into the standalone BallDefinition. See the [DAT-001 checkpoint](sessions/2026-12-01-dat-001-checkpoint.md) and [acceptance evidence](evidence/dat001-20261201.md).

COR-004 is accepted for the seven parameter categories, schema and version shared by the CLI and UE through PhysicsBundle v2. See the [COR-004 checkpoint](sessions/2026-12-01-cor-004-checkpoint.md).

COR-010 remains accepted. Real World Subsystem ownership/forwarding and four-scene CLI/UE comparison passed at tolerance 0, including complete parameters, ordered events, final snapshot/pocket state and independent PhysicsFault. Actual UE5.8.4 Development/DebugGame builds and Automation each 13/13 passed. Core Debug/Release CTest each 96/96 passed. The original failure/retry ledger and source provenance are retained in its [checkpoint](sessions/2026-12-01-cor-010-checkpoint.md) and [evidence](evidence/cor010-20261201.md).

Accepted upstream: FND-008 is DONE. Its fresh core Debug/Release passed 95/95 each, three UE5.8.4 builds and Shipping guards passed, and Development/DebugGame Automation each passed 7/7 including real D3D12 pixel checks. See the [checkpoint](sessions/2026-11-30-fnd-008-checkpoint.md) and [evidence](evidence/fnd008-20261130.md). The user's saved static-mesh change is separate from the task commits and must be preserved.

After each task passes acceptance, follow the [version control and recovery workflow](VERSION_CONTROL.md) to integrate upstream changes, push the task, and verify the GitHub branch.

## Ownership and scope

The project targets a playable Snooker MVP. PhysicsCore, RulesCore and AICore are independent C++17 cores. UE owns presentation, resources and user interaction. The current UE Plugin provides module startup, dependency rules, unified log forwarding, development Automation tests, developer debug configuration/runtime switches, read-only diagnostic drawing, world Subsystem and ball/table presentation bindings and COR-008 checked native type conversion. Unconfigured public service calls reject simulation; COR-010 adds explicit native bundle configuration and exclusive real service ownership, while event/fault subscriptions remain separate. COR-009 directly compiles the original PhysicsCore/RulesCore source trees through UBT, with accepted build/link/load checks. The VAL-001 lab actor drives the configured world service and displays core snapshots on a generated table. Its map accompanies the three original resource-layout examples.

Read the active checkpoint and the relevant task row and acceptance section first. The [new-machine handoff](UE5_NEW_MACHINE_HANDOFF.md) locates the sources for the selected task. Stable constraints are in [AGENTS.md](../AGENTS.md) and rationale is in [DECISIONS.md](DECISIONS.md). Keep this card current at session boundaries and keep historical detail in checkpoint and evidence documents.
