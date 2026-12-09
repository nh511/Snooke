#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "PocketProfileAsset.h"
#include "TableDefinitionAsset.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/DataValidation.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "PackageTools.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include <limits>

namespace
{
bool ReadPocketPreset(FAutomationTestBase& Test, const FString& Name, Snooker::PocketProfile& Profile)
{
    const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("../data/profiles"),
        TEXT("pocket-") + Name + TEXT(".txt"));
    FString Input;
    if (!Test.TestTrue(TEXT("Read ") + File, FFileHelper::LoadFileToString(Input, *File))) return false;
    std::string Error;
    if (!Snooker::PocketProfile::Deserialize(TCHAR_TO_UTF8(*Input), Profile, &Error))
    {
        Test.AddError(File + TEXT(": ") + UTF8_TO_TCHAR(Error.c_str()));
        return false;
    }
    return true;
}

void SetPocketFields(UPocketProfileAsset& Asset, const Snooker::PocketProfile& Profile)
{
    Asset.Id = UTF8_TO_TCHAR(Profile.Id.c_str());
    Asset.ParameterVersion = UTF8_TO_TCHAR(Profile.ParameterVersion.c_str());
    Asset.OpeningWidth = Profile.OpeningWidth;
    Asset.JawRadius = Profile.JawRadius;
    Asset.JawAngle = Profile.JawAngle;
    Asset.BottomDepth = Profile.BottomDepth;
    Asset.BottomSlope = Profile.BottomSlope;
    Asset.CaptureDepth = Profile.CaptureDepth;
    Asset.JawRestitution = Profile.JawRestitution;
    Asset.EjectionSpeedThreshold = Profile.EjectionSpeedThreshold;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPocketAssetRoundTrip, "Snooker.Data.PocketProfile.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPocketAssetRoundTrip::RunTest(const FString& Parameters)
{
    const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString Evidence;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerPocketEvidence="), Evidence) || Evidence.IsEmpty())
        Evidence = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/PocketProfile"), RunId);
    const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(Evidence, TEXT("packages"))) + TEXT("/");
    if (!TestTrue(TEXT("Create pocket package directory"), IFileManager::Get().MakeDirectory(*Directory, true))) return false;
    const FString Root = TEXT("/SnookerPocketTest") + RunId + TEXT("/");
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    if (!TestTrue(TEXT("Mount pocket package directory"), Mount.IsValid())) return false;
    ON_SCOPE_EXIT { FPackageName::UnRegisterMountPoint(Mount); };

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (const FString& Name : {FString(TEXT("standard")), FString(TEXT("training"))})
    {
        Snooker::PocketProfile Expected;
        if (!ReadPocketPreset(*this, Name, Expected)) return false;
        const FString AssetName = TEXT("DA_Pocket_") + Name;
        const FString PackageName = Root + AssetName;
        UPackage* Package = CreatePackage(*PackageName);
        ON_SCOPE_EXIT
        {
            if (UPackage* LoadedPackage = FindPackage(nullptr, *PackageName))
            {
                FText CleanupError;
                if (!UPackageTools::UnloadPackages({LoadedPackage}, CleanupError, true))
                    AddError(TEXT("Unload pocket package after test: ") + CleanupError.ToString());
            }
        };
        UPocketProfileAsset* Asset = NewObject<UPocketProfileAsset>(Package, FName(*AssetName), RF_Public | RF_Standalone);
        SetPocketFields(*Asset, Expected);
        const TWeakObjectPtr<UPocketProfileAsset> Original(Asset);
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + PackageName, UPackage::SavePackage(Package, Asset, *Filename, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty package ") + Filename, IFileManager::Get().FileSize(*Filename) > 0)) return false;

        FText UnloadError;
        if (!UPackageTools::UnloadPackages({Package}, UnloadError))
        {
            AddError(TEXT("Unload saved pocket package: ") + UnloadError.ToString());
            return false;
        }
        if (!TestFalse(TEXT("Original pocket asset released"), Original.IsValid()) ||
            !TestNull(TEXT("Package absent before disk load"), FindPackage(nullptr, *PackageName))) return false;

        const FString ObjectPath = PackageName + TEXT(".") + AssetName;
        UPocketProfileAsset* Loaded = LoadObject<UPocketProfileAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload ") + ObjectPath, Loaded)) return false;
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor accepts ") + PackageName, Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        Snooker::PocketProfile Actual;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Actual, Error))
        {
            AddError(TEXT("Import ") + PackageName + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Import clears prior error"), Error.IsEmpty());
        TestTrue(TEXT("All ten fields match the core preset ") + Name, Actual.Serialize() == Expected.Serialize());

        UTableDefinitionAsset* TableAsset = NewObject<UTableDefinitionAsset>();
        const FString TableFile = FPaths::Combine(FPaths::ProjectDir(), TEXT("../data"), TEXT("table-") + Name + TEXT(".snooker"));
        if (!TestTrue(TEXT("Read ") + TableFile, FFileHelper::LoadFileToString(TableAsset->DefinitionText, *TableFile))) return false;
        Snooker::TableDefinition Table;
        if (!TestTrue(TEXT("Import matching table ") + Name, TableAsset->TryToCore(Table, Error))) return false;
        TestFalse(TEXT("Table has pockets"), Table.Pockets.empty());
        for (const auto& Pocket : Table.Pockets)
        {
            TestTrue(TEXT("Pocket resolves reloaded profile"), Pocket.ProfileId == Actual.Id);
            TestEqual(TEXT("Opening width"), Pocket.Opening, Actual.OpeningWidth, 0.0);
            TestEqual(TEXT("Bottom depth"), Pocket.Depth, Actual.BottomDepth, 0.0);
        }
        AddInfo(FString::Printf(TEXT("Reloaded %s from disk for %d pockets: %s"), *AssetName,
            static_cast<int32>(Table.Pockets.size()), UTF8_TO_TCHAR(Actual.Serialize().c_str())));

        // The zero-speed boundary is valid. Editing it must leave the other nine fields intact.
        TestTrue(TEXT("Preset uses a nonzero threshold"), Expected.EjectionSpeedThreshold > 0);
        Loaded->EjectionSpeedThreshold = 0;
        Expected.EjectionSpeedThreshold = 0;
        TestTrue(TEXT("Import independent ejection edit"), Loaded->TryToCore(Actual, Error));
        TestTrue(TEXT("Only the ejection threshold changed"), Actual.Serialize() == Expected.Serialize());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerPocketAssetInvalidInputs, "Snooker.Data.PocketProfile.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerPocketAssetInvalidInputs::RunTest(const FString& Parameters)
{
    Snooker::PocketProfile Valid, Sentinel;
    if (!ReadPocketPreset(*this, TEXT("standard"), Valid) ||
        !ReadPocketPreset(*this, TEXT("training"), Sentinel)) return false;
    UPocketProfileAsset* Asset = NewObject<UPocketProfileAsset>();
    auto CheckRejected = [&](const TCHAR* Label, auto Invalidate)
    {
        SetPocketFields(*Asset, Valid);
        Invalidate(*Asset);
        Snooker::PocketProfile Output = Sentinel;
        FString Error;
        TestFalse(Label, Asset->TryToCore(Output, Error));
        TestFalse(FString(Label) + TEXT(" supplies a reason"), Error.IsEmpty());
        TestTrue(FString(Label) + TEXT(" preserves the output"), Output.Serialize() == Sentinel.Serialize());
        FDataValidationContext Validation;
        TestTrue(FString(Label) + TEXT(" fails Editor validation"),
            Asset->IsDataValid(Validation) == EDataValidationResult::Invalid && Validation.GetNumErrors() > 0);
    };
    CheckRejected(TEXT("Missing ID"), [](auto& A) { A.Id.Reset(); });
    CheckRejected(TEXT("Whitespace in version"), [](auto& A) { A.ParameterVersion = TEXT("two words"); });
    CheckRejected(TEXT("Zero opening"), [](auto& A) { A.OpeningWidth = 0; });
    CheckRejected(TEXT("Negative jaw radius"), [](auto& A) { A.JawRadius = -0.1; });
    CheckRejected(TEXT("Excess signed jaw angle"), [](auto& A) { A.JawAngle = -Snooker::Pi; });
    CheckRejected(TEXT("Infinite bottom depth"), [](auto& A) { A.BottomDepth = std::numeric_limits<double>::infinity(); });
    CheckRejected(TEXT("Negative slope"), [](auto& A) { A.BottomSlope = -0.1; });
    CheckRejected(TEXT("Vertical slope"), [](auto& A) { A.BottomSlope = Snooker::Pi / 2; });
    CheckRejected(TEXT("Zero capture depth"), [](auto& A) { A.CaptureDepth = 0; });
    CheckRejected(TEXT("Capture below bottom"), [](auto& A) { A.CaptureDepth = A.BottomDepth + 0.01; });
    CheckRejected(TEXT("Negative jaw restitution"), [](auto& A) { A.JawRestitution = -0.1; });
    CheckRejected(TEXT("Excess jaw restitution"), [](auto& A) { A.JawRestitution = 1.1; });
    CheckRejected(TEXT("Negative ejection speed"), [](auto& A) { A.EjectionSpeedThreshold = -0.1; });
    CheckRejected(TEXT("NaN ejection speed"), [](auto& A) { A.EjectionSpeedThreshold = std::numeric_limits<double>::quiet_NaN(); });
    return true;
}

#endif
