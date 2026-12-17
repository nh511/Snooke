#include "SnookerPhysicsLab.h"
#include "SnookerLabTrajectoryComponent.h"
#include "SnookerPhysicsSubsystem.h"
#include "SnookerTypeConversions.h"
#include "SnookerUEDebug.h"
#include "SnookerUELog.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
FVector TablePosition(const Snooker::Vec3d& Position)
{
    FVector Result = FVector::ZeroVector;
    const auto Status = SnookerUE::Conversions::CorePositionToUE(Position, Result);
    ensure(Status == SnookerUE::Conversions::EConversionResult::Success);
    return Result;
}

bool ReadTable(const FString& Text, Snooker::PhysicsBundle& Bundle, Snooker::TableGeometry& Geometry, std::string& Error)
{
    return Snooker::PhysicsBundle::Deserialize(TCHAR_TO_UTF8(*Text), Bundle, &Error) &&
        Snooker::GenerateTableGeometry(Bundle.Table, Bundle.Cushions, Bundle.Pockets, Bundle.Geometry, Geometry, &Error);
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
ASnookerPhysicsLab* FindLab(UWorld* World)
{
    if (!World || !World->IsGameWorld()) return nullptr;
    TActorIterator<ASnookerPhysicsLab> It(World);
    ASnookerPhysicsLab* Lab = It ? *It : nullptr;
    if (Lab) ++It;
    return Lab && !It && Lab->HasActorBegunPlay() ? Lab : nullptr;
}

void RunLabPreset(const TArray<FString>& Args, UWorld* World)
{
    auto* Lab = FindLab(World);
    if (!Lab || Args.Num() != 1)
    {
        UE_LOG(LogSnookerValidation, Display, TEXT("In Map_PhysicsLab play mode, enter Snooker.Lab.Preset single-ball|ball-collision|cushion|pocket"));
        return;
    }
    FString Error;
    if (!Lab->StartPreset(Args[0], Error))
        UE_LOG(LogSnookerValidation, Display, TEXT("Lab preset rejected: %s"), *Error);
}

FAutoConsoleCommandWithWorldAndArgs LabCommand(TEXT("Snooker.Lab.Preset"),
    TEXT("Start a Map_PhysicsLab experiment: single-ball | ball-collision | cushion | pocket"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunLabPreset));

FAutoConsoleCommandWithWorldAndArgs LabViewCommand(TEXT("Snooker.Lab.View"),
    TEXT("Inspect the current lab shot: world | top | timeline | off"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        auto* Lab = FindLab(World);
        if (!Lab || Args.Num() != 1 || !Lab->SetLabView(Args[0]))
            UE_LOG(LogSnookerValidation, Display, TEXT("In Map_PhysicsLab play mode, enter Snooker.Lab.View world|top|timeline|off"));
    }));

FAutoConsoleCommandWithWorldAndArgs LabFrameCommand(TEXT("Snooker.Lab.Frame"),
    TEXT("Inspect a recorded frame by zero-based index, or follow live physics."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        auto* Lab = FindLab(World);
        if (!Lab || Args.Num() != 1 || !Lab->SelectLabFrame(Args[0]))
            UE_LOG(LogSnookerValidation, Display, TEXT("Enable a lab view, then enter Snooker.Lab.Frame <recorded index>|live"));
    }));
#endif
}

ASnookerPhysicsLabGameMode::ASnookerPhysicsLabGameMode()
{
    bStartPlayersAsSpectators = true;
    SpectatorClass = nullptr;
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
}

void ASnookerPhysicsLabGameMode::InitializeHUDForPlayer_Implementation(APlayerController*)
{
    // The base implementation asks the player controller to spawn HUDClass even when it is null.
}

