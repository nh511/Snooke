#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "BallDefinitionAsset.h"
#include "Snooker/Data/BallDefinition.h"
#include "Snooker/Data/PhysicsBundleSchema.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "PackageTools.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include <limits>

namespace
{
struct FBallCase
{
    ESnookerBallType AssetType;
    Snooker::EBallType CoreType;
    bool bOmitSchema = false;
};

constexpr FBallCase BallCases[] = {
    {ESnookerBallType::Cue, Snooker::EBallType::Cue},
    {ESnookerBallType::Red, Snooker::EBallType::Red},
    {ESnookerBallType::Yellow, Snooker::EBallType::Yellow},
    {ESnookerBallType::Green, Snooker::EBallType::Green},
    {ESnookerBallType::Brown, Snooker::EBallType::Brown},
    {ESnookerBallType::Blue, Snooker::EBallType::Blue},
    {ESnookerBallType::Pink, Snooker::EBallType::Pink},
    {ESnookerBallType::Black, Snooker::EBallType::Black},
    {ESnookerBallType::Cue, Snooker::EBallType::Cue, true},
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerBallAssetRoundTrip, "Snooker.Data.BallDefinition.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerBallAssetRoundTrip::RunTest(const FString& Parameters)
{
    const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = TEXT("/SnookerBallTest") + RunId + TEXT("/");
    const FString Directory = FPaths::ConvertRelativePathToFull(
        FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/BallDefinition"), RunId)) + TEXT("/");
    IFileManager& Files = IFileManager::Get();
    if (!TestTrue(TEXT("Create temporary asset directory"), Files.MakeDirectory(*Directory, true))) return false;

    TArray<FString> PackageNames;
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    ON_SCOPE_EXIT
    {
        TArray<UPackage*> LoadedPackages;
        for (const FString& Name : PackageNames)
        {
            if (UPackage* Package = FindPackage(nullptr, *Name)) LoadedPackages.Add(Package);
        }
        if (!LoadedPackages.IsEmpty())
        {
            FText CleanupError;
            UPackageTools::UnloadPackages(LoadedPackages, CleanupError, true);
        }
        if (Mount.IsValid()) FPackageName::UnRegisterMountPoint(Mount);
        TestTrue(TEXT("Remove temporary asset files"), Files.DeleteDirectory(*Directory, true, true));
    };
    if (!TestTrue(TEXT("Register temporary package root"), Mount.IsValid())) return false;

    const FSoftObjectPath VisualMaterial(TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
    const FString Schema(UTF8_TO_TCHAR(Snooker::PhysicsBundleSchema));
    TestTrue(TEXT("Class default does not supply a schema to unversioned files"),
        GetDefault<UBallDefinitionAsset>()->SchemaVersion.IsEmpty());
    TArray<TWeakObjectPtr<UBallDefinitionAsset>> OriginalAssets;
    TArray<UPackage*> Packages;
    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(BallCases); ++Index)
    {
        const FBallCase& Ball = BallCases[Index];
        const FString Name = Ball.bOmitSchema ? TEXT("DA_Unversioned") :
            FString(TEXT("DA_")) + UTF8_TO_TCHAR(Snooker::BallTypeToString(Ball.CoreType));
        const FString PackageName = Root + Name;
        UPackage* Package = CreatePackage(*PackageName);
        Packages.Add(Package);
        PackageNames.Add(PackageName);
        UBallDefinitionAsset* Asset = NewObject<UBallDefinitionAsset>(Package, FName(*Name), RF_Public | RF_Standalone);
        OriginalAssets.Add(Asset);
        TestEqual(TEXT("New asset carries the shared schema"), Asset->SchemaVersion, Schema);
        if (Ball.bOmitSchema) Asset->SchemaVersion.Reset();
        Asset->BallId = MAX_uint32 - Index;
        Asset->BallType = Ball.AssetType;
        Asset->RadiusCentimeters = 2.5 + Index * 0.125;
        Asset->MassKg = 0.125 + Index * 0.015625;
        Asset->InitialPositionCentimeters = FVector(100.0 + Index * 25.0, -50.0, 6.25);
        Asset->MaterialProfileId = TEXT("tournament-ball-v1");
        Asset->Material = TSoftObjectPtr<UMaterialInterface>(VisualMaterial);
        const FString File = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + Name, UPackage::SavePackage(Package, Asset, *File, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty .uasset for ") + Name, Files.FileSize(*File) > 0)) return false;
    }

    FText UnloadError;
    if (!UPackageTools::UnloadPackages(Packages, UnloadError))
    {
        AddError(TEXT("Unload saved assets: ") + UnloadError.ToString());
        return false;
    }
    Packages.Reset();
    for (int32 Index = 0; Index < PackageNames.Num(); ++Index)
    {
        const FString& PackageName = PackageNames[Index];
        if (!TestFalse(TEXT("Original object released: ") + PackageName, OriginalAssets[Index].IsValid()) ||
            !TestNull(TEXT("Package absent before disk load: ") + PackageName, FindPackage(nullptr, *PackageName))) return false;
        const FString ObjectPath = PackageName + TEXT(".") + FPackageName::GetShortName(PackageName);
        UBallDefinitionAsset* Loaded = LoadObject<UBallDefinitionAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload from .uasset: ") + PackageName, Loaded)) return false;
        if (BallCases[Index].bOmitSchema)
        {
            TestTrue(TEXT("Missing on-disk schema stays missing"), Loaded->SchemaVersion.IsEmpty());
            FString Error;
            Snooker::BallDefinition Output;
            TestFalse(TEXT("Unversioned .uasset rejected"), Loaded->TryToCore(Output, Error));
            TestFalse(TEXT("Missing on-disk schema supplies a reason"), Error.IsEmpty());
            AddInfo(PackageName + TEXT(" disk load rejected: ") + Error);
            continue;
        }
        TestEqual(TEXT("Saved bundle schema survives disk load"), Loaded->SchemaVersion, Schema);
        TestTrue(TEXT("Visual material path survives disk load"), Loaded->Material.ToSoftObjectPath() == VisualMaterial);
        TestNotNull(TEXT("Visual material resolves in UE"), Loaded->Material.LoadSynchronous());

        Snooker::BallDefinition Expected;
        Expected.Id = MAX_uint32 - Index;
        Expected.Type = BallCases[Index].CoreType;
        Expected.RadiusMeters = 0.025 + Index * 0.00125;
        Expected.MassKg = 0.125 + Index * 0.015625;
        Expected.InitialPositionMeters = {1.0 + Index * 0.25, 0.5, 0.0625};
        Expected.MaterialProfileId = "tournament-ball-v1";
        Snooker::BallDefinition Actual;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Actual, Error))
        {
            AddError(TEXT("Conversion failed for ") + PackageName + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Successful conversion clears error"), Error.IsEmpty());
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor accepts the reloaded asset"), Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        TestTrue(TEXT("ID, type, radius (m), mass (kg), position (m), profile: ") + PackageName, Actual == Expected);
        const std::string WithMaterial = Actual.Serialize();
        Loaded->Material.Reset();
        TestTrue(TEXT("Optional visual material can be cleared"), Loaded->TryToCore(Actual, Error));
        TestTrue(TEXT("Visual reference does not change core text"), Actual.Serialize() == WithMaterial);
        AddInfo(PackageName + TEXT(" disk load -> ") + UTF8_TO_TCHAR(WithMaterial.c_str()));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerBallAssetInvalidInputs, "Snooker.Data.BallDefinition.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerBallAssetInvalidInputs::RunTest(const FString& Parameters)
{
    Snooker::BallDefinition Sentinel;
    Sentinel.Id = 99;
    Sentinel.Type = Snooker::EBallType::Pink;
    Sentinel.MaterialProfileId = "original";

    auto CheckRejected = [&](const TCHAR* Field, const TCHAR* ExpectedReason, auto Invalidate)
    {
        UBallDefinitionAsset* Asset = NewObject<UBallDefinitionAsset>();
        Asset->BallId = 17;
        Snooker::BallDefinition Control;
        FString Error;
        if (!TestTrue(FString(Field) + TEXT(" starts from a valid ball"), Asset->TryToCore(Control, Error))) return;
        Invalidate(*Asset);
        Snooker::BallDefinition Output = Sentinel;
        TestFalse(Field, Asset->TryToCore(Output, Error));
        TestTrue(FString(Field) + TEXT(" supplies the expected reason"), Error.Contains(ExpectedReason));
        TestTrue(FString(Field) + TEXT(" preserves output"), Output.Serialize() == Sentinel.Serialize());
        FDataValidationContext Validation;
        TestTrue(FString(Field) + TEXT(" rejected by Editor validation"),
            Asset->IsDataValid(Validation) == EDataValidationResult::Invalid && Validation.GetNumErrors() > 0);
        AddInfo(FString(Field) + TEXT(": ") + Error);
    };
    CheckRejected(TEXT("Zero ID"), TEXT("id"), [](auto& A) { A.BallId = 0; });
    CheckRejected(TEXT("Unknown type"), TEXT("type"), [](auto& A) { A.BallType = static_cast<ESnookerBallType>(255); });
    CheckRejected(TEXT("Zero radius"), TEXT("positive"), [](auto& A) { A.RadiusCentimeters = 0; });
    CheckRejected(TEXT("Negative mass"), TEXT("positive"), [](auto& A) { A.MassKg = -1; });
    CheckRejected(TEXT("Infinite radius"), TEXT("finite"), [](auto& A) { A.RadiusCentimeters = std::numeric_limits<double>::infinity(); });
    CheckRejected(TEXT("NaN mass"), TEXT("finite"), [](auto& A) { A.MassKg = std::numeric_limits<double>::quiet_NaN(); });
    CheckRejected(TEXT("NaN position"), TEXT("position"), [](auto& A) { A.InitialPositionCentimeters.Y = std::numeric_limits<double>::quiet_NaN(); });
    CheckRejected(TEXT("Invalid material profile"), TEXT("profile"), [](auto& A) { A.MaterialProfileId = TEXT("bad token"); });
    CheckRejected(TEXT("Unknown schema"), TEXT("schema"), [](auto& A) { A.SchemaVersion = TEXT("unrecognized"); });
    return true;
}

#endif
