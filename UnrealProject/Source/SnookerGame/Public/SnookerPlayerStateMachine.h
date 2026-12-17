#pragma once

#include "CoreTypes.h"
#include "Misc/EnumClassFlags.h"
#include "Misc/Guid.h"

enum class ESnookerPlayerState : uint8
{
    FreeWalk, Observe, Approach, Aiming, SpinSelect, PracticeStroke, CommitShot, Simulating, ShotReview
};

// Discrete player requests only. Service notifications cannot be bound as inputs.
enum class ESnookerPlayerAction : uint8
{
    Observe, Approach, ConfirmStance, SelectSpin, BeginPractice, ReleaseShot, DismissReview, Cancel
};

enum class ESnookerAdjustment : uint8
{
    None = 0, Move = 1 << 0, Look = 1 << 1, Stance = 1 << 2,
    Aim = 1 << 3, Spin = 1 << 4, Stroke = 1 << 5
};
ENUM_CLASS_FLAGS(ESnookerAdjustment)

enum class ESnookerControl : uint8 { Locked, Player, Automatic };
enum class ESnookerAid : uint8 { None, Focus, Stance, Aim, Spin, Stroke, Result };

struct FSnookerPlayerPermissions
{
    ESnookerAdjustment Adjustments;
    ESnookerControl Character;
    ESnookerControl Cue;
    ESnookerControl Camera;
    ESnookerAid VisibleAid;
    // No state can edit balls, scores or rules. Only CommitShot may request
    // submission through ISnookerPhysicsService, owned by the calling layer.
    bool bCanSubmitShot;
};

// One per player. Owns interaction state only, with no world or core references.
class SNOOKERGAME_API FSnookerPlayerStateMachine
{
public:
    ESnookerPlayerState GetState() const { return State; }
    const FSnookerPlayerPermissions& GetPermissions() const;
    bool CanAct(ESnookerPlayerAction Action) const;
    bool TryAction(ESnookerPlayerAction Action, uint64 ShotId = 0);

    // Standalone milestones. TryCommitShot owns these edges for a live service shot.
    bool NotifyShotAccepted(uint64 ShotId);
    bool NotifyBallsStopped(uint64 ShotId);

private:
    friend class USnookerCueAimComponent;
    FGuid ShotToken;
    bool bSubmitting = false;
    bool Apply(ESnookerPlayerState Target, const char* Event, uint64 ShotId);
    ESnookerPlayerState State = ESnookerPlayerState::FreeWalk;
};
