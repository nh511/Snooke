#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerStanceCalculator.h"
#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerWalkPawn.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FExerciseReachability final : public IAutomationLatentCommand
{
public:
    FExerciseReachability(FAutomationTestBase& InTest, bool bInObstacles)
        : Test(InTest), bObstacles(bInObstacles) {}

    virtual bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestTrue(TEXT("Live PIE"), World && World->WorldType == EWorldType::PIE)) return true;
        TActorIterator<ASnookerPhysicsLab> Lab(World);
        const auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        auto* PC = World->GetFirstPlayerController();
        FString Error;
        if (!Test.TestTrue(TEXT("Live two-ball setup"), Lab && Physics && PC && Lab->GetWalkBlocker() &&
            Lab->StartPreset(TEXT("ball-collision"), Error))) return true;
        ASnookerWalkPawn::ToggleLabWalk(World);
        auto* Pawn = Cast<ASnookerWalkPawn>(PC->GetPawn());
        if (!Test.TestNotNull(TEXT("Walking"), Pawn)) return true;

        using EReason = ESnookerStanceFailure;
        const FTransform Start = Pawn->GetActorTransform();
        const auto* Table = Lab->GetWalkBlocker();
        const FVector X = Table->GetForwardVector(), Y = Table->GetRightVector();
        const auto Check = [&](const TCHAR* Label, const FVector& Direction, EReason Expected, int32 Index = 0)
        {
            Snooker::PhysicsSnapshot Before, After;
            if (!Test.TestTrue(TEXT("Read live state"), Physics->TryGetSnapshot(Before, Error))) return;
            const auto Points = FSnookerStanceCalculator::Generate(*Pawn, **Lab, Direction);
            const auto Result = FSnookerStanceCalculator::CheckReachability(*Pawn, **Lab, Direction);
            Test.TestEqual(Label, static_cast<int32>(Result.Failure), static_cast<int32>(Expected));
            if (Expected == EReason::None)
            {
                Test.TestTrue(TEXT("Nearest feasible INT-006 feet and facing"), Points.IsValidIndex(Index) &&
                    Result.IsReachable() && Result.Candidate->Feet.Equals(Points[Index].Feet) &&
                    Result.Candidate->Facing.Equals(Points[Index].Facing));
            }
            else
            {
                Test.TestFalse(TEXT("No fallback transform on failure"), Result.IsReachable());
                if (Expected != EReason::InvalidDirection && Expected != EReason::NoCueBall &&
                    Expected != EReason::NoWalkableCandidate)
                    Test.TestTrue(TEXT("Walkable but pose is impossible"), !Points.IsEmpty());
            }
            Test.TestTrue(TEXT("Never move the pawn across the table or change physics"),
                Pawn->GetActorTransform().Equals(Start) && Physics->TryGetSnapshot(After, Error) &&
                Before.Serialize() == After.Serialize());
        };

        if (!bObstacles)
        {
            Check(TEXT("Near short rail"), X, EReason::None);
            Check(TEXT("Long rail"), Y, EReason::None);
            Check(TEXT("No shot line"), FVector::ZeroVector, EReason::InvalidDirection);
            Check(TEXT("Vertical shot"), FVector::UpVector, EReason::InvalidDirection);
            Check(TEXT("Object ball behind cue obstructs shaft"), -X, EReason::CueBlocked);
            Check(TEXT("Diagonal stretches bridge arm too far"), X * 0.5 + Y, EReason::ArmOutOfReach);
            if (!Test.TestTrue(TEXT("Clear shaft"), Lab->StartPreset(TEXT("single-ball"), Error))) return true;
            Check(TEXT("Far side is walkable but grip is beyond hips"), -X, EReason::GripOutOfRange);
            if (!Test.TestTrue(TEXT("Pocket setup"), Lab->StartPreset(TEXT("pocket"), Error))) return true;
            Check(TEXT("Bridge over middle pocket"), -Y, EReason::BridgeUnsupported);
            for (int32 Frame = 0; Frame < 600 && Lab->IsActorTickEnabled(); ++Frame) Lab->Tick(1.f / 60.f);
            Check(TEXT("Cue ball potted"), X, EReason::NoCueBall);
        }
        else
        {
            const auto Cues = Lab->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabCueBall"));
            if (!Test.TestEqual(TEXT("Displayed cue ball"), Cues.Num(), 1)) return true;
            const FVector Cue = CastChecked<UStaticMeshComponent>(Cues[0])->GetComponentLocation();
            AActor* Obstacle = World->SpawnActor<AActor>();
            auto* Box = NewObject<UBoxComponent>(Obstacle);
            Obstacle->SetRootComponent(Box);
            Box->InitBoxExtent(FVector(1));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Cue - X * 25 + Y * 4);
            Box->RegisterComponent();
            Check(TEXT("Palm grazes obstacle away from cue axis"), X, EReason::BridgeBlocked);
            Box->SetWorldLocation(Cue - X * 59 - Y * 8 + FVector::UpVector * 13);
            Check(TEXT("Bridge forearm blocked above cloth"), X, EReason::ArmBlocked);
            Box->SetWorldLocation(Cue - X * 94 + FVector::UpVector * 24);
            Check(TEXT("Leaning body blocked"), X, EReason::BodyBlocked);
            Box->SetBoxExtent(FVector(1, 1000, 200));
            Box->SetWorldLocation(Table->GetComponentLocation());
            Check(TEXT("No route to far side"), -X, EReason::NoWalkableCandidate);
            Box->SetBoxExtent(FVector(1));
            if (!Test.TestTrue(TEXT("Pocket setup"), Lab->StartPreset(TEXT("pocket"), Error))) return true;
            const FVector Direction = (X * 0.78 - Y * 0.62).GetSafeNormal();
            const auto Points = FSnookerStanceCalculator::Generate(*Pawn, **Lab, Direction);
            if (!Test.TestEqual(TEXT("Open diagonal"), Points.Num(), 3)) return true;
            Box->SetWorldLocation(Points[0].Feet + Direction * 54 + FVector::UpVector * 112);
            Check(TEXT("Only first shoulder position blocked"), Direction, EReason::None, 1);
            Obstacle->Destroy();
        }
        ASnookerWalkPawn::ToggleLabWalk(World);
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bObstacles;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FSnookerReachabilityTests, "Snooker.Interaction.INT007",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FSnookerReachabilityTests::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    Names = {TEXT("Reach"), TEXT("Obstacles")};
    Commands = Names;
}

bool FSnookerReachabilityTests::RunTest(const FString& Parameters)
{
    if (!AutomationOpenMap(TEXT("/Game/Snooker/Maps/Map_PhysicsLab"), true)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FExerciseReachability(*this, Parameters == TEXT("Obstacles")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
