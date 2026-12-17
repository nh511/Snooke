#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerWalkPawn.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "Camera/PlayerCameraManager.h"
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
class FExerciseApproach final : public IAutomationLatentCommand
{
public:
    FExerciseApproach(FAutomationTestBase& InTest, FString InCase) : Test(InTest), Case(InCase) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        auto* PC = World->GetFirstPlayerController();
        const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        FString Error;
        if (!Test.TestTrue(TEXT("Live two-ball preset"), Lab && PC && PC->PlayerCameraManager && Physics &&
            Lab->StartPreset(TEXT("ball-collision"), Error))) return true;
        ASnookerWalkPawn::ToggleLabWalk(World);
        auto* Pawn = PC->GetPawn<ASnookerWalkPawn>();
        auto* Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
        if (!Test.TestTrue(TEXT("Local walk camera"), Pawn && Input && PC->GetViewTarget() == Pawn)) return true;
        auto* Camera = PC->PlayerCameraManager.Get();
        auto& Interaction = Pawn->GetInteraction();
        const float Dt = Case == TEXT("Orbit") ? 1.f / 120.f : 1.f / 60.f;
        const auto Step = [&]() {
            PC->TickActor(Dt, LEVELTICK_All, PC->PrimaryActorTick);
            Pawn->GetMovementComponent()->TickComponent(Dt, LEVELTICK_All, nullptr);
            Camera->UpdateCamera(Dt);
        };
        const auto Press = [&](FKey Key) {
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f));
            Step();
            Input->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f));
            Step();
        };
        Step();
        Press(EKeys::Two);
        Press(EKeys::E);
        Test.TestTrue(TEXT("Never enter on moving balls"), Interaction.GetState() == ESnookerPlayerState::Observe);
        for (int32 I = 0; I < 1200 && Lab->IsActorTickEnabled(); ++I) Lab->Tick(1.f / 60.f);
        bool bSettled = false;
        Snooker::PhysicsSnapshot Before, After;
        if (!Test.TestTrue(TEXT("Settled snapshot"), Physics->TryIsSettled(bSettled, Error) && bSettled &&
            Physics->TryGetSnapshot(Before, Error))) return true;
        const auto Cues = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabCueBall"));
        const auto Targets = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabObjectBall"));
        if (!Test.TestTrue(TEXT("Both balls present"), Cues.Num() == 1 && Targets.Num() == 1)) return true;
        const auto* Cue = CastChecked<UStaticMeshComponent>(Cues[0]);
        const auto* Target = CastChecked<UStaticMeshComponent>(Targets[0]);
        const FVector White = Cue->GetComponentLocation(), Red = Target->GetComponentLocation();
        if (Case == TEXT("Orbit"))
        {
            const FVector Offset = Pawn->GetActorLocation() - Lab->GetActorLocation();
            Pawn->SetActorLocation(Lab->GetActorLocation() + FVector(-Offset.X, 25, Offset.Z));
        }
        Step();
        if (Case != TEXT("Entry"))
        {
            Press(EKeys::V);
            for (int32 I = 0; I < 45; ++I) Step();
        }
        const FTransform Body = Pawn->GetActorTransform();
        const FVector Start = Camera->GetCameraLocation();
        const FRotator Heading = Camera->GetCameraRotation();
        Test.AddInfo(FString::Printf(TEXT("Start %s, cue %s, object %s"), *Start.ToString(),
            *White.ToString(), *Red.ToString()));
        FVector Previous = Start;
        FRotator Last = Heading;
        double MaxTravel = 0, MaxTurn = 0;
        const auto CheckFrame = [&]() {
            FMinimalViewInfo View = Camera->GetCameraCacheView();
            MaxTravel = FMath::Max(MaxTravel, FVector::Dist(Previous, View.Location));
            MaxTurn = FMath::Max(MaxTurn, FMath::RadiansToDegrees(Last.Quaternion().AngularDistance(View.Rotation.Quaternion())));
            Previous = View.Location;
            Last = View.Rotation;
            View.AspectRatio = 16.f / 9.f;
            FMatrix ViewMatrix, Projection, ViewProjection;
            UGameplayStatics::CalculateViewProjectionMatricesFromMinimalView(View, TOptional<FMatrix>(),
                ViewMatrix, Projection, ViewProjection);
            FVector2D Pixels[2];
            int32 Index = 0;
            for (const auto* Ball : {Cue, Target})
            {
                const FVector Center = Ball->GetComponentLocation();
                if (!Ball->IsVisible() || World->LineTraceTestByChannel(View.Location, Center, ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(SnookerApproachTest), false, Pawn))) return false;
                const double Radius = Ball->Bounds.BoxExtent.GetMax();
                const FVector Right = View.Rotation.RotateVector(FVector::RightVector) * Radius;
                const FVector Up = View.Rotation.RotateVector(FVector::UpVector) * Radius;
                for (const FVector& Point : {Center + Right, Center - Right, Center + Up, Center - Up, Center})
                {
                    FVector2D& Pixel = Pixels[Index];
                    if (!FSceneView::ProjectWorldToScreen(Point, FIntRect(0, 0, 1280, 720), ViewProjection, Pixel) ||
                        Pixel.X <= 0 || Pixel.X >= 1280 || Pixel.Y <= 0 || Pixel.Y >= 720) return false;
                }
                ++Index;
            }
            return FVector2D::Distance(Pixels[0], Pixels[1]) > 3.0;
        };
        Test.TestTrue(TEXT("Both balls initially visible"), CheckFrame());
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f));
        Step();
        if (!Test.TestTrue(TEXT("E begins continuous approach"), Interaction.GetState() == ESnookerPlayerState::Approach &&
            CheckFrame() && MaxTravel < 1.0 && MaxTurn < 0.5)) return true;
        Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f));
        const bool bCancel = Case == TEXT("Cancel");
        for (int32 Frame = 1; Frame <= FMath::CeilToInt(2.f / Dt); ++Frame)
        {
            if (bCancel && Frame == 15)
            {
                Test.TestTrue(TEXT("Moved part way before cancel"), FVector::Dist(Previous, Start) > 1);
                Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q, IE_Pressed, 1.f));
            }
            if (bCancel && Frame == 16)
                Input->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q, IE_Released, 0.f));
            Step();
            if (!Test.TestTrue(FString::Printf(TEXT("Pair in frame %d"), Frame), CheckFrame())) return true;
        }
        Test.AddInfo(FString::Printf(TEXT("End %s, max step %.3f cm, %.3f degrees"), *Previous.ToString(), MaxTravel, MaxTurn));
        Test.TestTrue(TEXT("Bound translation and rotation each frame"), MaxTravel < 1000 * Dt && MaxTurn < 250 * Dt);
        Test.TestTrue(TEXT("Camera only"), Body.Equals(Pawn->GetActorTransform()) &&
            Physics->TryGetSnapshot(After, Error) && Before.Serialize() == After.Serialize());
        if (bCancel)
        {
            Test.TestTrue(TEXT("Restore original wide lock"), Interaction.GetState() == ESnookerPlayerState::Observe &&
                Start.Equals(Previous, 0.01) && Last.Equals(Heading, 0.01));
            Press(EKeys::E);
            Test.TestTrue(TEXT("Can re-enter"), Interaction.GetState() == ESnookerPlayerState::Approach);
            if (!Test.TestTrue(TEXT("Replace preset"), Lab->StartPreset(TEXT("single-ball"), Error))) return true;
            Step();
            Test.TestTrue(TEXT("Drop stale pair"), Interaction.GetState() == ESnookerPlayerState::FreeWalk);
        }
        else
        {
            const FVector Line = (Red - White).GetSafeNormal2D();
            Test.TestTrue(TEXT("Above and behind white, facing along the shot"),
                Previous.Z > White.Z && (White - Previous).GetSafeNormal2D().Equals(Line, 1.e-5) &&
                Last.Vector().GetSafeNormal2D().Equals(Line, 1.e-5) && FVector::Dist2D(White, Previous) <= 100.01);
            Test.TestTrue(TEXT("Only an explicit action confirms stance"),
                Interaction.TryAction(ESnookerPlayerAction::ConfirmStance));
            Step();
            Test.TestTrue(TEXT("No cut on confirmation"), Previous.Equals(Camera->GetCameraLocation(), 0.01) &&
                Last.Equals(Camera->GetCameraRotation(), 0.01));
        }
        ASnookerWalkPawn::ToggleLabWalk(World);
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Case;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerApproachCameraTests, "Snooker.Presentation.PRE002",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerApproachCameraTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Entry"), TEXT("Orbit"), TEXT("Cancel")};
    Commands = Names;
}

bool FSnookerApproachCameraTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseApproach(*this, Parameters));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
