#include "SnookerCueAimComponent.h"

#include "CueProfileAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "SnookerPlayerStateMachine.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTypeConversions.h"
#include "UObject/ConstructorHelpers.h"
#include <cmath>

USnookerCueAimComponent::USnookerCueAimComponent()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shaft(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    SetStaticMesh(Shaft.Object);
    SetMobility(EComponentMobility::Movable);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetAbsolute(true, true, true);
    SetVisibility(false);
}

bool USnookerCueAimComponent::BeginAim(const UCueProfileAsset& Asset, const Snooker::BallState& CueBall,
    const FTransform& TableToWorld, FString& Error)
{
    using namespace SnookerUE::Conversions;
    if (PendingToken.IsValid())
    {
        Error = TEXT("Finish the pending shot before aiming again.");
        return false;
    }
    EndAim();
    Snooker::CueProfile Profile;
    if (!Asset.TryToCore(Profile, Error)) return false;

    Snooker::ShotInput Shot;
    Shot.CueProfileId = Profile.Id;
    Shot.CueBallId = CueBall.Id;
    std::string Reason;
    if (!Shot.ValidateFor(Profile, CueBall, &Reason))
    {
        Error = UTF8_TO_TCHAR(Reason.c_str());
        return false;
    }

    FVector LocalCenter;
    if (!TableToWorld.IsValid() || !TableToWorld.GetScale3D().Equals(FVector::OneVector) ||
        CorePositionToUE(CueBall.PositionMeters, LocalCenter) != EConversionResult::Success ||
        !FMath::IsFinite(Profile.LengthMeters * 100.0))
    {
        Error = TEXT("Aim requires a rigid table transform and finite dimensions in cm");
        return false;
    }

    TableRotation = TableToWorld.GetRotation();
    BallCenter = TableToWorld.TransformPositionNoScale(LocalCenter);
    RadiusCm = CueBall.RadiusMeters * 100.0;
    LengthCm = Profile.LengthMeters * 100.0;
    // Engine cylinder has 100 cm diameter and height.
    const double Diameter = 2.0 * Profile.TipRadiusMeters;
    SetWorldScale3D(FVector(Diameter, Diameter, Profile.LengthMeters));
    ActiveCue = MoveTemp(Profile);
    ActiveBall = CueBall;
    Draft = MoveTemp(Shot);
    PlaceCue();
    SetVisibility(true);
    return true;
}

void USnookerCueAimComponent::EndAim()
{
    Stroke = {};
    PullbackState = ESnookerPullbackState::Idle;
    PracticePhase.Reset();
    Draft.Reset();
    StrikePoint = FVector2D::ZeroVector;
    CoarseAngles = FRotator::ZeroRotator;
    FineOffset = FRotator::ZeroRotator;
    SetVisibility(false);
}

bool USnookerCueAimComponent::SetInputConfig(const FSnookerAimInputConfig& Config)
{
    if (!FMath::IsFinite(Config.MouseDegreesPerUnit) || Config.MouseDegreesPerUnit <= 0.0 ||
        !FMath::IsFinite(Config.StickDegreesPerSecond) || Config.StickDegreesPerSecond <= 0.0 ||
        !FMath::IsFinite(Config.FineScale) || Config.FineScale <= 0.0 || Config.FineScale >= 1.0)
        return false;
    InputConfig = Config;
    return true;
}

