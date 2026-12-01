# UE Plugin Public Interface and Integration Boundary

FND-002 is accepted on UE 5.8.4 CL 58902052 (2026-11-30): official association `5.8`, project generation and Editor Win64 Development/DebugGame builds all exit 0; real GUI/four Snooker DLLs/EnhancedInput verified; independent Debug/Release 94/94 and English-culture engine startup smoke 429/429. The plugin now also supplies logging/debug presentation and the COR-007 public class skeletons described below; packaging remains pending; COR-010 supplies the native service integration described below. See `docs/evidence/fnd002-20261130.md`, including the engine's Chinese-localization smoke-test limitation.

FND-003 adds actual saved Material/StaticMesh/World examples with an authored OBJ import source and eight-folder naming contract. UE5.8.4 commandlet reload and real editor API checks passed, including 50 cm geometry and map references; resource-layout CTest 1/1 and core Debug/Release 94/94. Map_FoundationExample is a directory fixture; Map_PhysicsLab and gameplay resources remain future tasks. See `docs/UE_RESOURCE_LAYOUT.md` and `docs/evidence/fnd003-20261130.md`.

Both targets pin the actual UE 5.8 `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` to match the installed editor's shared build environment. The SnookerPhysicsCore UE module compiles in C++20 because UE5.8's UBT explicitly rejects C++17 modules; the independent PhysicsCore/RulesCore/AICore and their CMake targets remain C++17 and contain no Unreal headers. COR-009 preserves that C++17 source compatibility while compiling the same repository sources in the UE module's required language mode. No source copies or precompiled core libraries were introduced.

Dependencies: SnookerGame -> SnookerPhysicsUE -> SnookerPhysicsCore -> shared PhysicsCore/RulesCore source. SnookerEditor is Editor-only and may depend on UnrealEd; no runtime or standalone core target depends on it. COR-009 registers the original core source directories with UBT as described below; service integration is described in COR-010 below.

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

The original COR-007 skeleton contract is recorded below; COR-010 supersedes the absent-backend behavior after explicit configuration. All native calls and subscription changes run on the game thread. The Subsystem does not
tick or accumulate frame time automatically. Future backend integration must construct and
exclusively own the real `ISnookerPhysicsService` here and destroy it before Subsystem teardown.
COR-009 is limited to shared-source compilation; it preserves COR-007's absent backend and
does not add a service injection API.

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
availability and component binding. Native math conversion is provided by COR-008 below;
no additional Blueprint API is introduced.

`AddPhysicsEventListener` / `RemovePhysicsEventListener` and
`AddPhysicsFaultListener` / `RemovePhysicsFaultListener` use native delegate handles.
An uninitialized Subsystem or an unbound listener returns an invalid handle. Delegate
storage and broadcast are private; subscribers cannot manufacture a forwarded event.
Deinitialization clears both channels. Consumers remove their handles on teardown;
UObject consumers should use weak `CreateUObject` bindings rather than raw pointers.

The future backend forwarding contract is synchronous borrowed `const PhysicsEvent&`
payloads in core `Sequence` order, exactly once for each newly emitted event, with no
replay on subscribe. Callback references must not be retained; copy values if needed.
Callbacks must not re-enter shot/step operations. `PhysicsFault` is a separate borrowed
`const PhysicsFault&` notification on a newly latched physical fault, never a synthetic
`Fault` event. Preserve the core's last completed step/events on fault; expose neither
adapter unavailability nor rejected input as a physical fault. The current skeleton
broadcasts neither channel. Real forwarding, reset/deduplication and reentrancy enforcement
remain future backend work, outside this COR-009 source-compilation slice.

## COR-008 type conversion boundary

The UE module owns `Public/SnookerTypeConversions.h` and `Private/SnookerTypeConversions.cpp`.
`SnookerUE::Conversions` includes the original repository `Snooker/Math/CoreTypes.h` through
the existing public include path. No shared header/source is copied into the Plugin.
COR-008 added no simulation `.cpp`; COR-009 compiles them in the separate Core module.
The three independent cores contain no Unreal types.

These stateless native functions convert caller-owned values and can run on any thread.
They neither read nor change a Subsystem, component, solver, score, rule state or fault channel.
The service protocol remains SI/double. Future presentation/input adapters must explicitly
convert at their boundary; world placement is a separate transform applied after table-local
conversion. A converted centimeter translation must not receive another factor of 100 via
Actor scale. This task adds no Actor, Blueprint, DataAsset or live service integration.

