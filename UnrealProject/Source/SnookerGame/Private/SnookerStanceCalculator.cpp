#include "SnookerStanceCalculator.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTypeConversions.h"
#include "SnookerWalkPawn.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
using EFailure = ESnookerStanceFailure;

struct FStanceScene
{
    TArray<FSphere> Balls;
    int32 CueIndex = INDEX_NONE;

    const FSphere& Cue() const { return Balls[CueIndex]; }
};

EFailure ReadScene(const ASnookerWalkPawn& Walker, const ASnookerPhysicsLab& Lab, FStanceScene& Scene)
{
    const auto* Table = Lab.GetWalkBlocker();
    UWorld* World = Walker.GetWorld();
    if (!World || !Table || Lab.GetWorld() != World) return EFailure::SceneUnavailable;
    const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
    Snooker::PhysicsSnapshot Snapshot;
    FString Error;
    if (!Physics || !Physics->TryGetSnapshot(Snapshot, Error)) return EFailure::SceneUnavailable;

    const FTransform Placement = Lab.GetActorTransform();
    for (std::size_t I = 0; I < Snapshot.Balls.size(); ++I)
    {
        const auto& Ball = Snapshot.Balls[I];
        if (!Snapshot.PocketStates.empty() && Snapshot.PocketStates[I].State == Snooker::PocketState::Potted)
            continue;
        FVector Local;
        if (SnookerUE::Conversions::CorePositionToUE(Ball.PositionMeters, Local) !=
            SnookerUE::Conversions::EConversionResult::Success) return EFailure::SceneUnavailable;
        const FVector Center = Placement.TransformPosition(Local);
        const int32 Index = Scene.Balls.Emplace(Center, Ball.RadiusMeters * 100.0 * Placement.GetMaximumAxisScale());
        if (Ball.Id == 1) Scene.CueIndex = Index;
    }
    return Scene.CueIndex == INDEX_NONE ? EFailure::NoCueBall : EFailure::None;
}

// The lab meshes have collision disabled. Keep the bounds in each mesh's
// rotated frame so diagonal pocket jaws do not become world-aligned barriers.
struct FStanceBox
{
    FVector Center;
    FQuat Rotation;
    FVector Extent;

    explicit FStanceBox(const UStaticMeshComponent& Mesh)
    {
        FVector Min, Max;
        Mesh.GetLocalBounds(Min, Max);
        Center = Mesh.GetComponentTransform().TransformPosition((Min + Max) * 0.5);
        Rotation = Mesh.GetComponentQuat();
        Extent = (Max - Min) * 0.5 * Mesh.GetComponentScale().GetAbs();
    }

    FVector Local(const FVector& P) const { return Rotation.UnrotateVector(P - Center); }

    bool Blocks(const FVector& A, const FVector& B, double Radius) const
    {
        const FVector Start = Local(A), End = Local(B);
        const FBox Box = FBox(-Extent, Extent).ExpandBy(Radius);
        return Box.IsInsideOrOn(Start) || FMath::LineBoxIntersection(Box, Start, End, End - Start);
    }
};