bool USnookerCueAimComponent::UpdateFromPlayer(const APlayerController& Player,
    const FSnookerPlayerStateMachine& Interaction, double DeltaSeconds)
{
    using namespace SnookerUE::Conversions;
    if (!Draft.IsSet() || !Player.IsLocalController() || !Player.PlayerInput ||
        !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0) return false;

    const bool bPullbackChanged = UpdatePullback(Interaction, Player.IsInputKeyDown(EKeys::LeftMouseButton),
        Player.PlayerInput->GetRawKeyValue(EKeys::MouseY),
        Player.PlayerInput->GetRawKeyValue(EKeys::Gamepad_RightTriggerAxis), DeltaSeconds);
    if (!EnumHasAnyFlags(Interaction.GetPermissions().Adjustments, ESnookerAdjustment::Aim))
        return bPullbackChanged;

    FVector2D Mouse = FVector2D::ZeroVector;
    // GetInputMouseDelta applies camera FOV and frame-dependent smoothing. Aim
    // needs equal and opposite physical displacements to cancel at any frame rate.
    if (Player.IsInputKeyDown(EKeys::RightMouseButton))
    {
        Mouse.X = Player.PlayerInput->GetRawKeyValue(EKeys::MouseX);
        Mouse.Y = Player.PlayerInput->GetRawKeyValue(EKeys::MouseY);
    }
    FVector2D Stick;
    Player.GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, Stick.X, Stick.Y);

    // Mouse samples are displacements. Stick deflection sets an angular velocity.
    const bool bFine = Player.IsInputKeyDown(EKeys::LeftShift) || Player.IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
    FVector2D Degrees = Mouse * InputConfig.MouseDegreesPerUnit + Stick * (InputConfig.StickDegreesPerSecond * DeltaSeconds);
    if (bFine) Degrees *= InputConfig.FineScale;
    if (Degrees.ContainsNaN() || Degrees.IsZero()) return bPullbackChanged;

    FRotator Angles = CoarseAngles + FineOffset;
    Angles.Yaw = FRotator::NormalizeAxis(Angles.Yaw + Degrees.X);
    // Raising the butt points the tip down. Keep a horizontal heading at the upper limit.
    Angles.Pitch = FMath::Clamp(Angles.Pitch - Degrees.Y, -89.0, 0.0);
    if (UEPolarVectorToCore(Angles.Vector(), Draft->CueDirection) != EConversionResult::Success) return bPullbackChanged;
    // Keep the visible direction on release. Only coarse motion establishes a new centre.
    if (bFine)
    {
        FineOffset = (Angles - CoarseAngles).GetNormalized();
    }
    else
    {
        CoarseAngles = Angles;
        FineOffset = FRotator::ZeroRotator;
    }
    PlaceCue();
    return true;
}

double USnookerCueAimComponent::GetStrokeSmoothness() const
{
    if (Stroke.PeakSpeed <= 0.0) return 0.0;
    return FMath::Min(1.0, (Stroke.ForwardMeters / Stroke.ForwardSeconds) / Stroke.PeakSpeed);
}

bool USnookerCueAimComponent::UpdatePullback(const FSnookerPlayerStateMachine& Interaction,
    bool bMouseHeld, double MouseDeltaY, double RightTrigger, double DeltaSeconds)
{
    using EState = ESnookerPullbackState;
    if (!Draft.IsSet()) return false;
    double& Distance = Draft->PullbackDistanceMeters;
    if (!EnumHasAnyFlags(Interaction.GetPermissions().Adjustments, ESnookerAdjustment::Stroke))
    {
        // Cancel returns to spin selection. Keep a committed draft locked.
        if (Interaction.GetState() > ESnookerPlayerState::PracticeStroke || PullbackState == EState::Idle)
            return false;
        PullbackState = EState::Idle;
        Stroke = {};
        Distance = 0.0;
        Draft->ForwardSpeedMetersPerSecond = 0.0;
        Draft->InputTimeSeconds = 0.0;
        return true;
    }
    if (!FMath::IsFinite(MouseDeltaY) || !FMath::IsFinite(RightTrigger) ||
        !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0) return false;

    const bool bHeld = PullbackState == EState::Held;
    const double Elapsed = bHeld ? Stroke.HeldSeconds + DeltaSeconds : 0.0;
    if (!FMath::IsFinite(Elapsed)) return false;

    constexpr double TriggerDeadZone = 0.05;
    if (!bMouseHeld && RightTrigger <= TriggerDeadZone)
    {
        if (!bHeld) return false;
        // Button-up timestamps the release. It is not a measured trip back to zero.
        Draft->InputTimeSeconds = Elapsed;
        Draft->ForwardSpeedMetersPerSecond = Stroke.PeakSpeed * GetStrokeSmoothness();
        PullbackState = EState::Released;
        return true; // Preserve the last held distance for the caller.
    }

    // Mouse displacement accumulates once per sample. Trigger travel is absolute.
    // Mouse takes priority until lifted, and both controls must be up to release.
    constexpr double MetersPerMouseUnit = 0.001;
    const double Limit = ActiveCue.MaxPullbackMeters;
    const double Start = bHeld ? Distance : 0.0;
    const double Next = bMouseHeld
        ? FMath::Clamp(Start - MouseDeltaY * MetersPerMouseUnit, 0.0, Limit)
        : FMath::Min(RightTrigger, 1.0) * Limit;
    if (!bHeld || Stroke.bMouse != bMouseHeld || Next > Start)
    {
        // A fresh pull or device handoff cannot supply a forward velocity.
        Stroke = {};
        Stroke.bMouse = bMouseHeld;
        Draft->InputTimeSeconds = 0.0;
        Draft->ForwardSpeedMetersPerSecond = 0.0;
    }
    else if (Next < Start || Stroke.ForwardSeconds > 0.0)
    {
        // Include pauses after the first forward step. Weight by time, not frame count.
        const double Speed = FMath::Min((Start - Next) / DeltaSeconds, ActiveCue.MaxForwardSpeedMetersPerSecond);
        Stroke.PeakSpeed = FMath::Max(Stroke.PeakSpeed, Speed);
        Stroke.ForwardMeters += Speed * DeltaSeconds;
        Stroke.ForwardSeconds += DeltaSeconds;
    }
    Stroke.HeldSeconds = Elapsed;
    const bool bChanged = !bHeld || Next != Distance;
    PullbackState = EState::Held;
    Distance = Next;
    return bChanged;
}

