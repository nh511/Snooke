# UE Skeleton and Integration Boundary

FND-002 still provides module descriptors and startup/target rules only. On the new machine (2026-11-30), the official VersionSelector associated the installed UE 5.8.4 CL 58902052 using its Launcher identifier `5.8`. Project generation ran, but target/module discovery reported missing NetFxSDK; full UE C++ builds and editor acceptance remain blocked on its administrator installation. No map, packaging or physics integration is claimed. See `docs/evidence/new-machine-20261130.md`.

Both targets pin the actual UE 5.8 `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` to match the installed editor's shared build environment. The SnookerPhysicsCore UE module shell uses C++20 because UE5.8's UBT explicitly rejects C++17 modules; the independent PhysicsCore/RulesCore/AICore and their CMake targets remain C++17 and contain no Unreal headers. COR-009 must preserve that C++17 source compatibility while compiling the same repository sources in the UE module's required language mode. No source copies or precompiled core libraries were introduced.

Dependencies: SnookerGame -> SnookerPhysicsUE -> SnookerPhysicsCore -> shared PhysicsCore/RulesCore source. SnookerEditor is Editor-only and may depend on UnrealEd; no runtime or standalone core target depends on it. The empty plugin core module is only a UE module startup hook; it is NOT the actual standalone core compiled into UE yet.

COR-007: design USnookerPhysicsSubsystem as owner of simulation calls and event forwarding; USnookerBallComponent and USnookerTableComponent present/query state. No actor writes solver state directly. No class skeletons or functioning service are claimed here.

COR-008: implement FVector/FQuat/FTransform wrappers following PhysicsCore/include/Snooker/Math/SnookerCoordinateConvention.md; test handedness, units, polar/axial vectors and round trips in engine.

COR-009: compile the SAME PhysicsCore/RulesCore sources into the plugin without source copies or precompiled static libraries. Determine UE exception/RTTI and STL/runtime requirements and disable unity compilation if conflicting anonymous namespaces are combined. This integration is intentionally not predeclared as working by this module skeleton.

COR-010: read the same versioned config and shot input, compare CLI/UE events and final state. No UE import or result parity has yet been validated.

Required FND-002 acceptance once UE exists: generate project files, build Editor Development and Editor DebugGame using the selected UE build scripts, and open the actual editor. Capture build commands, exit codes and engine version. Missing engine is a blocker, not a passed test.