ASnookerPhysicsLab::ASnookerPhysicsLab()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TableOrigin")));
    if (SnookerUE::IsDebugAvailable())
        Trajectory = CreateDefaultSubobject<USnookerLabTrajectoryComponent>(TEXT("LabTrajectory"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(
        TEXT("/Game/Snooker/Materials/M_FoundationExample.M_FoundationExample"));
    Cube = CubeAsset.Object;
    Cylinder = CylinderAsset.Object;
    Sphere = SphereAsset.Object;
    DisplayMaterial = MaterialAsset.Object;
}

UStaticMeshComponent* ASnookerPhysicsLab::AddShape(UStaticMesh* Mesh, FName Tag, const FLinearColor& Color,
    const FVector& Position, const FVector& Dimensions, const FRotator& Rotation)
{
    auto* Component = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
    Component->SetupAttachment(RootComponent);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCanEverAffectNavigation(false);
    Component->SetStaticMesh(Mesh);
    Component->SetRelativeLocationAndRotation(Position, Rotation);
    Component->SetRelativeScale3D(Dimensions / 100.0); // Engine basic shapes measure 100 cm across.
    Component->ComponentTags.Add(Tag);
    if (Tag != TEXT("LabBall")) Component->ComponentTags.Add(TEXT("LabGeometry"));
    auto* Material = Component->CreateDynamicMaterialInstance(0, DisplayMaterial);
    if (Material) Material->SetVectorParameterValue(TEXT("PreviewColor"), Color);
    Component->RegisterComponent();
    return Component;
}

void ASnookerPhysicsLab::BuildTable(const Snooker::TableGeometry& Geometry)
{
    const auto AddSurface = [this](const Snooker::TableBounds& Bounds, double Z, double Thickness,
        FName Tag, const FLinearColor& Color)
    {
        const FVector A = TablePosition({Bounds.Min.X, Bounds.Min.Y, 0});
        const FVector B = TablePosition({Bounds.Max.X, Bounds.Max.Y, 0});
        FVector Size = (B - A).GetAbs();
        Size.Z = Thickness;
        AddShape(Cube, Tag, Color, (A + B) * 0.5 + FVector(0, 0, Z), Size);
    };
    AddSurface(Geometry.Table, -4.0, 6.0, TEXT("LabBed"), FLinearColor(0.12f, 0.055f, 0.022f));
    AddSurface(Geometry.Cloth, -0.5, 1.0, TEXT("LabCloth"), FLinearColor(0.025f, 0.25f, 0.12f));

    for (const auto& Segment : Geometry.Segments)
    {
        if (Segment.Feature != Snooker::TableFeature::CushionFace &&
            Segment.Feature != Snooker::TableFeature::PocketTransition) continue;
        const FVector Start = TablePosition(Segment.Start);
        const FVector End = TablePosition(Segment.End);
        FVector Normal;
        SnookerUE::Conversions::CorePolarVectorToUE(Segment.InwardNormal, Normal);
        const double Width = 3.0; // Keep the inside of the display strip on the core contact face.
        FVector Center = (Start + End) * 0.5 - Normal * (Width * 0.5);
        const double Height = Center.Z;
        Center.Z = Height * 0.5;
        auto* Rail = AddShape(Cube, TEXT("LabRail"), FLinearColor(0.015f, 0.12f, 0.06f),
            Center, FVector((End - Start).Size(), Width, Height), (End - Start).Rotation());
        if (Segment.Feature == Snooker::TableFeature::CushionFace) Rail->ComponentTags.Add(TEXT("LabCushion"));
    }
    for (const auto& Pocket : Geometry.Pockets)
    {
        const double Diameter = (TablePosition(Pocket.MouthEnd) - TablePosition(Pocket.MouthStart)).Size();
        AddShape(Cylinder, TEXT("LabPocket"), FLinearColor(0.004f, 0.006f, 0.005f),
            TablePosition(Pocket.Definition.Center), FVector(Diameter, Diameter, 0.2));
    }
}

#if WITH_EDITOR
void ASnookerPhysicsLab::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
    RefreshEditorTable();
}

void ASnookerPhysicsLab::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshEditorTable();
}

void ASnookerPhysicsLab::RefreshEditorTable()
{
    if (!GetWorld() || GetWorld()->WorldType != EWorldType::Editor || !RootComponent || !RootComponent->IsRegistered() ||
        EditorPreviewBundle == BundleText) return;
    TInlineComponentArray<UStaticMeshComponent*> Components(this);
    for (auto* Component : Components)
    {
        if (Component->ComponentHasTag(TEXT("LabGeometry"))) Component->DestroyComponent();
    }
    EditorPreviewBundle = BundleText;
    if (BundleText.IsEmpty()) return;
    Snooker::PhysicsBundle Bundle;
    Snooker::TableGeometry Geometry;
    std::string Error;
    if (ReadTable(BundleText, Bundle, Geometry, Error))
        BuildTable(Geometry);
    else
        UE_LOG(LogSnookerValidation, Warning, TEXT("Cannot preview lab table: %s"), UTF8_TO_TCHAR(Error.c_str()));
}
#endif

