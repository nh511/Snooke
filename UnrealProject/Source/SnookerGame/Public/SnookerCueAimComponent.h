#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include <Snooker/Physics/PhysicsSnapshot.h>
#include <Snooker/Rules/ShotReview.h>
#include <Snooker/Shot/ShotInput.h>
#include "SnookerCueAimComponent.generated.h"

class APlayerController;
class FSnookerPlayerStateMachine;
class UCueProfileAsset;

/** Inputs captured by value for the accepted shot, independent of subsequent simulation. */
struct FSnookerCommittedShot
{
    uint64 ShotId;
    Snooker::ShotInput Input;
    Snooker::PhysicsSnapshot Before;
    Snooker::MatchState MatchBefore;
};

enum class ESnookerPullbackState : uint8 { Idle, Held, Released };
enum class ESnookerReviewStatus : uint8 { Inactive, Running, Ready, Failed };

enum class ESnookerStrikeStatus : uint8
{
    Inactive, Reachable, MiscueRisk, OffsetLimit, TipClearance, InvalidDraft
};

/** Per-player sensitivity. FineScale applies to both axes of either device. */
struct FSnookerAimInputConfig
{
    double MouseDegreesPerUnit = 0.25;
    double StickDegreesPerSecond = 90.0;
    double FineScale = 0.1;
};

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

    // Accept positive finite rates and 0 < FineScale < 1. Changes affect future samples only.
    bool SetInputConfig(const FSnookerAimInputConfig& Config);
    // UE table-local centre, before the fine offset. Valid while a draft exists.
    FRotator GetCoarseAngles() const { return CoarseAngles; }

    // Call once per player frame after input processing. Never submits the draft.
    bool UpdateFromPlayer(const APlayerController& Player, const FSnookerPlayerStateMachine& Interaction,
        double DeltaSeconds);
    // For callers supplying their own samples instead of UpdateFromPlayer. Negative Y pulls back.
    bool UpdatePullback(const FSnookerPlayerStateMachine& Interaction, bool bMouseHeld,
        double MouseDeltaY, double RightTrigger, double DeltaSeconds);
    ESnookerPullbackState GetPullbackState() const { return PullbackState; }
    // Time-weighted mean / peak speed of the forward stroke, zero without movement.
    double GetStrokeSmoothness() const;
    // Cue-facing unit disc, +X right, +Y up. Selection follows subsequent aim changes.
    bool SelectStrikePoint(FVector2D Point, const FSnookerPlayerStateMachine& Interaction);
    FVector2D GetStrikePoint() const { return StrikePoint; }
    // Call after aim/point edits each frame, including the frame leaving PracticeStroke.
    // Only the visible cue moves. Outside practice the tip returns to the selected point.
    bool UpdatePracticeStroke(const FSnookerPlayerStateMachine& Interaction, double DeltaSeconds);
    double GetPracticeGapCm() const;
    double GetReachRadiusRatio() const;
    ESnookerStrikeStatus GetStrikeStatus() const;
    // Preview only. An unreachable selection stays visible so a previous valid point cannot be fired.
    const Snooker::ShotInput* GetDraft() const { return Draft.IsSet() ? &Draft.GetValue() : nullptr; }
    // Low-level validation and transition only. Use TryCommitShot for gameplay.
    TOptional<Snooker::ShotInput> TryReleaseShot(FSnookerPlayerStateMachine& Interaction, uint64 ShotId = 0) const;
    // Call instead of TryReleaseShot after sampling. Opening is required only before the
    // world's first shot. A rejected service call stays locked in CommitShot.
    TOptional<FSnookerCommittedShot> TryCommitShot(FSnookerPlayerStateMachine& Interaction,
        uint64 ShotId, const Snooker::MatchState& Match, FString& Error,
        const Snooker::PhysicsSnapshot* Opening = nullptr);

    // Poll after the world service step. Only Ready publishes a result, once per shot.
    // On Failed, correct the definitions and poll again or recover without scoring.
    ESnookerReviewStatus PollShotReview(FSnookerPlayerStateMachine& Interaction,
        const std::vector<Snooker::BallDefinition>& Definitions, Snooker::ShotReview& Review, FString& Error);
    // Only after a rejected submission or terminal review error. Never resets the service.
    bool TryRecoverShot(FSnookerPlayerStateMachine& Interaction);

private:
    void PlaceCue();
    void ClearPendingShot(FSnookerPlayerStateMachine& Interaction);
    TOptional<FSnookerCommittedShot> PendingShot;
    FGuid PendingToken;
    bool bReviewFailed = false;

    struct FStrokeSamples
    {
        bool bMouse = false;
        double HeldSeconds = 0;
        double ForwardSeconds = 0;
        double ForwardMeters = 0;
        double PeakSpeed = 0;
    };
    FStrokeSamples Stroke;

    TOptional<Snooker::ShotInput> Draft;
    ESnookerPullbackState PullbackState = ESnookerPullbackState::Idle;
    Snooker::CueProfile ActiveCue;
    Snooker::BallState ActiveBall;
    FVector2D StrikePoint = FVector2D::ZeroVector;
    FSnookerAimInputConfig InputConfig;
    FRotator CoarseAngles = FRotator::ZeroRotator;
    FRotator FineOffset = FRotator::ZeroRotator;
    FQuat TableRotation = FQuat::Identity;
    FVector BallCenter = FVector::ZeroVector;
    FVector CueRestCenter = FVector::ZeroVector;
    TOptional<double> PracticePhase;
    double RadiusCm = 0;
    double LengthCm = 0;
};
