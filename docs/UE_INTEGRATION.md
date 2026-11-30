# UE Skeleton and Integration Boundary

FND-002 is accepted on UE 5.8.4 CL 58902052 (2026-11-30): official association `5.8`, project generation and Editor Win64 Development/DebugGame builds all exit 0; real GUI/four Snooker DLLs/EnhancedInput verified; independent Debug/Release 94/94 and English-culture engine startup smoke 429/429. The plugin still provides module descriptors/startup rules only; packaging and shared physical core integration remain pending. See `docs/evidence/fnd002-20261130.md`, including the engine's Chinese-localization smoke-test limitation.

FND-003 adds actual saved Material/StaticMesh/World examples with an authored OBJ import source and eight-folder naming contract. UE5.8.4 commandlet reload and real editor API checks passed, including 50 cm geometry and map references; resource-layout CTest 1/1 and core Debug/Release 94/94. Map_FoundationExample is a directory fixture; Map_PhysicsLab and gameplay resources remain future tasks. See `docs/UE_RESOURCE_LAYOUT.md` and `docs/evidence/fnd003-20261130.md`.

Both targets pin the actual UE 5.8 `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` to match the installed editor's shared build environment. The SnookerPhysicsCore UE module shell uses C++20 because UE5.8's UBT explicitly rejects C++17 modules; the independent PhysicsCore/RulesCore/AICore and their CMake targets remain C++17 and contain no Unreal headers. COR-009 must preserve that C++17 source compatibility while compiling the same repository sources in the UE module's required language mode. No source copies or precompiled core libraries were introduced.

Dependencies: SnookerGame -> SnookerPhysicsUE -> SnookerPhysicsCore -> shared PhysicsCore/RulesCore source. SnookerEditor is Editor-only and may depend on UnrealEd; no runtime or standalone core target depends on it. The empty plugin core module is only a UE module startup hook; it is NOT the actual standalone core compiled into UE yet.

COR-007: design USnookerPhysicsSubsystem as owner of simulation calls and event forwarding; USnookerBallComponent and USnookerTableComponent present/query state. No actor writes solver state directly. No class skeletons or functioning service are claimed here.

COR-008: implement FVector/FQuat/FTransform wrappers following PhysicsCore/include/Snooker/Math/SnookerCoordinateConvention.md; test handedness, units, polar/axial vectors and round trips in engine.

COR-009: compile the SAME PhysicsCore/RulesCore sources into the plugin without source copies or precompiled static libraries. Determine UE exception/RTTI and STL/runtime requirements and disable unity compilation if conflicting anonymous namespaces are combined. This integration is intentionally not predeclared as working by this module skeleton.

COR-010: read the same versioned config and shot input, compare CLI/UE events and final state. No UE import or result parity has yet been validated.

FND-002's required generation, two builds, editor opening, module and EnhancedInput checks have passed using the actual installed 5.8.4 scripts. New machines must repeat them; generated binaries/solutions, local service credentials and user settings are not portable acceptance evidence. `Config/DefaultInput.ini` keeps only shared EnhancedInput class defaults; the Win64 skeleton disables AndroidFileServer to avoid generating local development service credentials in project defaults.
