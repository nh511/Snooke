# UE Plugin Public Interface and Integration Boundary

FND-002 is accepted on UE 5.8.4 CL 58902052 (2026-11-30): official association `5.8`, project generation and Editor Win64 Development/DebugGame builds all exit 0; real GUI/four Snooker DLLs/EnhancedInput verified; independent Debug/Release 94/94 and English-culture engine startup smoke 429/429. The plugin now also supplies logging/debug presentation and the COR-007 public class skeletons described below; packaging and shared simulation integration remain pending. See `docs/evidence/fnd002-20261130.md`, including the engine's Chinese-localization smoke-test limitation.

FND-003 adds actual saved Material/StaticMesh/World examples with an authored OBJ import source and eight-folder naming contract. UE5.8.4 commandlet reload and real editor API checks passed, including 50 cm geometry and map references; resource-layout CTest 1/1 and core Debug/Release 94/94. Map_FoundationExample is a directory fixture; Map_PhysicsLab and gameplay resources remain future tasks. See `docs/UE_RESOURCE_LAYOUT.md` and `docs/evidence/fnd003-20261130.md`.

Both targets pin the actual UE 5.8 `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` to match the installed editor's shared build environment. The SnookerPhysicsCore UE module shell uses C++20 because UE5.8's UBT explicitly rejects C++17 modules; the independent PhysicsCore/RulesCore/AICore and their CMake targets remain C++17 and contain no Unreal headers. COR-009 must preserve that C++17 source compatibility while compiling the same repository sources in the UE module's required language mode. No source copies or precompiled core libraries were introduced.

Dependencies: SnookerGame -> SnookerPhysicsUE -> SnookerPhysicsCore -> shared PhysicsCore/RulesCore source. SnookerEditor is Editor-only and may depend on UnrealEd; no runtime or standalone core target depends on it. The empty plugin core module is only a UE module startup hook; it is NOT the actual standalone core compiled into UE yet.

## COR-007 public interface

Public headers live in `UnrealProject/Plugins/SnookerPhysics/Source/SnookerPhysicsUE/Public/`:
`SnookerPhysicsSubsystem.h`, `SnookerBallComponent.h`, `SnookerTableComponent.h`.
The native API includes the original `Snooker/Service/ISnookerPhysicsService.h`; no core
header or implementation is copied into the Plugin.

| Class | Lifetime and ownership | Allowed calls |
|---|---|---|
| `USnookerPhysicsSubsystem` | Engine-created `UWorldSubsystem`, one per Game/PIE/GamePreview world; excluded from Editor/EditorPreview worlds | Availability, native shot/step/snapshot boundary, event/fault subscriptions |
| `USnookerBallComponent` | Actor-owned `USceneComponent`; editable `uint32 BallId` is a presentation binding, not ball state | Read identity and registered world's Subsystem |
| `USnookerTableComponent` | Actor-owned `USceneComponent`; presentation anchor | Read registered world's Subsystem |

Components cache only a weak Subsystem reference during registration and release it on
unregistration. A getter returns null before registration, after unregistration or after
Subsystem deinitialization. Re-registration resolves the current world again. Neither
component ticks, owns a Chaos body, constructs a service, or writes solver/rules state.
PhysicsCore owns simulation results; RulesCore owns scoring, fouls, turns and rule state.

All native calls and subscription changes run on the game thread. The Subsystem does not
tick or accumulate frame time automatically. COR-009 will construct and exclusively own
the real `ISnookerPhysicsService` here and destroy it before Subsystem teardown; COR-007
intentionally has no backend instance or service injection API.

`GetAvailability()` returns `NotInitialized` before initialization/after teardown, and
`BackendUnavailable` for the initialized skeleton. Adapter availability is separate from
core `PhysicsRunState` and `PhysicsFault`. No `Ready` or simulated success is advertised.
The three native operations are:

- `TryBeginShot(const PhysicsSnapshot&, const ShotInput&, FString& OutError)`;
- `TryStep(Seconds, PhysicsRunState& OutState, FString& OutError)`;
- `TryGetSnapshot(PhysicsSnapshot& OutSnapshot, FString& OutError) const`.

They currently return false and explain the unavailable service. All inputs and output
state/snapshot arguments are preserved. A missing backend does not fabricate `Settled`,
an empty successful snapshot, a shot result, a rules foul or a `PhysicsFault`. The native
core structures retain SI units and double precision. Blueprint currently exposes only
availability and component binding; reflected vectors, wrappers and conversion are COR-008.

`AddPhysicsEventListener` / `RemovePhysicsEventListener` and
`AddPhysicsFaultListener` / `RemovePhysicsFaultListener` use native delegate handles.
An uninitialized Subsystem or an unbound listener returns an invalid handle. Delegate
storage and broadcast are private; subscribers cannot manufacture a forwarded event.
Deinitialization clears both channels. Consumers remove their handles on teardown;
UObject consumers should use weak `CreateUObject` bindings rather than raw pointers.

The forwarding contract for COR-009 is synchronous borrowed `const PhysicsEvent&`
payloads in core `Sequence` order, exactly once for each newly emitted event, with no
replay on subscribe. Callback references must not be retained; copy values if needed.
Callbacks must not re-enter shot/step operations. `PhysicsFault` is a separate borrowed
`const PhysicsFault&` notification on a newly latched physical fault, never a synthetic
`Fault` event. Preserve the core's last completed step/events on fault; expose neither
adapter unavailability nor rejected input as a physical fault. The current skeleton
broadcasts neither channel. Real forwarding, reset/deduplication and reentrancy enforcement
must be implemented and tested with the real backend in COR-009.

## Direct downstream contracts

COR-008: implement FVector/FQuat/FTransform wrappers following PhysicsCore/include/Snooker/Math/SnookerCoordinateConvention.md; test handedness, units, polar/axial vectors and round trips in engine.

COR-009: compile the SAME PhysicsCore/RulesCore sources into the plugin without source copies or precompiled static libraries. Determine UE exception/RTTI and STL/runtime requirements and disable unity compilation if conflicting anonymous namespaces are combined. This integration is intentionally not predeclared as working by this module skeleton.

COR-010: read the same versioned config and shot input, compare CLI/UE events and final state. No UE import or result parity has yet been validated.

FND-002's required generation, two builds, editor opening, module and EnhancedInput checks have passed using the actual installed 5.8.4 scripts. New machines must repeat them; generated binaries/solutions, local service credentials and user settings are not portable acceptance evidence. `Config/DefaultInput.ini` keeps only shared EnhancedInput class defaults; the Win64 skeleton disables AndroidFileServer to avoid generating local development service credentials in project defaults.
