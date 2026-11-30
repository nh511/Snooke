#pragma once

#include "CoreMinimal.h"
#include <Snooker/Validation/DebugOptions.h>

class ULineBatchComponent;
class UTextRenderComponent;
class UWorld;

namespace SnookerUE
{
// Presentation-only, immutable input. Positions are UE centimeters, directions are UE unit vectors.
// This is not a physics service or a writable ball/rules-state adapter.
struct FDebugTrajectorySegment { FVector Start; FVector End; };
struct FDebugContact { FVector Point; FVector Normal; };
struct FDebugSleepingMarker { FVector Position; float Radius = 2.625f; bool bSleeping = false; };
struct FDebugFrame
{
    TArray<FDebugTrajectorySegment> Trajectory;
    TArray<FDebugContact> Contacts;
    TArray<FDebugSleepingMarker> Sleeping;
    uint64 PhysicsStep = 0;
    FVector StepLabelPosition = FVector(0, 0, 20);
};

SNOOKERPHYSICSUE_API bool IsDebugAvailable();
SNOOKERPHYSICSUE_API void StartupDebug();
SNOOKERPHYSICSUE_API void ShutdownDebug();
SNOOKERPHYSICSUE_API Snooker::DebugOptions GetDebugOptions();
// Loads [Snooker.Debug] Options, then each --debug= argument in order, using the core parser.
// Invalid input changes neither the effective options nor any existing drawing.
SNOOKERPHYSICSUE_API bool LoadDebugConfiguration(const FString& Filename, const TCHAR* CommandLine, FString& Error);
SNOOKERPHYSICSUE_API FString DebugConfigurationFilename();
// Reads existing snooker_simulate debug.json / viewer.json / trajectory.csv. No simulation is run.
SNOOKERPHYSICSUE_API bool LoadDebugExportDirectory(const FString& Directory, FDebugFrame& Frame,
    Snooker::DebugOptions& Options, FString& Error);
SNOOKERPHYSICSUE_API void DrawDebugFrame(UWorld* World, const FDebugFrame& Frame);
SNOOKERPHYSICSUE_API void ClearDebugDrawing(UWorld* World);
// Actual registered components, also available for Editor automation inspection.
SNOOKERPHYSICSUE_API const ULineBatchComponent* GetDebugLineBatch(UWorld* World);
SNOOKERPHYSICSUE_API const UTextRenderComponent* GetDebugStepText(UWorld* World);
}
