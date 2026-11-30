# Snooker Technical Decisions

This file records durable project decisions. It is not a task-progress log. Current code and tests establish implementation facts; `docs/EXECUTABLE_TASKS.md` establishes acceptance. Changes to these decisions need an explicit reason, affected contracts and verification, not a silent rewrite.

## UE version

The target engine is Unreal Engine 5.8.4. Do not silently switch to another major/minor or preview version.

## Physics ownership

Unreal Chaos must not decide Snooker ball-table outcomes. `PhysicsCore` owns ball motion, friction, rotation, collision, cushion, pocket, snapshot, event and fault results. Chaos may be used for character collision and non-critical decorative objects.

## Rules ownership

`RulesCore` owns Ball On, scoring, fouls, first contact, turn switching, color respotting, final colors, Free Ball, Miss, frame end, frame saves and migrations. UE presents and orchestrates these results but does not duplicate rule decisions in Blueprint.

## Source ownership

The UE plugin must compile the same `PhysicsCore` and `RulesCore` source files. No copied source tree and no precompiled static-library shortcut for the plugin integration task.

## Service boundary

UE submits validated `ShotInput` to `ISnookerPhysicsService` and reads `PhysicsSnapshot`, `PhysicsEvent`, `PhysicsPerformanceSample` and `PhysicsFault`. UE must not mutate core state directly.

## Fault channel

Faults are not `PhysicsEventKind` values. A physical failure latches `PhysicsRunState::Faulted` and is exposed through `PhysicsFault`, `GetFault()` and the standalone fault-package format.

## Data authority

Versioned PhysicsBundle, table/profile files, snapshots, shot records and rules files are the data exchange and regression authority. DataAsset classes, when implemented, are UE editing/import adapters and must preserve the same versioned values.

## Determinism

Physics traversal uses stable ball IDs and deterministic event tie-breaking. Debug/Release and render frame rates must not change the recorded result within the documented comparison rules.

## Task status semantics

`DONE` means all applicable acceptance criteria passed. `REVIEW` means an independent portion may be complete but UE/target-environment acceptance remains. `BLOCKED` identifies a recorded inability to satisfy acceptance; a missing external prerequisite can be recorded without repeatedly attempting an impossible installation. Repair failures after an initial attempt use the initial-attempt-plus-three-retries rule.

## Context and cross-session continuity

Use one verifiable vertical slice per session, not one isolated file and not necessarily one task ID. Preserve direct upstream inputs, downstream outputs, version/ownership constraints and integration tests in checkpoints. Progressive loading is a default: it must not prevent investigating a necessary dependency. No skill installation or automatic external action is implied by this memory layer.

## Generated files

`build/` and `build-evidence/` are local generated directories. They are intentionally ignored and may be deleted/recreated without affecting source development or committed evidence summaries.
