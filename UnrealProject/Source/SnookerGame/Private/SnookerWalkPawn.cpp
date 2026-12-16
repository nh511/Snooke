#include "SnookerWalkPawn.h"
#include "SnookerPhysicsLab.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "UObject/ConstructorHelpers.h"

USnookerWalkMovement::USnookerWalkMovement()
{
    MaxSpeed = 180.f;
    Acceleration = 900.f;
    Deceleration = 1200.f;
    SetPlaneConstraintNormal(FVector::UpVector);
    SetPlaneConstraintEnabled(true);
}

void USnookerWalkMovement::ApplyControlInputToVelocity(float DeltaTime)
{
    const auto& Permissions = CastChecked<ASnookerWalkPawn>(PawnOwner)->GetInteraction().GetPermissions();
    if (Permissions.Character != ESnookerControl::Player ||
        !EnumHasAnyFlags(Permissions.Adjustments, ESnookerAdjustment::Move))
    {
        // A phase change must also cancel braking drift and queued input.
        ConsumeInputVector();
        StopMovementImmediately();
        return;
    }
    Super::ApplyControlInputToVelocity(DeltaTime);
}

ASnookerWalkPawn::ASnookerWalkPawn()
{
    auto* Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("WalkCapsule"));
    SetRootComponent(Capsule);
    Capsule->InitCapsuleSize(32.f, 87.5f);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Capsule->SetGenerateOverlapEvents(false);
    Capsule->SetCanEverAffectNavigation(false);
    BaseEyeHeight = 75.f;

    Movement = CreateDefaultSubobject<USnookerWalkMovement>(TEXT("WalkMovement"));
    Movement->SetUpdatedComponent(Capsule);

    static ConstructorHelpers::FObjectFinder<UInputAction> MoveAsset(TEXT("/Game/Snooker/Data/Input/IA_Move.IA_Move"));
    static ConstructorHelpers::FObjectFinder<UInputAction> LookAsset(TEXT("/Game/Snooker/Data/Input/IA_Look.IA_Look"));
    MoveAction = MoveAsset.Object;
    LookAction = LookAsset.Object;
}

void ASnookerWalkPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    auto* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASnookerWalkPawn::Move);
    Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASnookerWalkPawn::Look);
}

void ASnookerWalkPawn::Move(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    const FRotator Yaw(0, GetControlRotation().Yaw, 0);
    AddMovementInput(Yaw.RotateVector(FVector(Axis.Y, Axis.X, 0)).GetClampedToMaxSize(1.0));
}

void ASnookerWalkPawn::Look(const FInputActionValue& Value)
{
    const auto& Permissions = Interaction.GetPermissions();
    if (Permissions.Camera != ESnookerControl::Player ||
        !EnumHasAnyFlags(Permissions.Adjustments, ESnookerAdjustment::Look)) return;
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    AddControllerPitchInput(Axis.Y);
}

void ASnookerWalkPawn::ToggleLabWalk(UWorld* World)
{
    if (!World || !World->IsGameWorld() || !World->GetAuthGameMode<ASnookerPhysicsLabGameMode>()) return;
    APlayerController* PC = World->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return;
    if (auto* Walker = Cast<ASnookerWalkPawn>(PC->GetPawn()))
    {
        PC->UnPossess();
        PC->ChangeState(NAME_Spectating);
        if (Walker->PreviousView.IsValid()) PC->SetViewTarget(Walker->PreviousView.Get());
        Walker->Destroy();
        return;
    }
    if (PC->GetPawn() || !PC->IsInState(NAME_Spectating)) return;

    TActorIterator<ASnookerPhysicsLab> Lab(World);
    const UBoxComponent* Table = Lab ? Lab->GetWalkBlocker() : nullptr;
    if (!Table) return;
    // Stand one metre behind the short rail, with feet at the bottom of the table.
    const FVector Extent = Table->GetScaledBoxExtent();
    const double HalfHeight = CastChecked<UCapsuleComponent>(GetDefault<ASnookerWalkPawn>()->GetRootComponent())
        ->GetUnscaledCapsuleHalfHeight();
    const FVector Start = Table->GetComponentLocation() - Table->GetForwardVector() * (Extent.X + 100)
        + FVector::UpVector * (HalfHeight - Extent.Z);
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    auto* Walker = World->SpawnActor<ASnookerWalkPawn>(Start, Table->GetComponentRotation(), Spawn);
    if (!Walker) return;
    Walker->PreviousView = PC->GetViewTarget();
    PC->Possess(Walker);
    if (PC->GetPawn() != Walker)
    {
        Walker->Destroy();
        return;
    }
    PC->SetViewTarget(Walker);
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
static FAutoConsoleCommandWithWorld LabWalkCommand(TEXT("Snooker.Lab.Walk"),
    TEXT("Toggle free walking in the physics lab."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&ASnookerWalkPawn::ToggleLabWalk));
#endif
