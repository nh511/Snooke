#include "SnookerObservationComponent.h"
#include "SnookerPhysicsLab.h"
#include "SnookerStanceCalculator.h"
#include "SnookerWalkPawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
bool IsObservable(const UStaticMeshComponent* Mesh)
{
    return IsValid(Mesh) && Mesh->IsRegistered() && Mesh->IsVisible();
}
}

void USnookerObservationComponent::SetLab(ASnookerPhysicsLab* InLab)
{
    Lab = InLab;
}

void USnookerObservationComponent::SelectNext(FName Tag)
{
    if (!Lab.IsValid()) return;
    auto& Interaction = CastChecked<ASnookerWalkPawn>(GetOwner())->GetInteraction();
    if (Interaction.GetState() != ESnookerPlayerState::Observe &&
        !Interaction.CanAct(ESnookerPlayerAction::Observe)) return;

    TInlineComponentArray<UStaticMeshComponent*> Candidates(Lab.Get());
    Candidates.RemoveAll([Tag](const UStaticMeshComponent* Mesh) {
        return !IsObservable(Mesh) || !Mesh->ComponentHasTag(Tag);
    });
    if (Candidates.IsEmpty()) return;

    if (Interaction.GetState() != ESnookerPlayerState::Observe &&
        !Interaction.TryAction(ESnookerPlayerAction::Observe)) return;
    const int32 Next = Candidates.IndexOfByKey(Target.Get()) + 1;
    Target = Candidates[Next % Candidates.Num()];
}

void USnookerObservationComponent::Cancel()
{
    if (!HasTarget()) return;
    auto& Interaction = CastChecked<ASnookerWalkPawn>(GetOwner())->GetInteraction();
    if (Approach.IsSet() && Interaction.GetState() == ESnookerPlayerState::Approach)
    {
        Approach->bReturning = true;
        return;
    }
    Target.Reset();
    if (Interaction.GetState() == ESnookerPlayerState::Observe)
        Interaction.TryAction(ESnookerPlayerAction::Cancel);
}

void USnookerObservationComponent::FApproach::Evaluate(double Alpha, FVector& Location, FRotator& Rotation) const
{
    // Orbit the pair instead of cutting through the balls on a far-side approach.
    const FVector Pivot = (White + Object) * 0.5;
    const FVector From = Start - Pivot, To = End - Pivot;
    const double StartYaw = From.Rotation().Yaw;
    const double Yaw = StartYaw + Alpha * FMath::FindDeltaAngleDegrees(StartYaw, To.Rotation().Yaw);
    Location = Pivot + FRotator(0, Yaw, 0).Vector() * FMath::Lerp(From.Size2D(), To.Size2D(), Alpha);
    Location.Z = FMath::Lerp(Start.Z, End.Z, Alpha);
    // Start exactly on the object lock. Finish bisecting the two sight lines.
    const FVector ToObject = (Object - Location).GetSafeNormal();
    const FVector ToCue = (White - Location).GetSafeNormal();
    Rotation = FMath::Lerp(ToObject, ToCue, Alpha * 0.5).Rotation();
}

