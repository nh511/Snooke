#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SnookerTableComponent.generated.h"

class USnookerPhysicsSubsystem;

/** Presentation anchor only; table geometry/configuration remains core-owned.
 * This component does not create a physical table or a second simulation.
 */
UCLASS(ClassGroup = (Snooker), meta = (BlueprintSpawnableComponent))
class SNOOKERPHYSICSUE_API USnookerTableComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    USnookerTableComponent();

    UFUNCTION(BlueprintPure, Category = "Snooker|Physics")
    USnookerPhysicsSubsystem* GetPhysicsSubsystem() const;

protected:
    virtual void OnRegister() override;
    virtual void OnUnregister() override;

private:
    TWeakObjectPtr<USnookerPhysicsSubsystem> PhysicsSubsystem;
};