Core is a right-handed table-local basis: origin at table center, +X longitudinal, +Y lateral,
+Z up; angles follow the right-hand rule. The chosen left-handed UE table basis follows
core +X, -Y, +Z. Let `M = diag(1,-1,1)`, with determinant -1:

| Function pair (core / UE) | Forward mapping | Inverse / units |
|---|---|---|
| `CorePositionToUE` / `UEPositionToCore` | `100*M*v` | `M*v/100`; m / cm |
| `CoreLinearVelocityToUE` / `UELinearVelocityToCore` | `100*M*v` | `M*v/100`; m/s / cm/s |
| `CorePolarVectorToUE` / `UEPolarVectorToCore` | `(x,-y,z)` | same; unscaled directions/normals, no normalization |
| `CoreAxialVectorToUE` / `UEAxialVectorToCore` | `det(M)*M*v = (-x,y,-z)` | same; angular velocity stays rad/s |
| `CoreQuaternionToUE` / `UEQuaternionToCore` | `(-x,y,-z,w)` | same; implements `R_UE=M*R_core*M` |
| `CoreTransformToUE` / `UETransformToCore` | translation as position, rotation as quaternion | scale `(sx,sy,sz)` unchanged and dimensionless |

The quaternion mapping follows basis conjugation, rather than copying components. It keeps
`q` and `-q` as supplied. Nonuniform, negative and zero scale follow the core forward-transform
contract; zero scale does not imply an invertible transform. No matrix decomposition or shear
conversion is claimed.

All twelve functions return `EConversionResult`. `Success` is the only success value;
`NonFiniteInput` rejects NaN/Inf, `NonUnitQuaternion` rejects finite quaternions outside
the core `IsUnit()` contract (`abs(norm_squared-1) <= 1e-9`), and `NonFiniteResult` rejects
finite positions/velocities whose centimeter multiplication overflows. Failure preserves the
entire output argument. There is no clamping, silent normalization, exception, log emission,
or invented `PhysicsFault`. UE transforms are checked with `ContainsNaN()` before getters
can diagnose invalid values. Callers must check the result before consuming output.

