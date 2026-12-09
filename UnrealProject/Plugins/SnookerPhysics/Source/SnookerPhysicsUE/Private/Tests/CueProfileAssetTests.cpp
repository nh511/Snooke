#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CueProfileAsset.h"
#include <Snooker/Shot/ShotInput.h>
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
bool ReadCuePreset(FAutomationTestBase& Test, const FString& Name, Snooker::CueProfile& Profile)
{
    const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("../data/profiles"),
        TEXT("cue-") + Name + TEXT(".txt"));
    FString Input;
    if (!Test.TestTrue(TEXT("Read ") + File, FFileHelper::LoadFileToString(Input, *File))) return false;
    std::string Error;
    if (!Snooker::CueProfile::Deserialize(TCHAR_TO_UTF8(*Input), Profile, &Error))
    {
        Test.AddError(File + TEXT(": ") + UTF8_TO_TCHAR(Error.c_str()));
        return false;
    }
    return true;
}

void SetCueFields(UCueProfileAsset& Asset, const Snooker::CueProfile& Profile)
{
    Asset.Id = UTF8_TO_TCHAR(Profile.Id.c_str());
    Asset.ParameterVersion = UTF8_TO_TCHAR(Profile.ParameterVersion.c_str());
    Asset.LengthMeters = Profile.LengthMeters;
    Asset.MassKg = Profile.MassKg;
    Asset.TipRadiusMeters = Profile.TipRadiusMeters;
    Asset.MaxPullbackMeters = Profile.MaxPullbackMeters;
    Asset.MaxImpulseNewtonSeconds = Profile.MaxImpulseNewtonSeconds;
    Asset.MaxForwardSpeedMetersPerSecond = Profile.MaxForwardSpeedMetersPerSecond;
    Asset.MaxOffsetRadiusRatio = Profile.MaxOffsetRadiusRatio;
    Asset.TipRestitution = Profile.TipRestitution;
}