bool USnookerCueAimComponent::SelectStrikePoint(FVector2D Point, const FSnookerPlayerStateMachine& Interaction)
{
    if (!Draft.IsSet() || !EnumHasAnyFlags(Interaction.GetPermissions().Adjustments, ESnookerAdjustment::Spin) ||
        Point.ContainsNaN() || Point.SizeSquared() > 1.0) return false;

    StrikePoint = Point;
    PlaceCue();
    return true;
}

double USnookerCueAimComponent::GetPracticeGapCm() const
{
    // Smooth reversals with 5 mm clearance even at the forward extreme.
    if (!PracticePhase.IsSet()) return 0.0;
    constexpr double ClearanceCm = 0.5;
    constexpr double TravelCm = 10.0;
    return ClearanceCm + TravelCm * 0.5 * (1.0 - FMath::Cos(2.0 * UE_DOUBLE_PI * PracticePhase.GetValue()));
}

bool USnookerCueAimComponent::UpdatePracticeStroke(const FSnookerPlayerStateMachine& Interaction, double DeltaSeconds)
{
    if (!Draft.IsSet()) return false;
    if (!EnumHasAnyFlags(Interaction.GetPermissions().Adjustments, ESnookerAdjustment::Stroke))
    {
        if (PracticePhase.IsSet())
        {
            PracticePhase.Reset();
            SetWorldLocation(CueRestCenter);
        }
        return false;
    }
    if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0) return false;

    constexpr double PeriodSeconds = 1.0;
    PracticePhase = FMath::Fmod(PracticePhase.Get(0.0) + DeltaSeconds / PeriodSeconds, 1.0);
    SetWorldLocation(CueRestCenter - GetUpVector() * GetPracticeGapCm());
    return true;
}

double USnookerCueAimComponent::GetReachRadiusRatio() const
{
    return Draft.IsSet() ? ActiveCue.MaxTipOffsetMeters(ActiveBall.RadiusMeters) / ActiveBall.RadiusMeters : 0.0;
}

ESnookerStrikeStatus USnookerCueAimComponent::GetStrikeStatus() const
{
    using EStatus = ESnookerStrikeStatus;
    if (!Draft.IsSet()) return EStatus::Inactive;

    const double Radius = ActiveBall.RadiusMeters;
    const double Limit = ActiveCue.MaxTipOffsetMeters(Radius);
    const auto& Offset = Draft->CueTipOffsetMeters;
    const double Distance = std::hypot(Offset.X, Offset.Y, Offset.Z);
    if (!Draft->ValidateFor(ActiveCue, ActiveBall))
    {
        if (Distance <= Limit || !FMath::IsFinite(Distance)) return EStatus::InvalidDraft;
        return Radius - ActiveCue.TipRadiusMeters < ActiveCue.MaxOffsetRadiusRatio * Radius
            ? EStatus::TipClearance : EStatus::OffsetLimit;
    }

    // Advisory only. A centre-only cue has no warning band.
    constexpr double WarningFraction = 0.9;
    return Limit > 0 && Distance >= WarningFraction * Limit ? EStatus::MiscueRisk : EStatus::Reachable;
}