void USnookerObservationComponent::BeginApproach()
{
    auto* Walker = CastChecked<ASnookerWalkPawn>(GetOwner());
    auto& Interaction = Walker->GetInteraction();
    const auto* PC = Cast<APlayerController>(Walker->GetController());
    if (!Interaction.CanAct(ESnookerPlayerAction::Approach) || !PC || !PC->PlayerCameraManager ||
        !Lab.IsValid() || Lab->IsActorTickEnabled() || !Lab->GetWalkBlocker() ||
        !IsObservable(Target.Get()) || !Target->ComponentHasTag(TEXT("LabObjectBall"))) return;

    // Use the displayed table consistently, including a stationary lab sample.
    FApproach Path;
    TArray<FSphere> Balls;
    for (auto* Component : Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabBall")))
    {
        auto* Mesh = CastChecked<UStaticMeshComponent>(Component);
        if (!IsObservable(Mesh)) continue;
        Balls.Emplace(Mesh->GetComponentLocation(), Mesh->Bounds.BoxExtent.GetMax());
        if (Mesh->ComponentHasTag(TEXT("LabCueBall"))) Path.Cue = Mesh;
    }
    if (!Path.Cue.IsValid()) return;
    Path.White = Path.Cue->GetComponentLocation();
    Path.Object = Target->GetComponentLocation();
    const auto Candidates = FSnookerStanceCalculator::AlongLine(*Walker, *Lab->GetWalkBlocker(),
        Path.White, Path.Object - Path.White, Balls);
    if (Candidates.IsEmpty()) return;

    const auto& View = PC->PlayerCameraManager->GetCameraCacheView();
    Path.Start = View.Location;
    if (!View.Rotation.Vector().Equals((Path.Object - Path.Start).GetSafeNormal(), 1.e-4)) return;
    const auto& Stance = Candidates[0];
    const double Back = FMath::Clamp(FVector::Dist2D(Stance.Feet, Path.White) - 35.0, 60.0, 100.0);
    Path.End = Path.White - Stance.Facing.Vector() * Back + FVector::UpVector * 30.0;
    Path.Duration = FMath::Clamp(FVector::Dist(Path.Start, Path.End) / 300.0, 0.65, 1.6);

    // Reject a blocked route or a cropped pair before taking control of the view.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SnookerApproach), false, Walker);
    FVector Previous = Path.Start;
    const double TanX = FMath::Tan(FMath::DegreesToRadians(View.FOV * 0.5));
    int32 Width, Height;
    PC->GetViewportSize(Width, Height);
    const double TanY = TanX / (Height > 0 && Width > 0 ? double(Width) / Height : View.AspectRatio);
    const double Margin = FMath::Max(Path.Cue->Bounds.BoxExtent.GetMax(), Target->Bounds.BoxExtent.GetMax());
    for (int32 I = 0; I <= 32; ++I)
    {
        FVector Eye;
        FRotator Look;
        Path.Evaluate(I / 32.0, Eye, Look);
        if (GetWorld()->SweepTestByChannel(Previous, Eye, FQuat::Identity, ECC_Camera,
            FCollisionShape::MakeSphere(10.f), Query)) return;
        for (const FVector& Ball : {Path.White, Path.Object})
        {
            const FVector Local = Look.UnrotateVector(Ball - Eye);
            if (FMath::Abs(Local.Y) + Margin > (Local.X - Margin) * TanX ||
                FMath::Abs(Local.Z) + Margin > (Local.X - Margin) * TanY ||
                GetWorld()->LineTraceTestByChannel(Eye, Ball, ECC_Visibility, Query)) return;
        }
        Previous = Eye;
    }
    if (Interaction.TryAction(ESnookerPlayerAction::Approach)) Approach = Path;
}

bool USnookerObservationComponent::UpdateApproach(float DeltaTime, FMinimalViewInfo& View)
{
    if (!Approach.IsSet()) return false;
    auto& Interaction = CastChecked<ASnookerWalkPawn>(GetOwner())->GetInteraction();
    const auto State = Interaction.GetState();
    if (State != ESnookerPlayerState::Approach && State != ESnookerPlayerState::Aiming)
    {
        Approach.Reset();
        return false;
    }
    auto& Path = Approach.GetValue();
    if (!IsObservable(Path.Cue.Get()) || !IsObservable(Target.Get()) ||
        !Path.Cue->GetComponentLocation().Equals(Path.White) || !Target->GetComponentLocation().Equals(Path.Object))
    {
        Approach.Reset();
        if (State == ESnookerPlayerState::Approach) Interaction.TryAction(ESnookerPlayerAction::Cancel);
        Cancel();
        return false;
    }
    const double Step = DeltaTime / Path.Duration;
    Path.Progress = FMath::Clamp(Path.Progress + (Path.bReturning ? -Step : Step), 0.0, 1.0);
    Path.Evaluate(FMath::SmoothStep(0.0, 1.0, Path.Progress), View.Location, View.Rotation);
    View.PerspectiveNearClipPlane = 5.f;
    if (Path.bReturning && Path.Progress == 0.0)
    {
        Approach.Reset();
        Interaction.TryAction(ESnookerPlayerAction::Cancel);
    }
    return true;
}

bool USnookerObservationComponent::UpdateView(const FVector& Eye, FRotator& Rotation)
{
    if (!HasTarget()) return false;
    const auto& Interaction = CastChecked<ASnookerWalkPawn>(GetOwner())->GetInteraction();
    if (Interaction.GetState() != ESnookerPlayerState::Observe || !IsObservable(Target.Get()))
    {
        // A new preset destroys old meshes. Potted balls stay registered but are hidden.
        Cancel();
        return false;
    }
    Rotation = (Target->GetComponentLocation() - Eye).Rotation();
    return true;
}
