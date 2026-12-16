#include "SnookerObservationComponent.h"
#include "SnookerPhysicsLab.h"
#include "SnookerWalkPawn.h"
#include "Components/StaticMeshComponent.h"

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
    Target.Reset();
    auto& Interaction = CastChecked<ASnookerWalkPawn>(GetOwner())->GetInteraction();
    if (Interaction.GetState() == ESnookerPlayerState::Observe)
        Interaction.TryAction(ESnookerPlayerAction::Cancel);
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