TOptional<Snooker::ShotInput> USnookerCueAimComponent::TryReleaseShot(FSnookerPlayerStateMachine& Interaction,
    uint64 ShotId) const
{
    constexpr auto Release = ESnookerPlayerAction::ReleaseShot;
    if (PullbackState != ESnookerPullbackState::Released || !Interaction.CanAct(Release) ||
        !Draft.IsSet() || !Draft->ValidateFor(ActiveCue, ActiveBall))
        return {};
    if (!Interaction.TryAction(Release, ShotId)) return {};
    return Draft;
}

TOptional<FSnookerCommittedShot> USnookerCueAimComponent::TryCommitShot(FSnookerPlayerStateMachine& Interaction,
    uint64 ShotId, const Snooker::MatchState& Match, FString& Error, const Snooker::PhysicsSnapshot* Opening)
{
    if (PendingToken.IsValid() || Interaction.bSubmitting)
    {
        Error = TEXT("A shot is already pending.");
        return {};
    }
    // Consume the release edge before taking a snapshot or entering synchronous service callbacks.
    auto Input = TryReleaseShot(Interaction, ShotId);
    if (!Input.IsSet() || !Interaction.GetPermissions().bCanSubmitShot)
    {
        Error = TEXT("A valid released practice stroke is required.");
        return {};
    }

    TGuardValue<bool> Submission(Interaction.bSubmitting, true);
    // Own the rejection path too. Synchronous callbacks cannot unlock this release.
    PendingToken = FGuid::NewGuid();
    Interaction.ShotToken = PendingToken;
    UWorld* World = GetWorld();
    auto* Physics = World ? World->GetSubsystem<USnookerPhysicsSubsystem>() : nullptr;
    if (!Physics || Physics->GetAvailability() != ESnookerPhysicsAvailability::Ready)
    {
        Error = TEXT("The world physics service is unavailable.");
        return {};
    }

    FSnookerCommittedShot Shot{ShotId, MoveTemp(Input.GetValue()), {}, Match};
    if (Physics->HasInitializedShot())
    {
        if (!Physics->TryGetSnapshot(Shot.Before, Error)) return {};
        if (Shot.Before.Phase != Snooker::ESnapshotPhase::AfterShot)
        {
            Error = TEXT("The current shot has not finished.");
            return {};
        }
        Shot.Before.Phase = Snooker::ESnapshotPhase::BeforeShot;
    }
    else
    {
        if (!Opening || Opening->Phase != Snooker::ESnapshotPhase::BeforeShot)
        {
            Error = TEXT("The first shot requires an opening table.");
            return {};
        }
        Shot.Before = *Opening;
    }

    if (!Physics->TryBeginShot(Shot.Before, Shot.Input, Error)) return {};
    PendingShot = Shot;
    PendingToken = Physics->GetShotToken();
    Interaction.ShotToken = PendingToken;
    verify(Interaction.Apply(ESnookerPlayerState::Simulating, "ShotAccepted", ShotId));
    return Shot;
}

