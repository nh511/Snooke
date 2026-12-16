#pragma once

#include "CoreMinimal.h"

class ASnookerPhysicsLab;
class ASnookerWalkPawn;
class UBoxComponent;

struct FSnookerStanceCandidate
{
    FVector Feet;
    FRotator Facing;
};

enum class ESnookerStanceFailure : uint8
{
    None,
    InvalidDirection,
    SceneUnavailable,
    NoCueBall,
    NoWalkableCandidate,
    BridgeUnsupported,
    BridgeBlocked,
    CueBlocked,
    BodyBlocked,
    GripOutOfRange,
    ArmOutOfReach,
    ArmBlocked
};

struct FSnookerStanceReachability
{
    ESnookerStanceFailure Failure;
    TOptional<FSnookerStanceCandidate> Candidate;

    bool IsReachable() const { return Candidate.IsSet(); }
};

/** Read-only queries on the flat walking plane. Positions are world centimetres. */
class SNOOKERGAME_API FSnookerStanceCalculator
{
public:
    // Anchor the line at the current lab cue ball. Direction points along the shot.
    static TArray<FSnookerStanceCandidate> Generate(const ASnookerWalkPawn& Walker,
        const ASnookerPhysicsLab& Lab, const FVector& ShotDirection);

    // Return the nearest viable stance, or the nearest candidate's first failed constraint.
    static FSnookerStanceReachability CheckReachability(const ASnookerWalkPawn& Walker,
        const ASnookerPhysicsLab& Lab, const FVector& ShotDirection);

    // Geometry overload for callers with an explicit line and all in-play ball bounds.
    static TArray<FSnookerStanceCandidate> AlongLine(const ASnookerWalkPawn& Walker,
        const UBoxComponent& Table, const FVector& Cue, const FVector& ShotDirection,
        TConstArrayView<FSphere> Balls);
};
