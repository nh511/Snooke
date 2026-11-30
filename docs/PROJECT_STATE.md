# Snooker Project State

Updated: 2026-11-30. This card points to verified evidence and the next task. The main table in [TASK_STATUS.md](TASK_STATUS.md) owns task status, and [EXECUTABLE_TASKS.md](EXECUTABLE_TASKS.md) owns acceptance criteria.

## Repository and environment

- Default branch: main. Remote: [nh511/Snooke](https://github.com/nh511/Snooke.git).
- Independent core health baseline: 8e13c28. New-machine handoff baseline: 4ae8027. FND-004 clone and Editor acceptance input: 2b6a272. The final standalone regression also includes the portable bundle export fix listed in the checkpoint.
- On this machine the installed release is UE 5.8.4 CL 58902052. The VS2022, MSVC, SDK and CMake versions are in the [toolchain and Editor acceptance](evidence/fnd002-20261130.md).
- At each session start, check git status and current HEAD. Verify GitHub freshness with git fetch or git ls-remote. The cached tracking ref can lag the actual branch.
- Build outputs and verification logs are machine-local. Recreate them in a fresh checkout when verifying recovery.

## Task status

| Status | Tasks |
|---|---:|
| DONE | 72/121 |
| REVIEW | 10 |
| IN_PROGRESS | 0 |
| BLOCKED | 0 |
| TODO | 39 |

Stage A has accepted FND-002 (project, Editor builds and module loading), FND-003 (real example resources) and FND-004 (clean clone, LFS and Plugin recovery). The clone passed Development, actual Editor loading, and standalone Debug and Release CTest 94/94 each. See the [FND-004 checkpoint](sessions/2026-11-30-fnd-004-checkpoint.md).

FND-006 is also accepted: the existing logger forwards to six native UE categories with filtering, ShotId/UTF-8 and production reduction. Actual UE5.8.4 Development/Shipping builds and seven real Editor logging cases passed; core Debug/Release CTest passed 94/94 each. See the [FND-006 evidence](evidence/fnd006-20261130.md).

FND-007 is accepted: fresh-source core Debug/Release CTest passed 94/94 each; intentional numeric failures returned raw 1 and CTest 8 in both configurations. A fresh UE5.8.4 Editor build and two real Automation tests passed with Editor/driver exits 0 and cold DDC. See the [FND-007 evidence](evidence/fnd007-20261130.md) and [test entry points](UE_AUTOMATION.md).

## Resume point

FND-008 is DONE. Fresh core Debug and Release passed 95/95 each. All three UE5.8.4 builds and Shipping guards passed. Development and DebugGame Editor Automation each passed 7/7. The original D3D12 pixel assertions pass after adding a collision mark in world units and using the engine's unlit text material. The rebuilt working-project Editor displayed the real simulation export, and Snooker is visible in Epic Launcher's My Projects. See the [checkpoint](sessions/2026-11-30-fnd-008-checkpoint.md) and [evidence](evidence/fnd008-20261130.md). The user's saved static-mesh change is separate from FND-008. Await authorization before starting another task.

After each task passes acceptance, follow the [version control and recovery workflow](VERSION_CONTROL.md) to integrate upstream changes, push the task, and verify the GitHub branch.

## Ownership and scope

The project targets a playable Snooker MVP. PhysicsCore, RulesCore and AICore are independent C++17 cores. UE owns presentation, resources and user interaction. The current UE Plugin provides module startup, dependency rules, unified log forwarding, development Automation tests, developer debug configuration/runtime switches and read-only diagnostic drawing. It compiles the original DebugOptions parser only; shared simulation-source compilation and the UE service adapter remain later COR tasks. The three real assets validate the resource layout and recovery. Gameplay assets remain future work.

Read the active checkpoint and the relevant task row and acceptance section first. The [new-machine handoff](UE5_NEW_MACHINE_HANDOFF.md) locates the sources for the selected task. Stable constraints are in [AGENTS.md](../AGENTS.md) and rationale is in [DECISIONS.md](DECISIONS.md). Keep this card current at session boundaries and keep historical detail in checkpoint and evidence documents.
