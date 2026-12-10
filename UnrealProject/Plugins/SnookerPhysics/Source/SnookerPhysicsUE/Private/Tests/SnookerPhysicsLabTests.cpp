#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "SnookerPhysicsLab.h"
#include "SnookerPhysicsSubsystem.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/StringOutputDevice.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "UObject/Package.h"

namespace
{
constexpr TCHAR LabPackage[] = TEXT("/Game/Snooker/Maps/Map_PhysicsLab");
using EEvent = Snooker::PhysicsEventKind;

// Reference files are optional for interactive Editor runs. The acceptance driver supplies
// a fresh CLI reference for every input, the final snapshot and the entire ordered event stream.
void CheckReference(FAutomationTestBase& Test, const FString& Root, const FString& RelativePath,
    const FString& Actual)
{
    if (Root.IsEmpty()) return;
    FString Expected;
    if (Test.TestTrue(TEXT("Read CLI ") + RelativePath,
        FFileHelper::LoadFileToString(Expected, *FPaths::Combine(Root, RelativePath))))
    {
        auto Normalize = [](const FString& Text) { return Text.Replace(TEXT("\r\n"), TEXT("\n")).TrimEnd(); };
        Test.TestTrue(TEXT("Matches CLI ") + RelativePath, Normalize(Actual) == Normalize(Expected));
    }
}

bool CheckWorld(FAutomationTestBase& Test, UWorld& World, ASnookerPhysicsLab& Lab, const FString& Reference)
{
    const auto Package = UWorld::StripPIEPrefixFromPackageName(World.GetPackage()->GetName(), World.StreamingLevelsPrefix);
    if (!Test.TestTrue(TEXT("Play in the saved lab map"), World.WorldType == EWorldType::PIE && Package == LabPackage))
        return false;
    const auto* Mode = Cast<ASnookerPhysicsLabGameMode>(World.GetAuthGameMode());
    const auto* Player = World.GetFirstPlayerController();
    if (!Test.TestNotNull(TEXT("Map selects the lab game mode"), Mode) ||
        !Test.TestNotNull(TEXT("Local PIE player"), Player)) return false;
    Test.TestNull(TEXT("Lab game mode has no HUD class"), Mode->HUDClass.Get());
    Test.TestNull(TEXT("Lab game mode has no pawn class"), Mode->DefaultPawnClass.Get());
    Test.TestNull(TEXT("No player HUD"), Player->GetHUD());
    const auto* Camera = Cast<ACameraActor>(Player->GetViewTarget());
    if (Test.TestNotNull(TEXT("Player sees the table camera"), Camera))
        Test.TestEqual(TEXT("Lab camera auto-activates for player zero"), Camera->GetAutoActivatePlayerIndex(), 0);

    auto CountMeshes = [&](const TCHAR* Tag) {
        return Lab.GetComponentsByTag(UStaticMeshComponent::StaticClass(), FName(Tag)).Num();
    };
    Test.TestEqual(TEXT("One cloth surface"), CountMeshes(TEXT("LabCloth")), 1);
    Test.TestEqual(TEXT("Six rail faces and twelve transitions"), CountMeshes(TEXT("LabRail")), 18);
    Test.TestEqual(TEXT("Six pocket mouths"), CountMeshes(TEXT("LabPocket")), 6);
    TInlineComponentArray<UStaticMeshComponent*> TableMeshes(&Lab);
    for (auto* Mesh : TableMeshes)
    {
        Test.TestTrue(TEXT("Registered display mesh"), Mesh->IsRegistered() && Mesh->GetStaticMesh() != nullptr);
        Test.TestTrue(TEXT("Display mesh cannot simulate contacts"), !Mesh->IsSimulatingPhysics() &&
            Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
    }
    CheckReference(Test, Reference, TEXT("parameters.bundle"), Lab.BundleText);
    Test.TestEqual(TEXT("Four embedded snapshots"), Lab.InitialSnapshots.Num(), 4);
    Test.TestEqual(TEXT("Four embedded shots"), Lab.ShotInputs.Num(), 4);
    return true;
}

void CheckBallDisplay(FAutomationTestBase& Test, ASnookerPhysicsLab& Lab, const Snooker::PhysicsSnapshot& Snapshot)
{
    const auto Meshes = Lab.GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("LabBall"));
    Test.TestEqual(TEXT("Exactly one display mesh per current ball"), Meshes.Num(), static_cast<int32>(Snapshot.Balls.size()));
    for (std::size_t Index = 0; Index < Snapshot.Balls.size(); ++Index)
    {
        const auto& Ball = Snapshot.Balls[Index];
        const FName Id(*FString::Printf(TEXT("Ball%u"), Ball.Id));
        auto* const* Found = Meshes.FindByPredicate([&](const UActorComponent* Mesh) { return Mesh->ComponentHasTag(Id); });
        if (!Test.TestTrue(TEXT("Find current ball by ID"), Found != nullptr)) continue;
        const auto* Mesh = CastChecked<UStaticMeshComponent>(*Found);
        const auto& P = Ball.PositionMeters;
        Test.TestTrue(TEXT("Display follows SI snapshot in table-local centimeters"),
            Mesh->GetRelativeLocation().Equals(FVector(P.X, -P.Y, P.Z) * 100.0, 1.e-4));
        const bool Potted = Index < Snapshot.PocketStates.size() &&
            Snapshot.PocketStates[Index].State == Snooker::PocketState::Potted;
        Test.TestTrue(TEXT("Only unpotted balls are visible"), (Mesh->GetVisibleFlag() && !Mesh->bHiddenInGame) == !Potted);
        Test.TestTrue(TEXT("Ball is a registered collision-free mesh"), Mesh->IsRegistered() && Mesh->GetStaticMesh() &&
            !Mesh->IsSimulatingPhysics() && Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
    }
}

class FRunLabPreset final : public IAutomationLatentCommand
{
public:
    FRunLabPreset(FAutomationTestBase& InTest, const TCHAR* InName, const FString& InReference)
        : Test(InTest), Name(InName), Reference(InReference) {}

    bool Update() override
    {
        UWorld* World = AutomationCommon::GetAnyGameWorld();
        if (!Test.TestNotNull(TEXT("PIE world"), World)) return true;
        TActorIterator<ASnookerPhysicsLab> It(World);
        if (!Test.TestTrue(TEXT("Lab actor loaded from disk"), static_cast<bool>(It))) return true;
        ASnookerPhysicsLab& Lab = **It;
        ++It;
        if (!Test.TestFalse(TEXT("Only one lab actor"), static_cast<bool>(It))) return true;
        auto* Physics = World->GetSubsystem<USnookerPhysicsSubsystem>();
        if (!Test.TestNotNull(TEXT("World has a physics service adapter"), Physics)) return true;

        FString Error;
        Snooker::PhysicsSnapshot Snapshot;
        if (!bSubmitted)
        {
            if (Name == TEXT("single-ball") && !CheckWorld(Test, *World, Lab, Reference)) return true;
            const auto* Initial = Lab.InitialSnapshots.Find(Name);
            const auto* Shot = Lab.ShotInputs.Find(Name);
            if (!Test.TestNotNull(Name + TEXT(" saved initial snapshot"), Initial) ||
                !Test.TestNotNull(Name + TEXT(" saved shot"), Shot)) return true;
            CheckReference(Test, Reference, Name / TEXT("initial.snapshot"), *Initial);
            CheckReference(Test, Reference, Name / TEXT("shot.input"), *Shot);

            FStringOutputDevice Console;
            if (!Test.TestTrue(Name + TEXT(" command is registered"), IConsoleManager::Get().ProcessUserConsoleInput(
                *(TEXT("Snooker.Lab.Preset ") + Name), Console, World)) ||
                !Test.TestTrue(TEXT("Read new shot"), Physics->TryGetSnapshot(Snapshot, Error))) return true;
            Test.TestTrue(TEXT("Command starts a fresh shot"), Snapshot.StepIndex == 0 && Snapshot.EventCount == 1 &&
                Snapshot.Phase == Snooker::ESnapshotPhase::DuringStep && Lab.IsActorTickEnabled());
            Test.TestEqual(Name + TEXT(" starting ball count"), static_cast<int32>(Snapshot.Balls.size()),
                Name == TEXT("ball-collision") ? 2 : 1);
            CheckBallDisplay(Test, Lab, Snapshot);
            if (Name == TEXT("ball-collision"))
            {
                IConsoleManager::Get().ProcessUserConsoleInput(TEXT("Snooker.Lab.Preset invalid-preset"), Console, World);
                Snooker::PhysicsSnapshot After;
                Test.TestTrue(TEXT("An unknown preset preserves the active collision shot"), Physics->TryGetSnapshot(After, Error) &&
                    Snapshot.Serialize() == After.Serialize() && Lab.IsActorTickEnabled());
            }
            bSubmitted = true;
            Deadline = FPlatformTime::Seconds() + 90.0;
            return false;
        }
        // Let the real actor tick in the PIE world. The test only reads the core's results.
        if (Lab.IsActorTickEnabled())
        {
            if (FPlatformTime::Seconds() < Deadline) return false;
            Test.AddError(Name + TEXT(" timed out waiting for the map to finish the shot"));
            return true;
        }
        bool Settled = false;
        Snooker::PhysicsFault Fault;
        std::vector<Snooker::PhysicsEvent> Events;
        if (!Test.TestTrue(Name + TEXT(" settled without PhysicsFault"),
            Physics->TryGetFault(Fault, Error) && Fault.Code == Snooker::PhysicsFaultCode::None &&
            Physics->TryIsSettled(Settled, Error) && Settled) ||
            !Test.TestTrue(TEXT("Read settled snapshot and events"),
                Physics->TryGetSnapshot(Snapshot, Error) && Physics->TryGetEvents(Events, Error))) return true;
        CheckBallDisplay(Test, Lab, Snapshot);
        Test.TestTrue(TEXT("Shot advanced through the core"), Snapshot.StepIndex > 0 && Snapshot.Phase == Snooker::ESnapshotPhase::AfterShot);
        Test.TestTrue(TEXT("Event stream begins at the cue and ends at rest"), !Events.empty() &&
            Events.front().Kind == EEvent::CueStrike && Events.back().Kind == EEvent::ShotSettled);
        TSet<EEvent> Kinds;
        FString EventText;
        for (const auto& Event : Events)
        {
            Kinds.Add(Event.Kind);
            EventText += UTF8_TO_TCHAR(Event.Serialize().c_str());
            EventText += TEXT("\n");
        }
        if (Name == TEXT("single-ball"))
            Test.TestTrue(TEXT("Single ball settles freely"), Kinds.Contains(EEvent::BallSettled) &&
                !Kinds.Contains(EEvent::BallBall) && !Kinds.Contains(EEvent::Cushion) && !Kinds.Contains(EEvent::MouthEntered));
        else if (Name == TEXT("ball-collision")) Test.TestTrue(TEXT("Ball-ball impact"), Kinds.Contains(EEvent::BallBall));
        else if (Name == TEXT("cushion")) Test.TestTrue(TEXT("Rail rebound"), Kinds.Contains(EEvent::Cushion));
        else Test.TestTrue(TEXT("Entered mouth, contacted pocket and potted"), Kinds.Contains(EEvent::MouthEntered) &&
            Kinds.Contains(EEvent::PocketContact) && Kinds.Contains(EEvent::Potted) &&
            Snapshot.PocketStates.size() == 1 && Snapshot.PocketStates[0].State == Snooker::PocketState::Potted);
        CheckReference(Test, Reference, Name / TEXT("run/events.txt"), EventText);
        CheckReference(Test, Reference, Name / TEXT("run/final.snapshot"), UTF8_TO_TCHAR(Snapshot.Serialize().c_str()));
        Test.AddInfo(FString::Printf(TEXT("%s settled in PIE at step %llu with %d events"), *Name,
            Snapshot.StepIndex, static_cast<int32>(Events.size())));
        return true;
    }

private:
    FAutomationTestBase& Test;
    FString Name, Reference;
    bool bSubmitted = false;
    double Deadline = 0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPhysicsLabMapPresets, "Snooker.Validation.PhysicsLab.MapPresets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPhysicsLabMapPresets::RunTest(const FString& Parameters)
{
    if (!TestTrue(TEXT("Map package exists on disk"), FPackageName::DoesPackageExist(LabPackage)) ||
        !TestTrue(TEXT("Open physics lab for PIE"), AutomationOpenMap(LabPackage, true))) return false;
    FString Reference;
    FParse::Value(FCommandLine::Get(), TEXT("SnookerLabReference="), Reference);
    for (const TCHAR* Name : {TEXT("single-ball"), TEXT("ball-collision"), TEXT("cushion"), TEXT("pocket")})
    {
        ADD_LATENT_AUTOMATION_COMMAND(FRunLabPreset(*this, Name, Reference));
    }
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