ESnookerReviewStatus USnookerCueAimComponent::PollShotReview(FSnookerPlayerStateMachine& Interaction,
    const std::vector<Snooker::BallDefinition>& Definitions, Snooker::ShotReview& Review, FString& Error)
{
    using EStatus = ESnookerReviewStatus;
    Error.Reset();
    if (!PendingShot.IsSet() || Interaction.GetState() != ESnookerPlayerState::Simulating ||
        Interaction.ShotToken != PendingToken)
        return EStatus::Inactive;

    auto Fail = [&](const FString& Reason)
    {
        Error = Reason;
        bReviewFailed = true;
        return EStatus::Failed;
    };
    UWorld* World = GetWorld();
    auto* Physics = World ? World->GetSubsystem<USnookerPhysicsSubsystem>() : nullptr;
    if (!Physics || !Physics->HasInitializedShot() || Physics->GetShotToken() != PendingToken)
        return Fail(TEXT("The world service no longer owns this shot."));

    Snooker::PhysicsFault Fault;
    FString Reason;
    if (!Physics->TryGetFault(Fault, Reason)) return Fail(Reason);
    if (Fault.Code != Snooker::PhysicsFaultCode::None)
        return Fail(FString::Printf(TEXT("PhysicsFault: %s"), UTF8_TO_TCHAR(Fault.Message.c_str())));
    bool bSettled = false;
    if (!Physics->TryIsSettled(bSettled, Reason)) return Fail(Reason);
    if (!bSettled) return EStatus::Running;

    Snooker::PhysicsShotRecord Record;
    if (!Physics->TryGetSnapshot(Record.Final, Reason)) return Fail(Reason);
    if (Record.Final.Phase != Snooker::ESnapshotPhase::AfterShot) return EStatus::Running;
    if (!Physics->TryGetEvents(Record.Events, Reason)) return Fail(Reason);
    Record.Parameters = Physics->GetParameters();
    Record.Initial = PendingShot->Before;
    Record.Input = PendingShot->Input;
    std::string RuleError;
    if (!Snooker::ReviewSettledShot(PendingShot->MatchBefore, Record, Definitions, Review, &RuleError))
        return Fail(UTF8_TO_TCHAR(RuleError.c_str()));

    const uint64 ShotId = PendingShot->ShotId;
    ClearPendingShot(Interaction);
    verify(Interaction.NotifyBallsStopped(ShotId));
    return EStatus::Ready;
}

bool USnookerCueAimComponent::TryRecoverShot(FSnookerPlayerStateMachine& Interaction)
{
    using EState = ESnookerPlayerState;
    if (Interaction.bSubmitting || !PendingToken.IsValid() || Interaction.ShotToken != PendingToken) return false;
    if (PendingShot.IsSet())
    {
        if (!bReviewFailed || Interaction.GetState() != EState::Simulating) return false;
    }
    else if (Interaction.GetState() != EState::CommitShot) return false;

    const uint64 ShotId = PendingShot.IsSet() ? PendingShot->ShotId : 0;
    ClearPendingShot(Interaction);
    return Interaction.Apply(EState::FreeWalk, "ShotRecovery", ShotId);
}

void USnookerCueAimComponent::ClearPendingShot(FSnookerPlayerStateMachine& Interaction)
{
    PendingShot.Reset();
    PendingToken.Invalidate();
    bReviewFailed = false;
    Interaction.ShotToken.Invalidate();
    EndAim();
}

void USnookerCueAimComponent::PlaceCue()
{
    using namespace SnookerUE::Conversions;
    FVector Local;
    verify(CorePolarVectorToUE(Draft->CueDirection, Local) == EConversionResult::Success);

    // Keep the disc upright relative to the table. Aim pitch stops short of vertical.
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Local).GetSafeNormal();
    const FVector Up = FVector::CrossProduct(Local, Right);
    const FVector Transverse = Right * StrikePoint.X + Up * StrikePoint.Y;
    verify(UEPolarVectorToCore(Transverse, Draft->StrikePointOnBall) == EConversionResult::Success);
    Draft->CueTipOffsetMeters = Draft->StrikePointOnBall * ActiveBall.RadiusMeters;

    // The draft stores the planar projection. Only the mesh needs the near hemisphere depth.
    const double Depth = RadiusCm * FMath::Sqrt(1.0 - StrikePoint.SizeSquared());
    const FVector Tip = BallCenter + TableRotation.RotateVector(Transverse * RadiusCm - Local * Depth);
    const FVector Direction = TableRotation.RotateVector(Local);
    CueRestCenter = Tip - Direction * (LengthCm * 0.5);
    SetWorldLocationAndRotation(CueRestCenter - Direction * GetPracticeGapCm(),
        FRotationMatrix::MakeFromZ(Direction).ToQuat());
}