// A fixed, slightly elevated centre-ball setup. This is a reach envelope,
// not a skeletal pose or a request to move the pawn. All lengths are cm.
EFailure CheckPose(const ASnookerWalkPawn& Walker, const ASnookerPhysicsLab& Lab,
    const FStanceScene& Scene, const FSnookerStanceCandidate& Stance)
{
    const FVector Forward = Stance.Facing.Vector();
    const FVector Up = FVector::UpVector;
    const FVector Back = (Up * 0.06 - Forward).GetSafeNormal();
    const FVector Tip = Scene.Cue().Center + Back * Scene.Cue().W;
    const FVector Butt = Tip + Back * 145.0;
    const FVector Grip = Scene.Cue().Center + Back * 116.0;
    const FVector Bridge = Scene.Cue().Center + Back * 25.0;
    constexpr double PalmRadius = 5.0;

    TArray<FStanceBox> Rails;
    TOptional<FStanceBox> Cloth;
    TInlineComponentArray<UStaticMeshComponent*> Meshes;
    Lab.GetComponents(Meshes);
    for (const auto* Mesh : Meshes)
    {
        if (Mesh->ComponentHasTag(TEXT("LabCloth"))) Cloth.Emplace(*Mesh);
        else if (Mesh->ComponentHasTag(TEXT("LabRail"))) Rails.Emplace(*Mesh);
        else if (Mesh->ComponentHasTag(TEXT("LabPocket")))
        {
            const FStanceBox Mouth(*Mesh);
            if (FVector::Dist2D(Bridge, Mouth.Center) <= PalmRadius + FMath::Max(Mouth.Extent.X, Mouth.Extent.Y))
                return EFailure::BridgeUnsupported;
        }
    }
    if (!Cloth.IsSet() || Rails.IsEmpty()) return EFailure::SceneUnavailable;
    const FVector Hand = Cloth->Local(Bridge);
    const double Lift = Hand.Z - Cloth->Extent.Z;
    if (FMath::Abs(Hand.X) + PalmRadius > Cloth->Extent.X ||
        FMath::Abs(Hand.Y) + PalmRadius > Cloth->Extent.Y || Lift < 3.0 || Lift > 6.0)
        return EFailure::BridgeUnsupported;

    // The walking blocker extends above the cloth. Use the actual rails and
    // ball spheres here, retaining Pawn-channel obstacles outside the table.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SnookerReach), false, &Walker);
    Query.AddIgnoredComponent(Lab.GetWalkBlocker());
    const auto Blocked = [&](const FVector& A, const FVector& B, double Radius, bool bCue = false)
    {
        for (int32 I = 0; I < Scene.Balls.Num(); ++I)
        {
            if (bCue && I == Scene.CueIndex) continue;
            const FSphere& Ball = Scene.Balls[I];
            if (FMath::PointDistToSegmentSquared(Ball.Center, A, B) <= FMath::Square(Radius + Ball.W))
                return true;
        }
        for (const auto& Rail : Rails)
            if (Rail.Blocks(A, B, Radius)) return true;
        const auto Shape = FCollisionShape::MakeSphere(static_cast<float>(Radius));
        UWorld* World = Walker.GetWorld();
        return World->OverlapBlockingTestByChannel(A, FQuat::Identity, ECC_Pawn, Shape, Query) ||
            (!A.Equals(B) && World->SweepTestByChannel(A, B, FQuat::Identity, ECC_Pawn, Shape, Query));
    };
    const FVector Palm = Bridge - Up * (Lift * 0.5);
    if (Blocked(Palm, Palm, PalmRadius)) return EFailure::BridgeBlocked;
    if (Blocked(Tip, Butt, 1.0, true)) return EFailure::CueBlocked;

    const FVector Hip = Stance.Feet + Up * 100.0;
    const FVector Shoulders = Stance.Feet + Forward * 54.0 + Up * 112.0;
    const FVector Side = Up.Cross(Forward) * 16.0;
    if (Blocked(Hip, Shoulders, 12.0) || Blocked(Shoulders - Side, Shoulders + Side, 8.0))
        return EFailure::BodyBlocked;
    const double GripOffset = (Grip - Hip).Dot(Forward);
    if (GripOffset < -35.0 || GripOffset > 65.0) return EFailure::GripOutOfRange;
    constexpr double Reach = 76.0;
    if (FVector::Dist(Shoulders - Side, Bridge) > Reach || FVector::Dist(Shoulders + Side, Grip) > Reach)
        return EFailure::ArmOutOfReach;
    if (Blocked(Shoulders - Side, Bridge, 3.0) || Blocked(Shoulders + Side, Grip, 3.0))
        return EFailure::ArmBlocked;
    return EFailure::None;
}
}

TArray<FSnookerStanceCandidate> FSnookerStanceCalculator::Generate(const ASnookerWalkPawn& Walker,
    const ASnookerPhysicsLab& Lab, const FVector& ShotDirection)
{
    FStanceScene Scene;
    if (ReadScene(Walker, Lab, Scene) != EFailure::None) return {};
    return AlongLine(Walker, *Lab.GetWalkBlocker(), Scene.Cue().Center, ShotDirection, Scene.Balls);
}

FSnookerStanceReachability FSnookerStanceCalculator::CheckReachability(const ASnookerWalkPawn& Walker,
    const ASnookerPhysicsLab& Lab, const FVector& ShotDirection)
{
    if (ShotDirection.ContainsNaN() || ShotDirection.GetSafeNormal2D().IsNearlyZero())
        return {EFailure::InvalidDirection, {}};
    FStanceScene Scene;
    const EFailure Status = ReadScene(Walker, Lab, Scene);
    if (Status != EFailure::None) return {Status, {}};
    const auto Candidates = AlongLine(Walker, *Lab.GetWalkBlocker(), Scene.Cue().Center, ShotDirection, Scene.Balls);
    EFailure First = EFailure::NoWalkableCandidate;
    for (const auto& Candidate : Candidates)
    {
        const EFailure Failure = CheckPose(Walker, Lab, Scene, Candidate);
        if (Failure == EFailure::None) return {Failure, Candidate};
        if (First == EFailure::NoWalkableCandidate) First = Failure;
    }
    return {First, {}};
}

