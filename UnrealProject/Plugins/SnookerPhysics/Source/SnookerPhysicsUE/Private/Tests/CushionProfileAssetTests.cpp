#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CushionProfileAsset.h"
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
bool ReadCushionPreset(FAutomationTestBase& Test, const FString& Name, Snooker::CushionProfile& Profile)
{
    const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("../data/profiles"),
        TEXT("cushion-") + Name + TEXT(".txt"));
    FString Input;
    if (!Test.TestTrue(TEXT("Read ") + File, FFileHelper::LoadFileToString(Input, *File))) return false;
    std::string Error;
    if (!Snooker::CushionProfile::Deserialize(TCHAR_TO_UTF8(*Input), Profile, &Error))
    {
        Test.AddError(File + TEXT(": ") + UTF8_TO_TCHAR(Error.c_str()));
        return false;
    }
    return true;
}

void SetCushionFields(UCushionProfileAsset& Asset, const Snooker::CushionProfile& Profile)
{
    Asset.Id = UTF8_TO_TCHAR(Profile.Id.c_str());
    Asset.ParameterVersion = UTF8_TO_TCHAR(Profile.ParameterVersion.c_str());
    Asset.Restitution = Profile.Restitution;
    Asset.TangentialFriction = Profile.TangentialFriction;
    Asset.ContactHeight = Profile.ContactHeight;
    Asset.PocketTransitionLength = Profile.PocketTransitionLength;
    Asset.PocketTransitionAngle = Profile.PocketTransitionAngle;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerCushionAssetRoundTrip, "Snooker.Data.CushionProfile.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerCushionAssetRoundTrip::RunTest(const FString& Parameters)
{
    const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString Evidence;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerCushionEvidence="), Evidence) || Evidence.IsEmpty())
        Evidence = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/CushionProfile"), RunId);
    const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(Evidence, TEXT("packages"))) + TEXT("/");
    if (!TestTrue(TEXT("Create cushion package directory"), IFileManager::Get().MakeDirectory(*Directory, true))) return false;
    const FString Root = TEXT("/SnookerCushionTest") + RunId + TEXT("/");
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    if (!TestTrue(TEXT("Mount cushion package directory"), Mount.IsValid())) return false;
    ON_SCOPE_EXIT { FPackageName::UnRegisterMountPoint(Mount); };

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (const FString& Name : {FString(TEXT("standard")), FString(TEXT("training"))})
    {
        Snooker::CushionProfile Expected;
        if (!ReadCushionPreset(*this, Name, Expected)) return false;
        const FString AssetName = TEXT("DA_Cushion_") + Name;
        const FString PackageName = Root + AssetName;
        UPackage* Package = CreatePackage(*PackageName);
        ON_SCOPE_EXIT
        {
            if (UPackage* LoadedPackage = FindPackage(nullptr, *PackageName))
            {
                FText CleanupError;
                if (!UPackageTools::UnloadPackages({LoadedPackage}, CleanupError, true))
                    AddError(TEXT("Unload cushion package after test: ") + CleanupError.ToString());
            }
        };
        UCushionProfileAsset* Asset = NewObject<UCushionProfileAsset>(Package, FName(*AssetName), RF_Public | RF_Standalone);
        SetCushionFields(*Asset, Expected);
        const TWeakObjectPtr<UCushionProfileAsset> Original(Asset);
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + PackageName, UPackage::SavePackage(Package, Asset, *Filename, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty package ") + Filename, IFileManager::Get().FileSize(*Filename) > 0)) return false;

        FText UnloadError;
        if (!UPackageTools::UnloadPackages({Package}, UnloadError))
        {
            AddError(TEXT("Unload saved cushion package: ") + UnloadError.ToString());
            return false;
        }
        if (!TestFalse(TEXT("Original cushion asset released"), Original.IsValid()) ||
            !TestNull(TEXT("Package absent before disk load"), FindPackage(nullptr, *PackageName))) return false;

        const FString ObjectPath = PackageName + TEXT(".") + AssetName;
        UCushionProfileAsset* Loaded = LoadObject<UCushionProfileAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload ") + ObjectPath, Loaded)) return false;
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor accepts ") + PackageName, Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        Snooker::CushionProfile Actual;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Actual, Error))
        {
            AddError(TEXT("Import ") + PackageName + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Import clears prior error"), Error.IsEmpty());
        TestTrue(TEXT("All seven fields match the core preset ") + Name, Actual.Serialize() == Expected.Serialize());

        UTableDefinitionAsset* TableAsset = NewObject<UTableDefinitionAsset>();
        const FString TableFile = FPaths::Combine(FPaths::ProjectDir(), TEXT("../data"), TEXT("table-") + Name + TEXT(".snooker"));
        if (!TestTrue(TEXT("Read ") + TableFile, FFileHelper::LoadFileToString(TableAsset->DefinitionText, *TableFile))) return false;
        Snooker::TableDefinition Table;
        if (!TestTrue(TEXT("Import matching table ") + Name, TableAsset->TryToCore(Table, Error))) return false;
        TestFalse(TEXT("Table has rails"), Table.Cushions.empty());
        for (const auto& Rail : Table.Cushions)
        {
            TestTrue(TEXT("Rail resolves reloaded profile"), Rail.ProfileId == Actual.Id);
            TestEqual(TEXT("Start contact height"), Rail.Start.Z, Actual.ContactHeight, 0.0);
            TestEqual(TEXT("End contact height"), Rail.End.Z, Actual.ContactHeight, 0.0);
        }
        AddInfo(FString::Printf(TEXT("Reloaded %s from disk for %d rails: %s"), *AssetName,
            static_cast<int32>(Table.Cushions.size()), UTF8_TO_TCHAR(Actual.Serialize().c_str())));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerCushionAssetInvalidInputs, "Snooker.Data.CushionProfile.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerCushionAssetInvalidInputs::RunTest(const FString& Parameters)
{
    Snooker::CushionProfile Valid, Sentinel;
    if (!ReadCushionPreset(*this, TEXT("standard"), Valid) ||
        !ReadCushionPreset(*this, TEXT("training"), Sentinel)) return false;
    UCushionProfileAsset* Asset = NewObject<UCushionProfileAsset>();
    auto CheckRejected = [&](const TCHAR* Label, auto Invalidate)
    {
        SetCushionFields(*Asset, Valid);
        Invalidate(*Asset);
        Snooker::CushionProfile Output = Sentinel;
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
    CheckRejected(TEXT("Negative restitution"), [](auto& A) { A.Restitution = -0.1; });
    CheckRejected(TEXT("Excess restitution"), [](auto& A) { A.Restitution = 1.1; });
    CheckRejected(TEXT("Negative friction"), [](auto& A) { A.TangentialFriction = -0.1; });
    CheckRejected(TEXT("Zero height"), [](auto& A) { A.ContactHeight = 0; });
    CheckRejected(TEXT("Infinite height"), [](auto& A) { A.ContactHeight = std::numeric_limits<double>::infinity(); });
    CheckRejected(TEXT("Negative transition length"), [](auto& A) { A.PocketTransitionLength = -0.1; });
    CheckRejected(TEXT("Excess signed angle"), [](auto& A) { A.PocketTransitionAngle = -Snooker::Pi; });
    CheckRejected(TEXT("NaN angle"), [](auto& A) { A.PocketTransitionAngle = std::numeric_limits<double>::quiet_NaN(); });
    return true;
}

#endif
