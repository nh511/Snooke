#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "ClothProfileAsset.h"
#include "Snooker/Data/ClothProfile.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/DataValidation.h"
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
struct FClothAssetCase
{
    const TCHAR* Name;
    Snooker::ClothProfile Profile;
};

const FClothAssetCase ClothCases[] = {
    {TEXT("DA_Fast"), {"cloth-fast-v1", "dry", 0.2, 0.008, 0.005, 0.001, 0.01, 0.0001, 0.25}},
    {TEXT("DA_Slow"), {"cloth-slow-v2", "damp", 0.25, 0.02, 0.012, 0.002, 0.03, 0.0003, 0.4}},
};

void SetClothFields(UClothProfileAsset& Asset, const Snooker::ClothProfile& Profile)
{
    Asset.ParameterVersion = UTF8_TO_TCHAR(Profile.ParameterVersion.c_str());
    Asset.Condition = UTF8_TO_TCHAR(Profile.Condition.c_str());
    Asset.Sliding = Profile.Sliding;
    Asset.Rolling = Profile.Rolling;
    Asset.Spin = Profile.Spin;
    Asset.SleepLinearSpeed = Profile.SleepLinearSpeed;
    Asset.SleepAngularSpeed = Profile.SleepAngularSpeed;
    Asset.SleepPositionTolerance = Profile.SleepPositionTolerance;
    Asset.SleepDuration = Profile.SleepDuration;
}

void TestClothFields(FAutomationTestBase& Test, const FString& Label,
    const Snooker::ClothProfile& Actual, const Snooker::ClothProfile& Expected)
{
    Test.TestTrue(Label + TEXT(" parameter version"), Actual.ParameterVersion == Expected.ParameterVersion);
    Test.TestTrue(Label + TEXT(" condition"), Actual.Condition == Expected.Condition);
    Test.TestEqual(Label + TEXT(" sliding"), Actual.Sliding, Expected.Sliding, 0.0);
    Test.TestEqual(Label + TEXT(" rolling"), Actual.Rolling, Expected.Rolling, 0.0);
    Test.TestEqual(Label + TEXT(" spin"), Actual.Spin, Expected.Spin, 0.0);
    Test.TestEqual(Label + TEXT(" sleep linear speed"), Actual.SleepLinearSpeed, Expected.SleepLinearSpeed, 0.0);
    Test.TestEqual(Label + TEXT(" sleep angular speed"), Actual.SleepAngularSpeed, Expected.SleepAngularSpeed, 0.0);
    Test.TestEqual(Label + TEXT(" sleep position tolerance"), Actual.SleepPositionTolerance, Expected.SleepPositionTolerance, 0.0);
    Test.TestEqual(Label + TEXT(" sleep duration"), Actual.SleepDuration, Expected.SleepDuration, 0.0);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerClothAssetRoundTrip, "Snooker.Data.ClothProfile.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerClothAssetRoundTrip::RunTest(const FString& Parameters)
{
    const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString Evidence;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerClothEvidence="), Evidence) || Evidence.IsEmpty())
        Evidence = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/ClothProfile"), RunId);
    const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(Evidence, TEXT("packages"))) + TEXT("/");
    if (!TestTrue(TEXT("Create cloth asset directory"), IFileManager::Get().MakeDirectory(*Directory, true))) return false;
    const FString Root = TEXT("/SnookerClothTest") + RunId + TEXT("/");
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    if (!TestTrue(TEXT("Mount cloth package directory"), Mount.IsValid())) return false;
    ON_SCOPE_EXIT { FPackageName::UnRegisterMountPoint(Mount); };

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (const FClothAssetCase& Case : ClothCases)
    {
        const FString PackageName = Root + Case.Name;
        UPackage* Package = CreatePackage(*PackageName);
        ON_SCOPE_EXIT
        {
            if (UPackage* LoadedPackage = FindPackage(nullptr, *PackageName))
            {
                FText CleanupError;
                if (!UPackageTools::UnloadPackages({LoadedPackage}, CleanupError, true))
                    AddError(TEXT("Unload cloth package after test: ") + CleanupError.ToString());
            }
        };
        UClothProfileAsset* Asset = NewObject<UClothProfileAsset>(Package, FName(Case.Name), RF_Public | RF_Standalone);
        SetClothFields(*Asset, Case.Profile);
        const TWeakObjectPtr<UClothProfileAsset> Original(Asset);
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + PackageName, UPackage::SavePackage(Package, Asset, *Filename, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty package ") + Filename, IFileManager::Get().FileSize(*Filename) > 0)) return false;

        FText UnloadError;
        if (!UPackageTools::UnloadPackages({Package}, UnloadError))
        {
            AddError(TEXT("Unload saved cloth package: ") + UnloadError.ToString());
            return false;
        }
        if (!TestFalse(TEXT("Original cloth asset released"), Original.IsValid()) ||
            !TestNull(TEXT("Package absent before disk load"), FindPackage(nullptr, *PackageName))) return false;

        const FString ObjectPath = PackageName + TEXT(".") + Case.Name;
        UClothProfileAsset* Loaded = LoadObject<UClothProfileAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload ") + ObjectPath, Loaded)) return false;
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor accepts ") + PackageName, Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        Snooker::ClothProfile Actual;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Actual, Error))
        {
            AddError(TEXT("Import ") + PackageName + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Import clears prior error"), Error.IsEmpty());
        TestClothFields(*this, PackageName, Actual, Case.Profile);
        AddInfo(FString::Printf(TEXT("Reloaded %s from disk: %s (%s), sliding %.4g, rolling %.4g, spin %.4g"),
            Case.Name, *Loaded->Condition, *Loaded->ParameterVersion, Actual.Sliding, Actual.Rolling, Actual.Spin));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerClothAssetInvalidInputs, "Snooker.Data.ClothProfile.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerClothAssetInvalidInputs::RunTest(const FString& Parameters)
{
    UClothProfileAsset* Asset = NewObject<UClothProfileAsset>();
    auto CheckRejected = [&](const TCHAR* Label, auto Invalidate)
    {
        SetClothFields(*Asset, ClothCases[0].Profile);
        Invalidate(*Asset);
        Snooker::ClothProfile Output = ClothCases[1].Profile;
        FString Error;
        TestFalse(Label, Asset->TryToCore(Output, Error));
        TestFalse(FString(Label) + TEXT(" supplies a reason"), Error.IsEmpty());
        TestClothFields(*this, FString(Label) + TEXT(" preserves"), Output, ClothCases[1].Profile);
        FDataValidationContext Validation;
        TestTrue(FString(Label) + TEXT(" fails Editor validation"),
            Asset->IsDataValid(Validation) == EDataValidationResult::Invalid && Validation.GetNumErrors() > 0);
    };
    CheckRejected(TEXT("Missing version"), [](auto& A) { A.ParameterVersion.Reset(); });
    CheckRejected(TEXT("Whitespace in condition"), [](auto& A) { A.Condition = TEXT("two words"); });
    CheckRejected(TEXT("Negative sliding"), [](auto& A) { A.Sliding = -0.1; });
    CheckRejected(TEXT("Infinite rolling"), [](auto& A) { A.Rolling = std::numeric_limits<double>::infinity(); });
    CheckRejected(TEXT("NaN spin"), [](auto& A) { A.Spin = std::numeric_limits<double>::quiet_NaN(); });
    CheckRejected(TEXT("Negative sleep tolerance"), [](auto& A) { A.SleepPositionTolerance = -0.001; });
    CheckRejected(TEXT("Negative sleep duration"), [](auto& A) { A.SleepDuration = -0.5; });
    return true;
}

#endif
