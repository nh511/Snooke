# Snooker Project State

Updated: 2026-12-01. This card points to verified evidence and the next task. The main table in [TASK_STATUS.md](TASK_STATUS.md) owns task status, and [EXECUTABLE_TASKS.md](EXECUTABLE_TASKS.md) owns acceptance criteria.

## Repository and environment

- Default branch: main. Remote: [nh511/Snooke](https://github.com/nh511/Snooke.git).
- Independent core health baseline: 8e13c28. New-machine handoff baseline: 4ae8027. FND-004 clone and Editor acceptance input: 2b6a272. The final standalone regression also includes the portable bundle export fix listed in the checkpoint.
- On this machine the installed release is UE 5.8.4 CL 58902052. The VS2022, MSVC, SDK and CMake versions are in the [toolchain and Editor acceptance](evidence/fnd002-20261130.md).
- At each session start, check git status and current HEAD. Verify GitHub freshness with git fetch or git ls-remote. The cached tracking ref can lag the actual branch.
- Build outputs and verification logs are machine-local. Recreate them in a fresh checkout when verifying recovery.

## Task status

| Status | Tasks |
|---|---:|
| DONE | 76/121 |
| REVIEW | 10 |
| IN_PROGRESS | 0 |
| BLOCKED | 0 |
| TODO | 35 |

Stage A has accepted FND-002 (project, Editor builds and module loading), FND-003 (real example resources) and FND-004 (clean clone, LFS and Plugin recovery). The clone passed Development, actual Editor loading, and standalone Debug and Release CTest 94/94 each. See the [FND-004 checkpoint](sessions/2026-11-30-fnd-004-checkpoint.md).

FND-006 is also accepted: the existing logger forwards to six native UE categories with filtering, ShotId/UTF-8 and production reduction. Actual UE5.8.4 Development/Shipping builds and seven real Editor logging cases passed; core Debug/Release CTest passed 94/94 each. See the [FND-006 evidence](evidence/fnd006-20261130.md).

FND-007 is accepted: fresh-source core Debug/Release CTest passed 94/94 each; intentional numeric failures returned raw 1 and CTest 8 in both configurations. A fresh UE5.8.4 Editor build and two real Automation tests passed with Editor/driver exits 0 and cold DDC. See the [FND-007 evidence](evidence/fnd007-20261130.md) and [test entry points](UE_AUTOMATION.md).

## Resume point

COR-010 is DONE. Real world Subsystem service ownership/forwarding and four-scene CLI/UE structured comparison passed with tolerance0 for inputs, ordered events, complete final snapshot/pocket state and independent PhysicsFault. Actual fresh UE5.8.4 Development/DebugGame build and Automation each13/13 passed; Editor/driver all0. Fresh C++17 Debug/Release CTest96/96 each, all exits0. Deliberate reference-input perturbation correctly reports the first difference. Original-source linkage,118 core files without Unreal includes, fresh395-input manifest and unchanged/excluded user mesh are verified. Initial serializer export link failure was fixed in repair retry1/3; sandbox Node EPERM is separately retained. Active checkpoint: [COR-010](sessions/2026-12-01-cor-010-checkpoint.md), [evidence](evidence/cor010-20261201.md). Stop here; no other task is started.

Accepted upstream: FND-008 is DONE. Its fresh core Debug/Release passed 95/95 each, three UE5.8.4 builds and Shipping guards passed, and Development/DebugGame Automation each passed 7/7 including real D3D12 pixel checks. See the [checkpoint](sessions/2026-11-30-fnd-008-checkpoint.md) and [evidence](evidence/fnd008-20261130.md). The user's saved static-mesh change is separate from the task commits and must be preserved.

After each task passes acceptance, follow the [version control and recovery workflow](VERSION_CONTROL.md) to integrate upstream changes, push the task, and verify the GitHub branch.

## Ownership and scope

The project targets a playable Snooker MVP. PhysicsCore, RulesCore and AICore are independent C++17 cores. UE owns presentation, resources and user interaction. The current UE Plugin provides module startup, dependency rules, unified log forwarding, development Automation tests, developer debug configuration/runtime switches, read-only diagnostic drawing, world Subsystem and ball/table presentation bindings and COR-008 checked native type conversion. Unconfigured public service calls reject simulation; COR-010 adds explicit native bundle configuration and exclusive real service ownership, while event/fault subscriptions remain separate. COR-009 directly compiles the original PhysicsCore/RulesCore source trees through UBT, with accepted build/link/load checks. COR-010 real service forwarding and UE/CLI simulation parity are accepted for the documented fixed scenarios, with native explicit configuration and no automatic ticking. The three real assets validate the resource layout and recovery. Gameplay assets remain future work.

Read the active checkpoint and the relevant task row and acceptance section first. The [new-machine handoff](UE5_NEW_MACHINE_HANDOFF.md) locates the sources for the selected task. Stable constraints are in [AGENTS.md](../AGENTS.md) and rationale is in [DECISIONS.md](DECISIONS.md). Keep this card current at session boundaries and keep historical detail in checkpoint and evidence documents.
