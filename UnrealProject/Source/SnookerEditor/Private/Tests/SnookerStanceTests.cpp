#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerStanceCalculator.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerWalkPawn.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseStanceCandidates final : public IAutomationLatentCommand
{
public:
    FExerciseStanceCandidates(FAutomationTestBase& InTest, bool bInLine) : Test(InTest), bLine(bInLine) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        auto* PC = World->GetFirstPlayerController();
        FString Error;
        if (!Test.TestTrue(TEXT("Lab and two-ball shot"), Lab && Physics && PC && Lab->GetWalkBlocker() &&
            Lab->StartPreset(TEXT("ball-collision"), Error))) return true;
        ASnookerWalkPawn::ToggleLabWalk(World);
        auto* Pawn = Cast<ASnookerWalkPawn>(PC->GetPawn());
        if (!Test.TestNotNull(TEXT("Walk pawn"), Pawn)) return true;
        const auto* Table = Lab->GetWalkBlocker();
        const auto* Capsule = CastChecked<UCapsuleComponent>(Pawn->GetRootComponent());
        const double Radius = Capsule->GetScaledCapsuleRadius();
        const double Height = Capsule->GetScaledCapsuleHalfHeight();
        const FTransform Start = Pawn->GetActorTransform();
        Snooker::PhysicsSnapshot Before, After;
        if (!Test.TestTrue(TEXT("Read service"), Physics->TryGetSnapshot(Before, Error))) return true;
        const auto Generate = [&](const FVector& Direction) {
            return FSnookerStanceCalculator::Generate(*Pawn, **Lab, Direction);
        };
        if (bLine)
        {
            const auto Meshes = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabBall"));
            const auto CueMeshes = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabCueBall"));
            if (!Test.TestTrue(TEXT("Displayed balls"), Meshes.Num() == 2 && CueMeshes.Num() == 1)) return true;
            const FVector Cue = CastChecked<UStaticMeshComponent>(CueMeshes[0])->GetComponentLocation();
            const FBox Bounds = Table->Bounds.GetBox();
            for (const FVector& Direction : {FVector::ForwardVector, -FVector::ForwardVector,
                FVector::RightVector, -FVector::RightVector, FVector(3, -2, 1), FVector(-2, 1, 0)})
            {
                const auto Candidates = Generate(Direction);
                Test.TestEqual(TEXT("Three positions including paths around the table"), Candidates.Num(), 3);
                double Previous = 0;
                for (const auto& Candidate : Candidates)
                {
                    const FVector Feet = Candidate.Feet;
                    const double Distance = FVector::Dist2D(Cue, Feet);
                    Test.TestTrue(TEXT("Behind cue, nearest first, facing along horizontal shot"),
                        Distance > Previous && (Cue - Feet).GetSafeNormal2D().Equals(Direction.GetSafeNormal2D(), 1.e-5) &&
                        Candidate.Facing.Vector().Equals(Direction.GetSafeNormal2D(), 1.e-5));
                    Previous = Distance;
                    Test.TestTrue(TEXT("Feet on walk plane, whole footprint outside table"),
                        FMath::IsNearlyEqual(Feet.Z, Start.GetLocation().Z - Height, 0.01) &&
                        FVector::Dist2D(Feet, Bounds.GetClosestPointTo(Feet)) > Radius);
                    for (auto* Component : Meshes)
                    {
                        const auto* Mesh = CastChecked<UStaticMeshComponent>(Component);
                        Test.TestTrue(TEXT("Clear of displayed ball"), FVector::Dist2D(Feet, Mesh->GetComponentLocation())
                            > Radius + Mesh->Bounds.BoxExtent.X);
                    }
                }
            }
            Test.TestTrue(TEXT("No horizontal shot"), Generate(FVector::ZeroVector).IsEmpty() &&
                Generate(FVector::UpVector).IsEmpty());
        }
        else
        {
            const FVector X = Table->GetForwardVector(), Y = Table->GetRightVector();
            const FVector Center = Table->GetComponentLocation();
            // An explicit ball at the edge of the footprint isolates the ball filter
            // from the table blocker. No live ball or display mesh is moved.
            TArray<FSphere> Balls = {FSphere(Center, 2.625)};
            const auto Query = [&]() {
                return FSnookerStanceCalculator::AlongLine(*Pawn, *Table, Center, X, Balls);
            };
            const auto Open = Query();
            if (!Test.TestEqual(TEXT("Open rail"), Open.Num(), 3)) return true;
            const FVector Near = Open[0].Feet + FVector::UpVector * Height;
            Balls.Emplace(Near + Y * (Radius + 1), 2.625);
            const auto Filtered = Query();
            Test.TestTrue(TEXT("Exclude only the position touching a ball"),
                Filtered.Num() == 2 && Filtered[0].Feet.Equals(Open[1].Feet) && Filtered[1].Feet.Equals(Open[2].Feet));

            AActor* Wall = World->SpawnActor<AActor>();
            auto* Box = NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);
            Box->InitBoxExtent(FVector(1, 1, 100));
            Box->SetWorldLocation(Near + Y * (Radius - 1));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Balls.Pop();
            const auto Blocked = Query();
            Test.TestTrue(TEXT("Capsule edge clips obstacle, other points remain"),
                Blocked.Num() == 2 && Blocked[0].Feet.Equals(Open[1].Feet) && Blocked[1].Feet.Equals(Open[2].Feet));
            Test.TestEqual(TEXT("Can still walk around to far rail"), Generate(-X).Num(), 3);
            Box->SetBoxExtent(FVector(1, 1000, 200));
            Box->SetWorldLocation(Center);
            Test.TestTrue(TEXT("Thin wall cuts both routes to unoccupied far rail"), Generate(-X).IsEmpty());
            Test.TestEqual(TEXT("Near rail remains reachable"), Generate(X).Num(), 3);
            Wall->Destroy();
        }
        Test.TestTrue(TEXT("Queries preserve pawn and serialized physics state"),
            Pawn->GetActorTransform().Equals(Start) && Physics->TryGetSnapshot(After, Error) &&
            Before.Serialize() == After.Serialize());
        if (bLine)
        {
            if (!Test.TestTrue(TEXT("Pocket shot"), Lab->StartPreset(TEXT("pocket"), Error))) return true;
            for (int32 Frame = 0; Frame < 600 && Lab->IsActorTickEnabled(); ++Frame) Lab->Tick(1.f / 60.f);
            Test.TestTrue(TEXT("No stance for potted cue ball"), Generate(FVector::ForwardVector).IsEmpty());
        }
        ASnookerWalkPawn::ToggleLabWalk(World);
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bLine;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerStanceCandidateTests, "Snooker.Interaction.INT006",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerStanceCandidateTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Line"), TEXT("Clearance")};
    Commands = Names;
}

bool FSnookerStanceCandidateTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseStanceCandidates(*this, Parameters == TEXT("Line")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