void ASnookerPhysicsLab::BeginPlay()
{
    Super::BeginPlay();
    Snooker::PhysicsBundle Bundle;
    Snooker::TableGeometry Geometry;
    std::string CoreError;
    if (!ReadTable(BundleText, Bundle, Geometry, CoreError))
    {
        UE_LOG(LogSnookerValidation, Error, TEXT("Cannot read lab geometry: %s"), UTF8_TO_TCHAR(CoreError.c_str()));
        return;
    }
    auto* Subsystem = GetWorld()->GetSubsystem<USnookerPhysicsSubsystem>();
    FString Error;
    if (!Subsystem || !Subsystem->TryConfigureService(Bundle, Error))
    {
        UE_LOG(LogSnookerValidation, Error, TEXT("Cannot configure the lab physics service: %s"), *Error);
        return;
    }
    Physics = Subsystem;
    BuildTable(Geometry);

    // Cloth is at local Z=0. Share the footprint between walking and camera queries.
    const FVector A = TablePosition({Geometry.Table.Min.X, Geometry.Table.Min.Y, 0});
    const FVector B = TablePosition({Geometry.Table.Max.X, Geometry.Table.Max.Y, 0});
    WalkBlocker = NewObject<UBoxComponent>(this, TEXT("TableWalkBlocker"), RF_Transient);
    WalkBlocker->SetupAttachment(RootComponent);
    WalkBlocker->InitBoxExtent((B - A).GetAbs() * 0.5 + FVector(0, 0, 45));
    WalkBlocker->SetRelativeLocation((A + B) * 0.5 - FVector(0, 0, 40));
    WalkBlocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    WalkBlocker->SetCollisionResponseToAllChannels(ECR_Ignore);
    WalkBlocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    WalkBlocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
    WalkBlocker->SetGenerateOverlapEvents(false);
    WalkBlocker->SetCanEverAffectNavigation(false);
    WalkBlocker->RegisterComponent();

    if (!StartPreset(TEXT("single-ball"), Error))
        UE_LOG(LogSnookerValidation, Error, TEXT("Cannot start the default lab preset: %s"), *Error);
}

