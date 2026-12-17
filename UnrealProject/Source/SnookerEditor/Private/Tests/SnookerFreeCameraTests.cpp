#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerWalkPawn.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "SceneView.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseFreeCamera final : public IAutomationLatentCommand
{
public:
    FExerciseFreeCamera(FAutomationTestBase& InTest, FString InCase) : Test(InTest), Case(InCase) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        auto* PC = World->GetFirstPlayerController();
        const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        FString Error;
        Snooker::PhysicsSnapshot Before, After;
        if (!Test.TestTrue(TEXT("Live lab with two balls"), Lab && PC && PC->PlayerCameraManager && Physics &&
            Lab->StartPreset(TEXT("ball-collision"), Error) && Physics->TryGetSnapshot(Before, Error))) return true;
        AActor* Previous = PC->GetViewTarget();
        ASnookerWalkPawn::ToggleLabWalk(World);
        auto* Pawn = PC->GetPawn<ASnookerWalkPawn>();
        auto* Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
        if (!Test.TestTrue(TEXT("Walk view"), Pawn && Input && PC->GetViewTarget() == Pawn)) return true;
        auto* Camera = PC->PlayerCameraManager.Get();
        constexpr float Dt = 1.f / 60.f;
        const auto Step = [&](int32 Count = 1) {
            for (int32 Frame = 0; Frame < Count; ++Frame)
            {
                PC->TickActor(Dt, LEVELTICK_All, PC->PrimaryActorTick);
                Pawn->GetMovementComponent()->TickComponent(Dt, LEVELTICK_All, nullptr);
                Camera->UpdateCamera(Dt);
            }
        };
        const auto Key = [&](FKey Button, bool bDown) {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released,
                bDown ? 1.f : 0.f));
            Step();
        };
        const auto Press = [&](FKey Button) { Key(Button, true); Key(Button, false); };
        const auto Distance = [&]() { return FVector::Dist(Camera->GetCameraLocation(), Pawn->GetPawnViewLocation()); };
        const auto Centered = [&](const FVector& Point) {
            return Camera->GetCameraRotation().Vector().Equals((Point - Camera->GetCameraLocation()).GetSafeNormal(), 1.e-5);
        };

        Step();
        Test.TestTrue(TEXT("Start at eye looking at table center"), Distance() < 0.01 && Centered(Lab->GetActorLocation()));
        Press(EKeys::V);
        Test.TestTrue(TEXT("Continuous transition"), Distance() > 0 && Distance() < 150);
        Step(20);
        Test.TestTrue(TEXT("Pulled back along view ray"), FMath::IsNearlyEqual(Distance(), 150.0, 0.01) &&
            Centered(Lab->GetActorLocation()));
        if (Case == TEXT("Framing"))
        {
            // NullRHI has a 0x0 viewport. Project the actual PIE camera into the same
            // 16:9 frame as the offscreen game capture using the engine's projection path.
            const FIntRect FrameRect(0, 0, 1280, 720);
            FMinimalViewInfo View = Camera->GetCameraCacheView();
            View.AspectRatio = float(FrameRect.Width()) / FrameRect.Height();
            FMatrix ViewMatrix, Projection, ViewProjection;
            UGameplayStatics::CalculateViewProjectionMatricesFromMinimalView(View, TOptional<FMatrix>(),
                ViewMatrix, Projection, ViewProjection);
            Test.AddInfo(FString::Printf(TEXT("1280x720, view %s %s, FOV %.1f"),
                *View.Location.ToString(), *View.Rotation.ToString(), View.FOV));
            TSet<FPrimitiveComponentId> Hidden;
            PC->BuildHiddenComponentList(Camera->GetCameraLocation(), Hidden);
            const auto* Body = CastChecked<UPrimitiveComponent>(Pawn->GetRootComponent());
            Test.TestTrue(TEXT("Local body excluded from view"), Hidden.Contains(Body->GetPrimitiveSceneId()));
            const auto CheckGroup = [&](FName Tag, int32 Count) {
                const auto Meshes = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), Tag);
                Test.TestEqual(*Tag.ToString(), Meshes.Num(), Count);
                for (const auto* Component : Meshes)
                {
                    const auto* Mesh = CastChecked<UStaticMeshComponent>(Component);
                    const FVector Point = Mesh->GetComponentLocation();
                    const FString Name = Tag.ToString() + TEXT(" ") + Mesh->GetName();
                    Test.TestTrue(Name + TEXT(" is shown"), Mesh->IsVisible());
                    Test.TestFalse(Name + TEXT(" excluded by viewer"), Hidden.Contains(Mesh->GetPrimitiveSceneId()));
                    FVector2D Pixel = FVector2D::ZeroVector;
                    Test.TestTrue(Name + TEXT(" projects in front"),
                        FSceneView::ProjectWorldToScreen(Point, FrameRect, ViewProjection, Pixel));
                    Test.TestTrue(Name + TEXT(" inside viewport at ") + Pixel.ToString(),
                        Pixel.X > 0 && Pixel.X < FrameRect.Width() && Pixel.Y > 0 && Pixel.Y < FrameRect.Height());
                    FHitResult Hit;
                    const bool bBlocked = World->LineTraceSingleByChannel(Hit, Camera->GetCameraLocation(), Point,
                        ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(SnookerViewTest), false, Pawn));
                    Test.TestFalse(Name + TEXT(" blocked by ") + GetNameSafe(Hit.GetComponent()), bBlocked);
                }
            };
            CheckGroup(TEXT("LabCloth"), 1);
            CheckGroup(TEXT("LabBall"), 2);
            CheckGroup(TEXT("LabPocket"), 6);
            CheckGroup(TEXT("LabCushion"), 6);
            Key(EKeys::C, true);
            Press(EKeys::One);
            Key(EKeys::D, true);
            const auto Balls = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabCueBall"));
            if (!Test.TestEqual(TEXT("Cue ball"), Balls.Num(), 1)) return true;
            const FVector Cue = CastChecked<UStaticMeshComponent>(Balls[0])->GetComponentLocation();
            const FVector Start = Pawn->GetActorLocation();
            for (int32 Frame = 0; Frame < 30; ++Frame)
            {
                Step();
                Test.TestTrue(TEXT("Crouch-walk with centered cue ball"), Pawn->IsCrouched() &&
                    Centered(Cue) && FMath::IsNearlyEqual(Distance(), 150.0, 0.01));
            }
            Test.TestTrue(TEXT("Moved around the target"), FVector::Dist2D(Start, Pawn->GetActorLocation()) > 30);
            Key(EKeys::D, false);
            Key(EKeys::C, false);
            Press(EKeys::V);
            Step(20);
            Test.TestTrue(TEXT("Eye view retains lock"), Distance() < 0.01 && Centered(Cue));
        }
        else if (Case == TEXT("Collision"))
        {
            Press(EKeys::Two);
            const auto Balls = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabObjectBall"));
            if (!Test.TestEqual(TEXT("Object ball"), Balls.Num(), 1)) return true;
            const FVector Target = CastChecked<UStaticMeshComponent>(Balls[0])->GetComponentLocation();
            const FVector Eye = Pawn->GetPawnViewLocation();
            AActor* Wall = World->SpawnActor<AActor>();
            auto* Box = NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);
            Box->InitBoxExtent(FVector(1, 200, 200));
            Box->SetWorldLocation(Eye - FVector(60, 0, 0));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Step();
            const double Shortened = Distance();
            Test.TestTrue(TEXT("Thin wall retracts immediately, clears near plane and preserves lock"),
                Shortened > 30 && Camera->GetCameraLocation().X >= Eye.X - 49 && Centered(Target) &&
                !World->LineTraceTestByChannel(Camera->GetCameraLocation(), Target, ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(SnookerWallTest), false, Pawn)));
            Wall->Destroy();
            Step();
            Test.TestTrue(TEXT("Recover gradually"), Distance() > Shortened && Distance() < 150 && Centered(Target));
            Step(20);
            Test.TestTrue(TEXT("Restore full view"), FMath::IsNearlyEqual(Distance(), 150.0, 0.01) && Centered(Target));
            Press(EKeys::Q);
            Key(EKeys::C, true);
            PC->SetControlRotation(FRotator(25, 180, 0));
            Step();
            const auto* Table = Lab->GetWalkBlocker();
            Test.TestTrue(TEXT("Crouched reverse view cannot cross the table"), Pawn->IsCrouched() &&
                Distance() > 50 && Distance() < 150 && Camera->GetCameraLocation().X <= Table->Bounds.GetBox().Min.X - 10);
            Key(EKeys::C, false);
        }
        else
        {
            for (double Limit : {-75.0, 25.0})
            {
                PC->SetControlRotation(FRotator(Limit < 0 ? -88 : 88, 170, 0));
                Step();
                Test.TestTrue(TEXT("Bound both view and input pitch"),
                    FMath::IsNearlyEqual(Camera->GetCameraRotation().GetNormalized().Pitch, Limit, 0.01) &&
                    FMath::IsNearlyEqual(PC->GetControlRotation().GetNormalized().Pitch, Limit, 0.01));
            }
            PC->SetControlRotation(FRotator(0, 179, 0));
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 12.f, 1));
            Step();
            Test.TestTrue(TEXT("Yaw passes through 180 degrees"), Camera->GetCameraRotation().GetNormalized().Yaw < 0);
            Press(EKeys::One);
            Test.TestTrue(TEXT("Enter approach"), Pawn->GetInteraction().TryAction(ESnookerPlayerAction::Approach));
            Press(EKeys::V);
            Step(20);
            Test.TestTrue(TEXT("No free camera outside observation"), Distance() < 0.01);
            Test.TestTrue(TEXT("Cancel approach"), Pawn->GetInteraction().TryAction(ESnookerPlayerAction::Cancel));
            Step(20);
            Test.TestTrue(TEXT("Ignored toggle in approach"), FMath::IsNearlyEqual(Distance(), 150.0, 0.01));
        }
        ASnookerWalkPawn::ToggleLabWalk(World);
        Test.TestTrue(TEXT("Restore lab view and clear viewer exclusions"), PC->GetViewTarget() == Previous &&
            !PC->HiddenActors.Contains(Pawn));
        Test.TestTrue(TEXT("Camera inputs preserve world snapshot"),
            Physics->TryGetSnapshot(After, Error) && Before.Serialize() == After.Serialize());
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Case;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerFreeCameraTests, "Snooker.Presentation.PRE001",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerFreeCameraTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Framing"), TEXT("Collision"), TEXT("Limits")};
    Commands = Names;
}

bool FSnookerFreeCameraTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseFreeCamera(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