Real Editor tests and tolerances are listed in [UE_AUTOMATION](UE_AUTOMATION.md#cor-008-type-conversions).
The dependency-free FND-005 numeric helpers remain the source of vector basis/unit rules;
their standalone tests are unchanged.

## COR-009 shared source compilation

`SnookerPhysicsCore.Build.cs` registers the repository's `PhysicsCore/src` and `RulesCore/src`
using UE5.8.4 UBT's `ConditionalAddModuleDirectory`. UBT recursively discovers the original
translation units (33 PhysicsCore + 18 RulesCore, the same list as root `CMakeLists.txt`).
No source wrappers, copied implementation/header files or precompiled core libraries are used.
The UE module shell and its Automation test are the only UE-specific code in this module.

Both original `include` directories are public module include paths. The UE adapter no longer
includes `DebugOptions.cpp`: it uses that single implementation from the Core DLL. The independent
`Snooker/Export.h` defaults `SNOOKER_CORE_API` to empty. For modular targets UBT defines public
`SNOOKER_CORE_SHARED=1` and private `SNOOKER_CORE_BUILD=1`; the header selects native compiler
export/import visibility without UE's `DLLEXPORT` macros. Monolithic and independent builds
keep the annotation empty. At COR-009 acceptance only `DebugOptions` was annotated. COR-010 additionally annotates the factory and required input/output serialization methods, with no Unreal includes.
Other core symbols remain internal to the Core module. COR-009 itself added no backend; COR-010 below adds the service boundary.

| Setting | Constraint / reason |
|---|---|
| Language | UE module C++20, required by UE5.8; unchanged independent CMake C++17 source contract |
| PCH / Unity | `NoPCHs`, `bUseUnity=false`: original TUs have no UE PCH and retain isolated anonymous namespaces |
| RTTI | `bUseRTTI=false`; no core `dynamic_cast`/`typeid` usage |
| Exceptions | Core and UE adapter `bEnableExceptions=true`, preserving STL unwinding and consistent shared STL definitions; explicit core error returns remain unchanged |
| Floating point | Core `FPSemanticsMode.Precise`; no fast-math or relaxed assertions |
| Runtime / STL | Engine-selected MSVC toolchain, dynamic release CRT `/MD`, `_ITERATOR_DEBUG_LEVEL=0` in Development and DebugGame; reject static/debug CRT targets rather than mix STL ABIs |
| Linkage | Original objects enter the Core DLL; generated UE import `.lib` files are ordinary module linkage, not prebuilt PhysicsCore/RulesCore archives |

The existing V7 / Unreal5_8 targets and runtime dependency direction are unchanged. The installed
UE version must be checked from `Build.version`, not inferred from `EngineAssociation`.
`Snooker.Integration.COR009.SharedSourceLinkage` executes non-inline original PhysicsCore parsing
and RulesCore value lookup within the loaded Core DLL, without a shot, solver or rules-state edit.
Compilation/link response-file inspection establishes inclusion of all 51 original objects;
the smoke test alone does not establish complete source coverage or UE/CLI result parity.

## Direct downstream contracts

COR-009 is limited to the source-compilation boundary above. Real service ownership, simulation
and event/fault forwarding remain separate future implementation and acceptance. Existing
Subsystem availability, rejected calls, components and COR-008 conversion behavior are preserved.

COR-010 implements this downstream contract as detailed below; acceptance results are recorded separately in the current evidence and task table.

FND-002's required generation, two builds, editor opening, module and EnhancedInput checks have passed using the actual installed 5.8.4 scripts. New machines must repeat them; generated binaries/solutions, local service credentials and user settings are not portable acceptance evidence. `Config/DefaultInput.ini` keeps only shared EnhancedInput class defaults; the Win64 skeleton disables AndroidFileServer to avoid generating local development service credentials in project defaults.

## COR-010 real service and CLI parity

`USnookerPhysicsSubsystem` exclusively owns a `std::unique_ptr<ISnookerPhysicsService>`.
Native `TryConfigureService(PhysicsBundle, Error)` constructs the original service via its
factory and replaces the previous backend only on success. Availability becomes `Ready`.
No backend is injected; no implicit default parameters, ticking or frame-time accumulation
is added by UE. `BeginShot` must succeed before queries/steps are accepted. Teardown clears
both delegates and destroys the service before `Super::Deinitialize`.

`TryBeginShot`, `TryStep` and `TryGetSnapshot` forward the unchanged native structures.
`TryIsSettled`, `TryGetEvents` and `TryGetFault` expose copied read-only results. Rejected
configuration, input or frame time preserves prior core state and caller outputs except
error text. They do not manufacture a `PhysicsFault`. Physical faults retain the core's
last completed snapshot/events and use the independent fault channel. Synchronous event
notifications preserve payload and order, once per newly emitted event; fault notification
occurs once per newly latched fault. Successful BeginShot/reconfiguration resets the cursors.
Mutation during callbacks is explicitly rejected; subscribers may read and must copy borrowed
payloads they retain. Ball/Table components remain presentation bindings without solver writes.

`tools/parity.cpp` builds the standalone C++17 `snooker_parity` CLI. Its `prepare` operation
writes a canonical bundle, initial snapshot and ShotInput, reloads those exact files, runs
the real standalone service and writes `reference.json`. UE Automation reads the same files
and invokes only the real world Subsystem. Both use one configured fixed step per call and
the same Settled/fault termination condition and frame budget. Neither path uses Chaos.

The shared UE-independent `tools/parity/PhysicsParity.h` serializes transport only. Its
`snooker-parity-v1` ordered field records include canonical inputs, every event field,
complete final snapshot and pocket state, run outcome and separate PhysicsFault fields.
The CLI and UE also compare exact canonical snapshot bytes. The standalone Node comparator
`tools/parity/compare-parity.cjs` uses tolerance **0**, reports the first difference as
`step`, `ball`, `field`, `CLI`, `UE`, and returns 1 for a difference, 2 for malformed input.
No cross-compiler tolerance is enabled. Full build/Automation commands and actual results
belong in [UE_AUTOMATION](UE_AUTOMATION.md) and [COR-010 evidence](evidence/cor010-20261201.md).

PhysicsEvent now additionally exposes `NormalRelativeSpeed`: signed contact-normal relative
velocity before response in m/s (approaching negative), zero for cue/settle notifications.
This is a diagnostic captured from existing response inputs, without changing integration,
impulses or collision scheduling. It is included in parity-v1. Legacy `PhysicsEvent::Serialize`
and `PhysicsShotRecord` v2 keep their original byte format and omit this new diagnostic;
legacy records are not used as complete COR-010 comparison records. No fault event was added.
PhysicsBundle remains its existing bundle-v2 schema, PhysicsSnapshot remains v3, and ShotInput
retains its existing unversioned 14-token layout, explicitly identified by the parity envelope.
