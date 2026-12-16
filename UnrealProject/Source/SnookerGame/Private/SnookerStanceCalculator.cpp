#include "SnookerStanceCalculator.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTypeConversions.h"
#include "SnookerWalkPawn.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

TArray<FSnookerStanceCandidate> FSnookerStanceCalculator::Generate(const ASnookerWalkPawn& Walker,
    const ASnookerPhysicsLab& Lab, const FVector& ShotDirection)
{
    const auto* Table = Lab.GetWalkBlocker();
    UWorld* World = Walker.GetWorld();
    if (!World || !Table || Lab.GetWorld() != World) return {};
    const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
    Snooker::PhysicsSnapshot Snapshot;
    FString Error;
    if (!Physics || !Physics->TryGetSnapshot(Snapshot, Error)) return {};

    TOptional<FVector> Cue;
    TArray<FSphere> Balls;
    const FTransform Placement = Lab.GetActorTransform();
    for (std::size_t I = 0; I < Snapshot.Balls.size(); ++I)
    {
        const auto& Ball = Snapshot.Balls[I];
        if (!Snapshot.PocketStates.empty() && Snapshot.PocketStates[I].State == Snooker::PocketState::Potted)
            continue;
        FVector Local;
        if (SnookerUE::Conversions::CorePositionToUE(Ball.PositionMeters, Local) !=
            SnookerUE::Conversions::EConversionResult::Success) return {};
        const FVector Center = Placement.TransformPosition(Local);
        Balls.Emplace(Center, Ball.RadiusMeters * 100.0 * Placement.GetMaximumAxisScale());
        if (Ball.Id == 1) Cue = Center;
    }
    if (!Cue.IsSet()) return {};
    return AlongLine(Walker, *Table, Cue.GetValue(), ShotDirection, Balls);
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
