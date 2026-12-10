#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include <Snooker/Service/ISnookerPhysicsService.h>
#include "SnookerLabTrajectoryComponent.generated.h"

class ULineBatchComponent;
class USnookerPhysicsSubsystem;
class UTextRenderComponent;

enum class ESnookerLabView : uint8 { Off, World, Top, Timeline };

/** One lab shot, sampled from the snapshots presented by the world service. */
UCLASS(Transient)
class USnookerLabTrajectoryComponent final : public UActorComponent
{
    GENERATED_BODY()

public:
    void RecordFrame(const Snooker::PhysicsSnapshot& Snapshot, const USnookerPhysicsSubsystem& Physics, bool bNewShot);
    bool SetView(ESnookerLabView NewView);
    bool SelectFrame(int32 Index);
    ESnookerLabView GetView() const { return View; }
    int32 GetFrameCount() const { return static_cast<int32>(Frames.size()); }
    int32 GetSelectedIndex() const { return Cursor == INDEX_NONE ? GetFrameCount() - 1 : Cursor; }
    const Snooker::PhysicsSnapshot* GetSelectedSnapshot() const;

private:
    void Redraw();
    void DrawTimeline(const FTransform& Table, const Snooker::PhysicsSnapshot& Selected);

    ESnookerLabView View = ESnookerLabView::Off;
    int32 Cursor = INDEX_NONE; // Follow the latest frame until an explicit seek.
    std::vector<Snooker::PhysicsSnapshot> Frames;
    std::vector<Snooker::PhysicsEvent> Events;
    FTransform OverheadTransform;
    float OverheadFOV = 0;
    UPROPERTY(Transient) TObjectPtr<ULineBatchComponent> Lines;
    UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> Label;
};
