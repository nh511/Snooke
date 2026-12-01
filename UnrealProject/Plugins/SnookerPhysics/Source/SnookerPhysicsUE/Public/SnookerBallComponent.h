#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SnookerBallComponent.generated.h"

class USnookerPhysicsSubsystem;

/** Presentation binding only. Identity is not authoritative ball state.
 * No solver, Chaos body, score, rules state or simulation tick is owned here.
 */
UCLASS(ClassGroup = (Snooker), meta = (BlueprintSpawnableComponent))
class SNOOKERPHYSICSUE_API USnookerBallComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    USnookerBallComponent();

    UFUNCTION(BlueprintPure, Category = "Snooker|Physics")
    USnookerPhysicsSubsystem* GetPhysicsSubsystem() const;

    uint32 GetBallId() const { return BallId; }

protected:
    virtual void OnRegister() override;
    virtual void OnUnregister() override;

    UPROPERTY(EditAnywhere, Category = "Snooker|Physics")
    uint32 BallId = 0;

private:
    TWeakObjectPtr<USnookerPhysicsSubsystem> PhysicsSubsystem;
};