TArray<FSnookerStanceCandidate> FSnookerStanceCalculator::AlongLine(const ASnookerWalkPawn& Walker,
    const UBoxComponent& Table, const FVector& Cue, const FVector& ShotDirection,
    TConstArrayView<FSphere> Balls)
{
    UWorld* World = Walker.GetWorld();
    if (!World || Table.GetWorld() != World || !Table.IsRegistered() ||
        Cue.ContainsNaN() || ShotDirection.ContainsNaN() || !Table.GetUpVector().Equals(FVector::UpVector)) return {};
    const FVector Forward = ShotDirection.GetSafeNormal2D();
    if (Forward.IsNearlyZero()) return {};

    const auto* Capsule = CastChecked<UCapsuleComponent>(Walker.GetRootComponent());
    const auto* Standing = CastChecked<UCapsuleComponent>(GetDefault<ASnookerWalkPawn>()->GetRootComponent());
    const float Radius = Capsule->GetScaledCapsuleRadius();
    const float Height = Standing->GetUnscaledCapsuleHalfHeight() * Capsule->GetShapeScale();
    const FVector Start = Walker.GetActorLocation() +
        FVector::UpVector * (Height - Capsule->GetScaledCapsuleHalfHeight());
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, Height);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(SnookerStance), false, &Walker);
    const FCollisionResponseParams Response(Capsule->GetCollisionResponseToChannels());
    const auto Channel = Capsule->GetCollisionObjectType();
    const auto Clear = [&](const FVector& A, const FVector& B)
    {
        // Ball meshes have no collision. Check their footprints over the whole walk.
        for (const FSphere& Ball : Balls)
        {
            const FVector Projected(Ball.Center.X, Ball.Center.Y, Start.Z);
            if (FMath::PointDistToSegmentSquared(Projected, A, B) <= FMath::Square(Radius + Ball.W))
                return false;
        }
        if (World->OverlapBlockingTestByChannel(B, FQuat::Identity, Channel, Shape, Query, Response)) return false;
        return A.Equals(B) || !World->SweepTestByChannel(A, B, FQuat::Identity, Channel, Shape, Query, Response);
    };
    if (!Clear(Start, Start)) return {};

    // Intersect the reverse shot ray with the table expanded by the walking radius.
    const FVector Center = Table.GetComponentLocation();
    const FVector X = Table.GetForwardVector(), Y = Table.GetRightVector();
    const FVector Extent = Table.GetScaledBoxExtent();
    constexpr double Gap = 6.0;
    const double HalfX = Extent.X + Radius + Gap, HalfY = Extent.Y + Radius + Gap;
    const double CueX = (Cue - Center).Dot(X), CueY = (Cue - Center).Dot(Y);
    if (FMath::Abs(CueX) > Extent.X || FMath::Abs(CueY) > Extent.Y) return {};
    const auto ExitDistance = [](double Origin, double Direction, double Half)
    {
        if (FMath::IsNearlyZero(Direction)) return TNumericLimits<double>::Max();
        return ((Direction > 0 ? Half : -Half) - Origin) / Direction;
    };
    const double Distance = FMath::Min(ExitDistance(CueX, -Forward.Dot(X), HalfX),
                                       ExitDistance(CueY, -Forward.Dot(Y), HalfY));

    // A straight sweep alone would discard the opposite rail. Flood the four
    // corner waypoints, keeping only those connected by unobstructed sweeps.
    TArray<FVector, TInlineAllocator<5>> Reachable = {Start};
    TArray<FVector, TInlineAllocator<4>> Corners;
    for (double Dx : {-HalfX, HalfX})
        for (double Dy : {-HalfY, HalfY})
            Corners.Add(FVector(Center.X, Center.Y, Start.Z) + X * Dx + Y * Dy);
    for (int32 I = 0; I < Reachable.Num(); ++I)
    {
        for (int32 J = Corners.Num() - 1; J >= 0; --J)
        {
            if (!Clear(Reachable[I], Corners[J])) continue;
            Reachable.Add(Corners[J]);
            Corners.RemoveAtSwap(J);
        }
    }

    TArray<FSnookerStanceCandidate> Result;
    for (double Extra : {0.0, 20.0, 40.0})
    {
        const FVector Point = FVector(Cue.X, Cue.Y, Start.Z) - Forward * (Distance + Extra);
        if (Reachable.ContainsByPredicate([&](const FVector& From) { return Clear(From, Point); }))
            Result.Add({Point - FVector::UpVector * Height, Forward.Rotation()});
    }
    return Result;
}
