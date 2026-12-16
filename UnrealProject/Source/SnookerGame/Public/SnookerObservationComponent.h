#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SnookerObservationComponent.generated.h"

class ASnookerPhysicsLab;
class UStaticMeshComponent;

/** A local view target on the displayed table, including during replay. */
UCLASS()
class SNOOKERGAME_API USnookerObservationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    void SetLab(ASnookerPhysicsLab* InLab);
    void SelectNext(FName Tag);
    void Cancel();
    bool UpdateView(const FVector& Eye, FRotator& Rotation);
    bool HasTarget() const { return !Target.IsExplicitlyNull(); }

private:
    TWeakObjectPtr<ASnookerPhysicsLab> Lab;
    TWeakObjectPtr<UStaticMeshComponent> Target;
};
