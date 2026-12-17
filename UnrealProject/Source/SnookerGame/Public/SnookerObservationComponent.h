#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SnookerObservationComponent.generated.h"

class ASnookerPhysicsLab;
class UStaticMeshComponent;
struct FMinimalViewInfo;

/** A local view target on the displayed table, including during replay. */
UCLASS()
class SNOOKERGAME_API USnookerObservationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    void SetLab(ASnookerPhysicsLab* InLab);
    void SelectNext(FName Tag);
    void Cancel();
    void BeginApproach();
    bool UpdateApproach(float DeltaTime, FMinimalViewInfo& View);
    bool UpdateView(const FVector& Eye, FRotator& Rotation);
    bool HasTarget() const { return !Target.IsExplicitlyNull(); }

private:
    struct FApproach
    {
        TWeakObjectPtr<UStaticMeshComponent> Cue;
        FVector White, Object, Start, End;
        double Progress = 0.0;
        double Duration = 0.0;
        bool bReturning = false;

        void Evaluate(double Alpha, FVector& Location, FRotator& Rotation) const;
    };
    TOptional<FApproach> Approach;
    TWeakObjectPtr<ASnookerPhysicsLab> Lab;
    TWeakObjectPtr<UStaticMeshComponent> Target;
};
