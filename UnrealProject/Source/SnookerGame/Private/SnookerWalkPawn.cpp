#include "SnookerWalkPawn.h"
#include "SnookerObservationComponent.h"
#include "SnookerPhysicsLab.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float StandingHalfHeight = 87.5f;
constexpr float CrouchedHalfHeight = 60.f;
constexpr float EyeBelowTop = 12.5f;
constexpr float StandingSpeed = 180.f;
constexpr float CrouchedSpeed = 90.f;
}

USnookerWalkMovement::USnookerWalkMovement()
{
    MaxSpeed = StandingSpeed;
    Acceleration = 900.f;
    Deceleration = 1200.f;
    SetPlaneConstraintNormal(FVector::UpVector);
    SetPlaneConstraintEnabled(true);
}

void USnookerWalkMovement::ApplyControlInputToVelocity(float DeltaTime)
{
    auto* Walker = CastChecked<ASnookerWalkPawn>(PawnOwner);
    Walker->UpdateStance();
    const auto& Permissions = Walker->GetInteraction().GetPermissions();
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
    Capsule->InitCapsuleSize(32.f, StandingHalfHeight);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Capsule->SetGenerateOverlapEvents(false);
    Capsule->SetCanEverAffectNavigation(false);
    BaseEyeHeight = StandingHalfHeight - EyeBelowTop;

    Movement = CreateDefaultSubobject<USnookerWalkMovement>(TEXT("WalkMovement"));
    Movement->SetUpdatedComponent(Capsule);
    Observation = CreateDefaultSubobject<USnookerObservationComponent>(TEXT("Observation"));

    static ConstructorHelpers::FObjectFinder<UInputAction> MoveAsset(TEXT("/Game/Snooker/Data/Input/IA_Move.IA_Move"));
    static ConstructorHelpers::FObjectFinder<UInputAction> LookAsset(TEXT("/Game/Snooker/Data/Input/IA_Look.IA_Look"));
    static ConstructorHelpers::FObjectFinder<UInputAction> CrouchAsset(TEXT("/Game/Snooker/Data/Input/IA_Crouch.IA_Crouch"));
    static ConstructorHelpers::FObjectFinder<UInputAction> CancelAsset(TEXT("/Game/Snooker/Data/Input/IA_Cancel.IA_Cancel"));
    CancelAction = CancelAsset.Object;
    MoveAction = MoveAsset.Object;
    LookAction = LookAsset.Object;
    CrouchAction = CrouchAsset.Object;
}

void ASnookerWalkPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    auto* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASnookerWalkPawn::Move);
    Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASnookerWalkPawn::Look);
    Input->BindActionValue(CrouchAction);
    Input->BindAction(CancelAction, ETriggerEvent::Started, Observation.Get(), &USnookerObservationComponent::Cancel);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
    for (const FKey& Key : {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four})
        Input->BindDebugKey(Key, IE_Pressed, this, &ASnookerWalkPawn::Observe, false);
#endif
}

void ASnookerWalkPawn::Observe(FKey Key, FInputActionValue)
{
    if (Key == EKeys::One) Observation->SelectNext(TEXT("LabCueBall"));
    else if (Key == EKeys::Two) Observation->SelectNext(TEXT("LabObjectBall"));
    else if (Key == EKeys::Three) Observation->SelectNext(TEXT("LabPocket"));
    else if (Key == EKeys::Four) Observation->SelectNext(TEXT("LabCushion"));
}

void ASnookerWalkPawn::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    // Resolve after movement and stance changes. Keep walking and unlocked look on this heading.
    if (Controller && Observation->UpdateView(OutResult.Location, OutResult.Rotation))
        Controller->SetControlRotation(OutResult.Rotation);
}

void ASnookerWalkPawn::UpdateStance()
{
    const auto* Input = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Input || !EnumHasAnyFlags(Interaction.GetPermissions().Adjustments, ESnookerAdjustment::Stance)) return;
    const bool bWantCrouch = Input->GetBoundActionValue(CrouchAction).Get<bool>();
    if (bCrouched == bWantCrouch) return;

    auto* Capsule = CastChecked<UCapsuleComponent>(GetRootComponent());
    const float HalfHeight = bWantCrouch ? CrouchedHalfHeight : StandingHalfHeight;
    const float ScaledHeight = HalfHeight * Capsule->GetShapeScale();
    const FVector Center = GetActorLocation() + FVector::UpVector * (ScaledHeight - Capsule->GetScaledCapsuleHalfHeight());
    // Keep the feet fixed. Only expand after checking the full standing volume.
    if (!bWantCrouch && GetWorld()->OverlapBlockingTestByChannel(Center, Capsule->GetComponentQuat(),
        Capsule->GetCollisionObjectType(), FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), ScaledHeight),
        FCollisionQueryParams(SCENE_QUERY_STAT(SnookerStand), false, this),
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()))) return;

    // The smaller capsule stays inside the standing volume throughout the change.
    if (bWantCrouch) Capsule->SetCapsuleHalfHeight(HalfHeight);
    SetActorLocation(Center);
    if (!bWantCrouch) Capsule->SetCapsuleHalfHeight(HalfHeight);
    bCrouched = bWantCrouch;
    BaseEyeHeight = HalfHeight - EyeBelowTop;
    Movement->MaxSpeed = bCrouched ? CrouchedSpeed : StandingSpeed;
    Movement->Velocity = Movement->Velocity.GetClampedToMaxSize(Movement->MaxSpeed);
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
    if (Observation->HasTarget() || Permissions.Camera != ESnookerControl::Player ||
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
    Walker->Observation->SetLab(*Lab);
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