bool ASnookerPhysicsLab::StartPreset(const FString& Name, FString& OutError)
{
    const FString* InitialText = InitialSnapshots.Find(Name);
    const FString* InputText = ShotInputs.Find(Name);
    if (!Physics || !InitialText || !InputText)
    {
        OutError = FString::Printf(TEXT("Preset '%s' is unavailable. Choose single-ball, ball-collision, cushion or pocket."), *Name);
        return false;
    }
    Snooker::PhysicsSnapshot Initial;
    Snooker::ShotInput Input;
    std::string Error;
    if (!Snooker::PhysicsSnapshot::Deserialize(TCHAR_TO_UTF8(**InitialText), Initial, &Error) ||
        !Snooker::ShotInput::Deserialize(TCHAR_TO_UTF8(**InputText), Input, &Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    Snooker::PhysicsSnapshot Current;
    if (!Physics->TryBeginShot(Initial, Input, OutError) || !Physics->TryGetSnapshot(Current, OutError))
        return false;

    for (auto& Entry : BallMeshes) Entry.Value->DestroyComponent();
    BallMeshes.Reset();
    if (Trajectory) Trajectory->RecordFrame(Current, *Physics, true);
    ShowSnapshot(Current);
    SetActorTickEnabled(true);
    UE_LOG(LogSnookerValidation, Display, TEXT("Started lab preset %s (%d balls)."), *Name, BallMeshes.Num());
    return true;
}

bool ASnookerPhysicsLab::SetLabView(const FString& Name)
{
    if (!Trajectory) return false;
    ESnookerLabView View;
    if (Name.Equals(TEXT("world"), ESearchCase::IgnoreCase)) View = ESnookerLabView::World;
    else if (Name.Equals(TEXT("top"), ESearchCase::IgnoreCase)) View = ESnookerLabView::Top;
    else if (Name.Equals(TEXT("timeline"), ESearchCase::IgnoreCase)) View = ESnookerLabView::Timeline;
    else if (Name.Equals(TEXT("off"), ESearchCase::IgnoreCase)) View = ESnookerLabView::Off;
    else return false;

    if (!Trajectory->SetView(View)) return false;
    const auto& Selected = *Trajectory->GetSelectedSnapshot();
    ShowSnapshot(Selected);
    UE_LOG(LogSnookerValidation, Display, TEXT("Lab view %s at frame %d, step %llu."),
        *Name, Trajectory->GetSelectedIndex(), Selected.StepIndex);
    return true;
}

bool ASnookerPhysicsLab::SelectLabFrame(const FString& Argument)
{
    if (!Trajectory) return false;
    int32 Index = INDEX_NONE;
    if (!Argument.Equals(TEXT("live"), ESearchCase::IgnoreCase))
    {
        if (Argument.IsEmpty() || Argument.Len() > 10) return false;
        for (TCHAR Digit : Argument)
            if (Digit < '0' || Digit > '9') return false;
        const int64 Parsed = FCString::Atoi64(*Argument);
        if (Parsed >= Trajectory->GetFrameCount()) return false;
        Index = static_cast<int32>(Parsed);
    }
    if (!Trajectory->SelectFrame(Index)) return false;
    ShowSnapshot(*Trajectory->GetSelectedSnapshot());
    return true;
}

void ASnookerPhysicsLab::ShowSnapshot(const Snooker::PhysicsSnapshot& Snapshot)
{
    for (std::size_t I = 0; I < Snapshot.Balls.size(); ++I)
    {
        const auto& Ball = Snapshot.Balls[I];
        const FVector Position = TablePosition(Ball.PositionMeters);
        auto& Mesh = BallMeshes.FindOrAdd(Ball.Id);
        if (!Mesh)
        {
            const FLinearColor Color = Ball.Id == 1 ? FLinearColor(0.91f, 0.88f, 0.76f) : FLinearColor(0.70f, 0.035f, 0.035f);
            Mesh = AddShape(Sphere, TEXT("LabBall"), Color, Position, FVector(Ball.RadiusMeters * 200.0));
            Mesh->ComponentTags.Add(Ball.Id == 1 ? TEXT("LabCueBall") : TEXT("LabObjectBall"));
            Mesh->ComponentTags.Add(FName(*FString::Printf(TEXT("Ball%u"), Ball.Id)));
        }
        Mesh->SetRelativeLocation(Position);
        Mesh->SetVisibility(Snapshot.PocketStates.empty() || Snapshot.PocketStates[I].State != Snooker::PocketState::Potted);
    }
}

void ASnookerPhysicsLab::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Snooker::PhysicsRunState State;
    FString Error;
    if (!Physics->TryStep(DeltaSeconds, State, Error))
    {
        SetActorTickEnabled(false);
        UE_LOG(LogSnookerValidation, Error, TEXT("Cannot advance the lab shot: %s"), *Error);
        return;
    }
    if (State != Snooker::PhysicsRunState::Running) SetActorTickEnabled(false);
    if (State == Snooker::PhysicsRunState::Faulted)
    {
        Snooker::PhysicsFault Fault;
        if (Physics->TryGetFault(Fault, Error))
            UE_LOG(LogSnookerValidation, Error, TEXT("Lab PhysicsFault at step %llu: %s"), Fault.Step, UTF8_TO_TCHAR(Fault.Message.c_str()));
    }
    Snooker::PhysicsSnapshot Snapshot;
    if (Physics->TryGetSnapshot(Snapshot, Error))
    {
        if (Trajectory) Trajectory->RecordFrame(Snapshot, *Physics, false);
        ShowSnapshot(Trajectory ? *Trajectory->GetSelectedSnapshot() : Snapshot);
    }
    else
    {
        SetActorTickEnabled(false);
        UE_LOG(LogSnookerValidation, Error, TEXT("Cannot display the lab snapshot: %s"), *Error);
    }
}