bool AcceptsCueShot(const Snooker::CueProfile& Profile, double Pullback, double Speed, double OffsetRatio)
{
    Snooker::BallState Ball;
    Ball.Id = 1;
    Snooker::ShotInput Shot;
    Shot.CueBallId = Ball.Id;
    Shot.CueProfileId = Profile.Id;
    Shot.PullbackDistanceMeters = Pullback;
    Shot.ForwardSpeedMetersPerSecond = Speed;
    Shot.StrikePointOnBall = {0, OffsetRatio, 0};
    Shot.CueTipOffsetMeters = {0, OffsetRatio * Ball.RadiusMeters, 0};
    return Shot.ValidateFor(Profile, Ball);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerCueAssetRoundTrip, "Snooker.Data.CueProfile.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerCueAssetRoundTrip::RunTest(const FString& Parameters)
{
    Snooker::CueProfile Defaults;
    FString DefaultError;
    TestTrue(TEXT("New asset uses PhysicsCore defaults"),
        NewObject<UCueProfileAsset>()->TryToCore(Defaults, DefaultError) &&
        Defaults.Serialize() == Snooker::CueProfile{}.Serialize());

    const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString Evidence;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerCueEvidence="), Evidence) || Evidence.IsEmpty())
        Evidence = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/CueProfile"), RunId);
    const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(Evidence, TEXT("packages"))) + TEXT("/");
    if (!TestTrue(TEXT("Create cue package directory"), IFileManager::Get().MakeDirectory(*Directory, true))) return false;
    const FString Root = TEXT("/SnookerCueTest") + RunId + TEXT("/");
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    if (!TestTrue(TEXT("Mount cue package directory"), Mount.IsValid())) return false;
    ON_SCOPE_EXIT { FPackageName::UnRegisterMountPoint(Mount); };

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (const FString& Name : {FString(TEXT("standard")), FString(TEXT("training"))})
    {
        Snooker::CueProfile Expected;
        if (!ReadCuePreset(*this, Name, Expected)) return false;
        const FString AssetName = TEXT("DA_Cue_") + Name;
        const FString PackageName = Root + AssetName;
        UPackage* Package = CreatePackage(*PackageName);
        ON_SCOPE_EXIT
        {
            if (UPackage* LoadedPackage = FindPackage(nullptr, *PackageName))
            {
                FText CleanupError;
                if (!UPackageTools::UnloadPackages({LoadedPackage}, CleanupError, true))
                    AddError(TEXT("Unload cue package after test: ") + CleanupError.ToString());
            }
        };
        UCueProfileAsset* Asset = NewObject<UCueProfileAsset>(Package, FName(*AssetName), RF_Public | RF_Standalone);
        SetCueFields(*Asset, Expected);
        const TWeakObjectPtr<UCueProfileAsset> Original(Asset);
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + PackageName, UPackage::SavePackage(Package, Asset, *Filename, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty package ") + Filename, IFileManager::Get().FileSize(*Filename) > 0)) return false;

        FText UnloadError;
        if (!UPackageTools::UnloadPackages({Package}, UnloadError))
        {
            AddError(TEXT("Unload saved cue package: ") + UnloadError.ToString());
            return false;
        }
        if (!TestFalse(TEXT("Original cue asset released"), Original.IsValid()) ||
            !TestNull(TEXT("Package absent before disk load"), FindPackage(nullptr, *PackageName))) return false;

        const FString ObjectPath = PackageName + TEXT(".") + AssetName;
        UCueProfileAsset* Loaded = LoadObject<UCueProfileAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload ") + ObjectPath, Loaded)) return false;
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor accepts ") + PackageName, Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        Snooker::CueProfile Actual;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Actual, Error))
        {
            AddError(TEXT("Import ") + PackageName + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Import clears prior error"), Error.IsEmpty());
        TestTrue(TEXT("All ten fields match the core preset ") + Name, Actual.Serialize() == Expected.Serialize());

        AddInfo(FString::Printf(TEXT("Reloaded %s from disk: %s"), *AssetName, UTF8_TO_TCHAR(Actual.Serialize().c_str())));

        // Bind the correct profile ID in every shot so only the physical limits differ.
        const bool bStandard = Name == TEXT("standard");
        TestTrue(Name + TEXT(" accepts training boundaries"), AcceptsCueShot(Actual, 0.12, 2, 0.4));
        TestEqual(Name + TEXT(" pullback limit"), AcceptsCueShot(Actual, 0.13, 2, 0.4), bStandard);
        TestEqual(Name + TEXT(" speed limit"), AcceptsCueShot(Actual, 0.12, 2.1, 0.4), bStandard);
        TestEqual(Name + TEXT(" offset limit"), AcceptsCueShot(Actual, 0.12, 2, 0.5), bStandard);

        if (!bStandard)
        {
            Loaded->MaxPullbackMeters = 0.13;
            Expected.MaxPullbackMeters = 0.13;
            if (!TestTrue(TEXT("Import independent pullback edit"), Loaded->TryToCore(Actual, Error))) return false;
            TestTrue(TEXT("Only pullback changed"), Actual.Serialize() == Expected.Serialize());
            TestTrue(TEXT("Accept edited pullback"), AcceptsCueShot(Actual, 0.13, 2, 0.4));
            TestFalse(TEXT("Speed remains limited"), AcceptsCueShot(Actual, 0.13, 2.1, 0.4));
            TestFalse(TEXT("Offset remains limited"), AcceptsCueShot(Actual, 0.13, 2, 0.5));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerCueAssetInvalidInputs, "Snooker.Data.CueProfile.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerCueAssetInvalidInputs::RunTest(const FString& Parameters)
{
    Snooker::CueProfile Valid, Sentinel;
    if (!ReadCuePreset(*this, TEXT("standard"), Valid) ||
        !ReadCuePreset(*this, TEXT("training"), Sentinel)) return false;
    UCueProfileAsset* Asset = NewObject<UCueProfileAsset>();
    auto CheckRejected = [&](const TCHAR* Label, auto Invalidate)
    {
        SetCueFields(*Asset, Valid);
        Invalidate(*Asset);
        Snooker::CueProfile Output = Sentinel;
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
    CheckRejected(TEXT("Zero length"), [](auto& A) { A.LengthMeters = 0; });
    CheckRejected(TEXT("Negative mass"), [](auto& A) { A.MassKg = -0.1; });
    CheckRejected(TEXT("Zero tip radius"), [](auto& A) { A.TipRadiusMeters = 0; });
    CheckRejected(TEXT("Negative pullback"), [](auto& A) { A.MaxPullbackMeters = -0.01; });
    CheckRejected(TEXT("Negative impulse"), [](auto& A) { A.MaxImpulseNewtonSeconds = -0.1; });
    CheckRejected(TEXT("Zero speed"), [](auto& A) { A.MaxForwardSpeedMetersPerSecond = 0; });
    CheckRejected(TEXT("Negative offset ratio"), [](auto& A) { A.MaxOffsetRadiusRatio = -0.1; });
    CheckRejected(TEXT("Full radius offset"), [](auto& A) { A.MaxOffsetRadiusRatio = 1; });
    CheckRejected(TEXT("Negative restitution"), [](auto& A) { A.TipRestitution = -0.1; });
    CheckRejected(TEXT("Excess restitution"), [](auto& A) { A.TipRestitution = 1.1; });
    CheckRejected(TEXT("Infinite impulse"), [](auto& A) { A.MaxImpulseNewtonSeconds = std::numeric_limits<double>::infinity(); });
    CheckRejected(TEXT("NaN mass"), [](auto& A) { A.MassKg = std::numeric_limits<double>::quiet_NaN(); });
    return true;
}

#endif
