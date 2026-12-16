#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include <Snooker/Shot/ShotInput.h>
#include "SnookerCueAimComponent.generated.h"

class APlayerController;
class FSnookerPlayerStateMachine;
class UCueProfileAsset;

/** Collision-free cue preview. The cylinder's local +Z runs from butt to tip. */
UCLASS()
class SNOOKERGAME_API USnookerCueAimComponent : public UStaticMeshComponent
{
    GENERATED_BODY()

public:
    USnookerCueAimComponent();

    // Start a centre-ball draft along table +X. Reconfigure after the ball or table moves.
    bool BeginAim(const UCueProfileAsset& Asset, const Snooker::BallState& CueBall,
        const FTransform& TableToWorld, FString& Error);
    void EndAim();

    // Call once per player frame after input processing. Never submits the draft.
    bool UpdateFromPlayer(const APlayerController& Player, const FSnookerPlayerStateMachine& Interaction,
        double DeltaSeconds);
    const Snooker::ShotInput* GetDraft() const { return Draft.IsSet() ? &Draft.GetValue() : nullptr; }

private:
    void PlaceCue();

    TOptional<Snooker::ShotInput> Draft;
    FQuat TableRotation = FQuat::Identity;
    FVector BallCenter = FVector::ZeroVector;
    double RadiusCm = 0;
    double LengthCm = 0;
};
