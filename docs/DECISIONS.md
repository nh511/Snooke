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

## Player interaction (INT-001, 2026-12-11)

Each player owns an interaction state machine in `SnookerGame`. Cancel reverses one
preparation step from Observe through PracticeStroke so the player can revise a choice
without restarting the entire sequence. Release locks player input. Only the service
consumer reports shot acceptance and stopped balls, in that order. It must correlate
notifications with the current shot because the state machine uses ShotId for logging
only. CommitShot grants permission to request submission through the service. No phase
grants direct access to change ball or rule state.

## Enhanced Input (INT-002, 2026-12-11)

The local player loads `IMC_Snooker` through the project's default Enhanced Input
contexts. Mouse look, aim, spin and pullback share Mouse2D. Consumers listen for
`Triggered` to distinguish the active chord because a blocked mapping can still carry
the raw axis value in UE 5.8.4. The hold actions track buttons separately so a pause
in mouse movement does not imply a release. The mapping supplies input intent only.
The player state machine owns permissions. See the [bindings](../UnrealProject/Content/Snooker/Data/README.md).

## Free walking (INT-003, 2026-12-16)

The level lab has no walkable floor mesh. The player therefore uses a swept capsule
on a horizontal plane with UE's `UFloatingPawnMovement` acceleration, braking and
sliding. The interaction state machine gates movement each frame, including residual
velocity. The lab builds a separate query-only box from the core table bounds for
the Pawn channel. Display meshes keep collision disabled and PhysicsCore retains
all ball contacts. The [walk command](../UnrealProject/Content/Snooker/Maps/README.md#walk-around-the-table)
preserves the lab's default overhead view and requires no map re-save.

## Walking stance (INT-004, 2026-12-16)

The walk pawn reads the existing `IA_Crouch` hold value when the interaction phase
allows stance changes. It checks this before applying movement so a change in
capsule height contributes no vertical velocity. Both poses keep the same feet
position, 32 cm radius and eye point 12.5 cm below the capsule top. The standing
capsule must fit before the pawn rises. Rechecking the held value each tick lets
the player stand after clearing a low obstacle or regaining stance control.
The first-person camera uses the pawn's eye position, keeping it inside the capsule.

## Observation targets (INT-005, 2026-12-16)

The walking camera follows a weak reference to a visible lab mesh. It reads the
displayed world position after movement and stance changes, including when the
lab shows a recorded frame. The lab distinguishes straight cushions from pocket
transitions and identifies the cue ball using the same ID as its display color.
Only a valid selection enters Observe. Losing the mesh releases the lock without
advancing another interaction phase. Target selection and tracking need no access
to the physics service. See the [lab controls](../UnrealProject/Content/Snooker/Maps/README.md#lock-the-walking-camera).

## Stance candidates (INT-006, 2026-12-16)

[Generate](../UnrealProject/Source/SnookerGame/Public/SnookerStanceCalculator.h)
reads the live lab snapshot through the world subsystem. The cue ball (ID 1)
anchors the horizontal shot ray. The caller supplies the forward direction in
world space. Each result gives the feet in world centimetres and the facing
rotation. A potted or missing cue ball and a vertical or zero direction yield
no candidates. The query leaves the pawn, camera and physics service unchanged.

On the [lab walking plane](#free-walking-int-003-2026-12-16), extend the ray
backwards to the table bounds expanded by the pawn radius plus 6 cm. Sample
there and another 20 and 40 cm back, nearest first. These spacings are gameplay
choices. A standing capsule must fit and have a clear route from the player,
directly or via the four expanded corners. Check each segment against the Pawn
collision channel and the projected radii of all unpotted balls. This bounded
search may omit longer detours around unrelated obstacles. INT-007 owns pose,
cue, arm and bridge-hand constraints.

## Stance reachability (INT-007, 2026-12-16)

[CheckReachability](../UnrealProject/Source/SnookerGame/Public/SnookerStanceCalculator.h)
shares the live snapshot and walking checks with INT-006. It tries candidates
nearest first. Only a successful query supplies a candidate. If none pass, the
nearest candidate's first failed constraint explains the rejection. Missing
scene data, a missing cue ball, invalid direction and no walking route have
separate reasons. The caller must leave the pawn in place on failure.

Use a fixed right-handed setup on the lab's horizontal shot line until CHA-004
solves a skeletal pose. The standard 145 cm cue rises 6 cm per metre toward
the butt. Measure the bridge and grip 25 and 116 cm from the ball centre.
Require a 5 cm palm radius on the cloth clear of pocket mouths, a bridge
height of 3–6 cm and a grip between 35 cm behind and 65 cm ahead of the hips.
Place shoulder centres 54 cm forward, 112 cm high and 16 cm to either side.
Both hands must be within 76 cm of their respective shoulders. These values
are gameplay assumptions for the lab pawn. Other cues, handedness, rail
bridges and alternate elevations may need different constraints.

Use the lab's oriented mesh bounds for rails and jaws, live unpotted ball
spheres for clearance and Pawn-channel queries for other blockers. The walk
box extends above the cloth and would reject legal bridges, so exclude it
only during upper-body and cue checks. Straight arm segments and expanded
rail boxes can conservatively reject some feasible poses. No query applies
a transform, initiates a shot or changes the physics snapshot.

## Cue aiming (INT-008, 2026-12-16)

[USnookerCueAimComponent](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
stores one centre-ball draft. `ShotInput.CueDirection` is the unit direction from
butt to tip in the core's table frame. Convert this polar vector to UE by flipping
Y, then apply only the table rotation. Convert the ball centre from metres to
centimetres before applying the rigid table placement. The collision-free cylinder
uses the profile length and tip diameter. Its positive Z end touches the ball.

Call `BeginAim` with a DAT-006 asset, a snapshot ball and the table transform.
The initial direction is table +X. Call `UpdateFromPlayer` once after local input
processing with the player's INT-001 state machine. Aiming and PracticeStroke
allow edits. Right-button mouse motion contributes 0.25 degrees per raw axis
unit so camera smoothing cannot alter the aim. The right stick contributes
90 degrees per second at full deflection.
Positive X turns toward UE table +Y. Positive Y raises the butt, limited to
0–89 degrees to retain a horizontal heading. These are the default coarse rates.

`GetDraft` supplies read-only input for later shot preparation. The caller ends
the preview with `EndAim` and starts another when the table or ball moves.
This component owns no phase transitions, shot submission or simulation state.

## Aim sensitivity (INT-009, 2026-12-16)

Hold Left Shift or the left shoulder button to fine-tune the aim while dragging
with the right mouse button or moving the right stick. Both modifiers select
the same mode. Releasing them keeps the refined direction. The next coarse
movement starts from that direction and sets a new centre.

The [component](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
stores the coarse centre and fine offset as UE table-local angles. Fine motion
updates only the offset after yaw wrapping and pitch clamping. Read the centre
with `GetCoarseAngles()` during a preview. The cue mesh still follows the
combined direction in `ShotInput`. Starting another preview clears both angles.

Call `SetInputConfig` on each player's component to change future samples.
`MouseDegreesPerUnit` and `StickDegreesPerSecond` must be finite and positive.
`FineScale` multiplies both rates and must be strictly between 0 and 1.
The default 0.1 gives 0.025 degrees per mouse unit and 9 degrees per second
at full stick deflection. An invalid configuration returns false and leaves
the previous settings intact. Settings last for the component's lifetime.

## Cue ball strike point (INT-010, 2026-12-16)

Create [SSnookerStrikePoint](../UnrealProject/Source/SnookerGame/Public/SSnookerStrikePoint.h)
with `SNew(SSnookerStrikePoint).Aim(Aim).Interaction(State)`. The caller owns
the [aim component](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
and the shared player state machine. The widget holds weak references. During
a preview, a left click selects a point when the player has Spin permission
(SpinSelect or PracticeStroke). The caller controls the phase and UI placement.

The disc shows the near hemisphere looking along the cue. Its radius is half
the shorter widget dimension. The centre is zero, right and up are positive.
The marker and cue share the selection. Re-aiming rotates this selection
with the cue, keeping the right axis parallel to the table. Ending a preview
clears the selection.

In the table frame, `ShotInput.StrikePointOnBall` is the transverse vector
in ball radii. `CueTipOffsetMeters` is the same vector scaled by the physical
radius. Transform both with the usual UE-to-core Y reflection. For the mesh,
subtract the remaining sphere depth along the cue direction from the planar
point. The full disc is available for preview. A draft near the rim may exceed
the cue profile's limits. See [strike validation](#strike-validation-int-011-2026-12-16).
The widget never submits a shot.

## Strike validation (INT-011, 2026-12-16)

[CueProfile::MaxTipOffsetMeters](../PhysicsCore/src/Shot/CueProfile.cpp) supplies
the inclusive reach limit for both the guide ring and core input checks. It is
the smaller of the configured offset ratio times the ball radius and the ball
radius minus the tip radius. The outer 10% of positive reach shows a miscue
warning. This UI heuristic has no effect on the simulation or the legal limit.

The [widget](../UnrealProject/Source/SnookerGame/Public/SSnookerStrikePoint.h)
shows an out-of-reach selection at the requested point so players can correct it.
Pass `.TrainingMode(true)` to distinguish the cue offset limit from insufficient
tip clearance. Training and match mode share the same release check.

Treat `GetDraft()` as preview data. Use
[`TryReleaseShot(State)`](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
after a [pullback release](#pullback-input-int-013-2026-12-16). It checks the current draft against the ball and cue
captured by `BeginAim` using `ShotInput::ValidateFor`. Failure returns an empty
optional and leaves the interaction unchanged. A valid release advances
`PracticeStroke` to `CommitShot` and returns a validated input copy. INT-015
owns the full shot submission through `ISnookerPhysicsService`.

## Practice stroke (INT-012, 2026-12-16)

Call [`UpdatePracticeStroke(State, DeltaSeconds)`](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
once per preview frame after aim and strike point input, even when the player
does not move the controls. Call it on the exit frame as well. Only
`PracticeStroke` grants the Stroke adjustment. Leaving it restores the current
contact pose. `EndAim` clears the phase and hides the cue.

The selected point on the near hemisphere defines zero gap. The mesh moves
back along its own axis with a one-second cosine cycle, from 0.5 cm to 10.5 cm
behind that point and back. These preview defaults leave clearance at the
forward end. Each update measures from the current rest pose to avoid drift.
Changing aim or point preserves the phase. `GetPracticeGapCm()` is visual only.
Practice never sets shot power, releases a shot or calls physics or rules.

## Pullback input (INT-013, 2026-12-16)

Call [`UpdateFromPlayer`](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
once after local input processing, including on cancellation. It samples aim
and pullback. A caller that already has the button and axis samples can call
`UpdatePullback` directly for pullback. Use only one path per frame.

In `PracticeStroke`, hold the left mouse button and drag toward negative Y
to increase `ShotInput.PullbackDistanceMeters` by 1 mm per raw unit. Positive
Y reduces it. Clamp every step between zero and the active DAT-006 profile's
`MaxPullbackMeters`. The right trigger maps absolute travel to a fraction of
that limit, capped at full travel. Values up to 0.05 count as released.
Mouse takes priority while held. A stationary mouse remains held.

`GetPullbackState()` changes from `Idle` to `Held` on either input. When both
are up it becomes `Released` and retains the last held distance, including
any reduction as the trigger eased back. A new drag starts from zero.
Cancellation clears the input when sampled outside practice, and `EndAim`
discards it. After sampling, the [submission entry point](#shot-submission-int-015-2026-12-16)
calls `TryReleaseShot` to validate the draft and enter `CommitShot`. Input
sampling alone never advances the player state or calls the physics service.

## Forward stroke sampling (INT-014, 2026-12-16)

Pass the interval in seconds to `UpdatePullback` or use `UpdateFromPlayer`
once per frame. The first held sample starts the clock at zero. The first
sample with both controls released freezes `ShotInput.InputTimeSeconds` at
the elapsed time since that press, including the release interval. Invalid
samples are ignored. A new press or cancellation clears the stroke.

For consecutive held samples on the same device, divide the decrease in
bounded pullback by the frame interval and cap the speed at the cue limit.
The first decrease starts the forward stroke. Include later stationary
intervals in its duration. A renewed pull or change of device clears that
motion history while keeping the press time. Button-up preserves the last
held distance and adds no travel. With no measured forward step the speed
is zero, which PhysicsCore treats as a no-op.

`GetStrokeSmoothness()` reports the time-weighted mean speed divided by
the peak, or zero without motion. At release the peak times this ratio
gives `ShotInput.ForwardSpeedMetersPerSecond`. A slow interval or a pause
reduces the contribution of a brief peak. This leaves the serialized input
layout and core impulse calculation unchanged. The Editor test calls the
exported core solver on a private ball copy. Service submission belongs
to INT-015.

## Shot submission (INT-015, 2026-12-16)

After sampling a release, call
[`TryCommitShot(State, ShotId, Match, Error, Opening)`](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
once on the player's aim component. Pass the same interaction state used for
sampling. The method runs `TryReleaseShot` internally. Calling it separately
would consume the only legal release transition.

In `CommitShot`, capture the validated input, shot ID and read-only match
state by value. A newly configured world requires a `BeforeShot` opening
snapshot from the caller. Once initialized, the world service supplies
the complete `AfterShot` snapshot. As in `ContinueFrame`, set only the
copy's phase to `BeforeShot`, retaining the clock, event cursor, balls
and pocket states. Never fall back to the opening while a shot is running.

The world subsystem owns `ISnookerPhysicsService::BeginShot`. Its synchronous
event callbacks run while the release transition is already consumed.
Acceptance returns the captured inputs to the caller and moves the player
to `Simulating`. A preparation or service error after release returns no
shot and leaves the player in `CommitShot` with the error for the caller.
Repeated calls cannot resubmit. Recovery and rule evaluation remain outside
this entry point.

## Settled shot review (INT-016, 2026-12-17)

The [aim component](../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)
retains the accepted input, initial snapshot and match by value. Use that component
and the same player state through recovery. Each successful world `BeginShot` gets
a distinct token. Reconfiguration invalidates it. A shot ID in the log, the event
cursor and even identical inputs cannot identify a replacement simulation.

The caller drives `TryStep` and polls `PollShotReview(State, Definitions, Review, Error)`
after each step. A rejected frame time can be corrected on the next step.
The poll observes the separate fault channel first, then whole-table settlement
and the `AfterShot` snapshot. Only the terminal poll copies the ordered events
and configured parameters. Supply explicit frame ball definitions.
[RulesCore](../RulesCore/src/ShotReview.cpp) validates the complete record through
`BuildShotRuleInput` and returns its typed score, foul, final-color or Free Ball
result. The caller owns subsequent match decisions. UE never writes the match.

- `Running` keeps the input lock. `Inactive` means this player has no matching
  pending shot. Neither status publishes a result.
- `Ready` publishes once and clears the cue draft. In `ShotReview`, look at the
  result and use `DismissReview` to return to `FreeWalk`.
- `Failed` preserves the previous output. Correct metadata and poll the settled
  record again, or call `TryRecoverShot` to discard the pending review. The same
  recovery action clears a rejected submission after `TryCommitShot` returns.
  Recovery restores observation only. It cannot restart physics or replay input.
  A fault remains latched until the owner explicitly reconfigures the service
  and supplies a valid opening for a fresh stroke.

## Free observation camera (PRE-001, 2026-12-17)

In FreeWalk and Observe the [walk pawn](../UnrealProject/Source/SnookerGame/Private/SnookerWalkPawn.cpp)
resolves the eye and the existing target lock after movement. Free mouse look has
unlimited yaw and pitch from −75° to +25°. The same pitch goes back to the controller
to prevent a dead zone when reversing input at a limit. Target tracking uses the
exact eye-to-mesh direction. The [lab shortcut](../UnrealProject/Content/Snooker/Maps/README.md#switch-the-walking-view)
selects eye height or a point 150 cm back on this ray. Both views share a heading.

A 10 cm sphere sweeps from the eye on the Camera channel. A hit shortens the
distance immediately with 1 cm clearance. Unobstructed travel runs at 500 cm/s.
The near plane is 5 cm from the camera. The lab's existing query box blocks
Camera and Pawn. The local controller excludes its own walk pawn from rendering
while it is the view target, keeping the sight line through the head clear.
No camera input changes the table simulation or requires a map re-save.

## Approach camera (PRE-002, 2026-12-17)

The [observation component](../UnrealProject/Source/SnookerGame/Private/SnookerObservationComponent.cpp)
uses the locked object ball and the visible cue ball once the lab stops advancing.
It gives [INT-006](#stance-candidates-int-006-2026-12-16) the displayed ball bounds
so even a selected lab sample supplies a consistent shot line. The first candidate
sets the heading and distance. The lens sits 35 cm forward of the feet along that
line, clamped to 60–100 cm behind the cue ball and 30 cm above its center.

The path starts from the player camera's last rendered pose. It interpolates
radius and height around the midpoint of the two balls and takes the shorter
yaw arc. The viewing direction shifts from the object lock to the angular
bisector of the two balls. A smoothstep over 0.65–1.6 seconds eases both ends.
Before entering Approach, check camera clearance, lines of sight and framing.
Cancel retraces the path to Observe. Arrival leaves stance confirmation to the
interaction layer. The [lab controls](../UnrealProject/Content/Snooker/Maps/README.md#approach-the-shot)
do not relocate the pawn, instantiate a cue or submit a shot.

## Fault channel

Faults are not `PhysicsEventKind` values. A physical failure latches `PhysicsRunState::Faulted` and is exposed through `PhysicsFault`, `GetFault()` and the standalone fault-package format.

## World-scoped UE interface (COR-007, 2026-12-01)

Use one engine-created `USnookerPhysicsSubsystem` per Game/PIE/GamePreview world. Ball/table
SceneComponents are presentation bindings with weak world references, no solver state and no
simulation tick. The Subsystem will exclusively own the real core service in future backend
integration. Until then, native shot/step/snapshot operations explicitly fail without modifying outputs;
adapter unavailability is separate from physical run state and faults.

Native subscriptions carry the original const core event/fault payloads through separate private
delegates, with explicit Add/Remove handles and teardown cleanup. Do not expose a mutable delegate
for external broadcasting: this installation's UE5.8 `DECLARE_EVENT` macro does not restrict
`Broadcast`. Real service forwarding remains future backend work; parity tests remain COR-010.
See [the public interface contract](UE_INTEGRATION.md#cor-007-public-interface).

## UE type conversion ownership (COR-008, 2026-12-01)

Keep checked, stateless native math conversion in `SnookerPhysicsUE`, referencing the original
core math headers. Table-local mapping follows FND-005's reflection `M=diag(1,-1,1)`:
positions/linear velocity use `100*M`, polar directions use `M`, axial angular velocity uses
`det(M)*M`, and quaternion rotation uses `M*R*M`. Scale stays dimensionless. World placement
is a separate presentation transform. Conversion never edits simulation or rules state.

Reject nonfinite inputs/results and nonunit quaternions using the existing core norm contract;
preserve outputs on failure and return an explicit adapter result. Do not clamp, silently
normalize or classify conversion errors as physical faults. Keep native conversion separate
from future Blueprint/service integration. See [the conversion contract](UE_INTEGRATION.md#cor-008-type-conversion-boundary).

## Original core source compilation in UE (COR-009, 2026-12-01)

Use UE5.8.4 UBT's `ConditionalAddModuleDirectory` to discover `PhysicsCore/src` and
`RulesCore/src` directly. Keep the repository source authoritative: no copied core files,
generated include wrappers or prebuilt core libraries. The UE module compiles the C++17-compatible
source in UE's required C++20 mode, without PCH/unity contamination. Use precise floating-point
semantics, no RTTI, and consistent exception/dynamic-release-CRT/STL settings across the Core DLL
and adapter. Restrict the optional standalone-empty export macro to the current DebugOptions DLL
boundary. Do not add a simulation backend or broaden symbol exports before that work is authorized.

The user narrowed COR-009 to compilation and linkage. Earlier COR-007 notes assigning backend
ownership and event/fault forwarding to COR-009 are superseded for this slice; those contracts
remain required future work. COR-010 still owns UE/CLI result comparison and is not started here.
See [the compilation contract](UE_INTEGRATION.md#cor-009-shared-source-compilation).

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

## Real UE/CLI comparison boundary (COR-010, 2026-12-01)

COR-010 authorizes the real Subsystem backend needed for comparison. Keep ownership in the
world Subsystem, create via the original factory and forward native values without solver
or rules edits. Export only the factory and serialization/config validation methods needed
by the DLL transport and tests, using the existing UE-independent compiler visibility macro.

The versioned parity-v1 record is the complete comparison transport, including intermediate
events, all snapshot/pocket fields and the separate fault channel, with zero tolerance.
Add the previously missing pre-response normal relative speed as a read-only event diagnostic;
retain legacy event/PhysicsShotRecord-v2 bytes, which omit it. Do not infer the diagnostic
from post-response state or conflate unavailable/rejected operations with physical faults.
The existing ShotInput has no schema token; label its layout honestly inside parity-v1
rather than inventing a new historical version. See [the boundary](UE_INTEGRATION.md#cor-010-real-service-and-cli-parity).
