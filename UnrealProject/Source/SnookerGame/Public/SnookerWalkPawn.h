#pragma once

#include "CoreMinimal.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/Pawn.h"
#include "SnookerPlayerStateMachine.h"
#include "SnookerWalkPawn.generated.h"

class UInputAction;
class USnookerObservationComponent;
struct FInputActionValue;

/** A swept, planar walk on the flat floor around the table. */
UCLASS()
class SNOOKERGAME_API USnookerWalkMovement : public UFloatingPawnMovement
{
    GENERATED_BODY()

public:
    USnookerWalkMovement();

protected:
    virtual void ApplyControlInputToVelocity(float DeltaTime) override;
};

UCLASS()
class SNOOKERGAME_API ASnookerWalkPawn : public APawn
{
    GENERATED_BODY()

public:
    ASnookerWalkPawn();
    virtual void BecomeViewTarget(APlayerController* PC) override;
    virtual void EndViewTarget(APlayerController* PC) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual UPawnMovementComponent* GetMovementComponent() const override { return Movement; }
    FSnookerPlayerStateMachine& GetInteraction() { return Interaction; }
    bool IsCrouched() const { return bCrouched; }
    void UpdateStance();
    static void ToggleLabWalk(UWorld* World);

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Observe(FKey Key, FInputActionValue Value);
    bool IsFreeView() const;

    FSnookerPlayerStateMachine Interaction;
    bool bCrouched = false;
    bool bThirdPerson = false;
    float CameraDistance = 0.f;
    TWeakObjectPtr<AActor> PreviousView;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USnookerWalkMovement> Movement;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USnookerObservationComponent> Observation;
    UPROPERTY() TObjectPtr<UInputAction> CancelAction;
    UPROPERTY() TObjectPtr<UInputAction> ApproachAction;
    UPROPERTY() TObjectPtr<UInputAction> MoveAction;
    UPROPERTY() TObjectPtr<UInputAction> LookAction;
    UPROPERTY() TObjectPtr<UInputAction> CrouchAction;
};
