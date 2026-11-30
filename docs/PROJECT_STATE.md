# Snooker Project State

Updated: 2026-11-30. This card points to verified evidence and the next task. The main table in [TASK_STATUS.md](TASK_STATUS.md) owns task status, and [EXECUTABLE_TASKS.md](EXECUTABLE_TASKS.md) owns acceptance criteria.

## Repository and environment

- Default branch: main. Remote: [nh511/Snooke](https://github.com/nh511/Snooke.git).
- Independent core health baseline: 8e13c28. New-machine handoff baseline: 4ae8027. FND-004 clone and Editor acceptance input: 2b6a272. The final standalone regression also includes the portable bundle export fix listed in the checkpoint.
- On this machine the installed release is UE 5.8.4 CL 58902052. The VS2022, MSVC, SDK and CMake versions are in the [toolchain and Editor acceptance](evidence/fnd002-20261130.md).
- At each session start, check git status and current HEAD. Use git ls-remote when checking GitHub freshness. The cached tracking ref can lag the actual branch.
- Build outputs and verification logs are machine-local. Recreate them in a fresh checkout when verifying recovery.

## Task status

| Status | Tasks |
|---|---:|
| DONE | 69/121 |
| REVIEW | 13 |
| IN_PROGRESS | 0 |
| BLOCKED | 0 |
| TODO | 39 |

Stage A has accepted FND-002 (project, Editor builds and module loading), FND-003 (real example resources) and FND-004 (clean clone, LFS and Plugin recovery). The clone passed Development, actual Editor loading, and standalone Debug and Release CTest 94/94 each. See the [FND-004 checkpoint](sessions/2026-11-30-fnd-004-checkpoint.md).

## Resume point

No task is open in this checkpoint. The next Stage A tasks are FND-006 for UE logging, FND-007 for UE automation and FND-008 for developer settings. They remain in REVIEW. Wait for the next authorized slice before resuming them. Stage B begins with COR-007 through COR-010 after Stage A acceptance.

The GitHub branch was at 6746472 during this session. The original local branch and GitHub branch contain different commits after 4ae8027. Local LFS file transport has been verified in an independent clone. GitHub delivery of the three example packages remains to be verified after synchronization and publication.

## Ownership and scope

The project targets a playable Snooker MVP. PhysicsCore, RulesCore and AICore are independent C++17 cores. UE owns presentation, resources and user interaction. The current UE Plugin provides module startup and dependency rules. Shared core compilation and the UE service adapter belong to later COR tasks. The three real assets validate the resource layout and recovery. Gameplay assets remain future work.

Read the active checkpoint and the relevant task row and acceptance section first. The [new-machine handoff](UE5_NEW_MACHINE_HANDOFF.md) locates the sources for the selected task. Keep this card current at session boundaries and keep historical detail in checkpoint and evidence documents.
