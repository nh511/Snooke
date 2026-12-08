#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "TableDefinitionAsset.h"
#include "Snooker/Data/TableDefinition.h"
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

namespace
{
bool TableEvidenceDirectory(FAutomationTestBase& Test, FString& Directory)
{
    return Test.TestTrue(TEXT("Supply the DAT002 driver evidence directory"),
        FParse::Value(FCommandLine::Get(), TEXT("SnookerTableEvidence="), Directory) && !Directory.IsEmpty());
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerTableAssetRoundTrip, "Snooker.Data.TableDefinition.AssetRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerTableAssetRoundTrip::RunTest(const FString& Parameters)
{
    FString Evidence;
    if (!TableEvidenceDirectory(*this, Evidence)) return false;
    const FString Directory = FPaths::Combine(Evidence, TEXT("packages")) + TEXT("/");
    const FString Root = TEXT("/SnookerTableTest") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT("/");
    const auto Mount = FPackageName::RegisterMountPoint(Root, Directory);
    if (!TestTrue(TEXT("Mount the evidence package directory"), Mount.IsValid())) return false;

    TArray<FString> PackageNames;
    ON_SCOPE_EXIT
    {
        TArray<UPackage*> LoadedPackages;
        for (const FString& Name : PackageNames)
        {
            if (UPackage* Package = FindPackage(nullptr, *Name)) LoadedPackages.Add(Package);
        }
        if (!LoadedPackages.IsEmpty())
        {
            FText Error;
            UPackageTools::UnloadPackages(LoadedPackages, Error, true);
        }
        FPackageName::UnRegisterMountPoint(Mount);
    };
    const TCHAR* Names[] = {TEXT("Standard"), TEXT("Training")};
    TArray<TWeakObjectPtr<UTableDefinitionAsset>> Originals;
    TArray<UPackage*> Packages;
    TArray<FString> InputTexts;
    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    for (const TCHAR* Name : Names)
    {
        const FString File = TEXT("table-") + FString(Name).ToLower() + TEXT(".snooker");
        FString Input;
        if (!TestTrue(TEXT("Read shared fixture ") + File,
            FFileHelper::LoadFileToString(Input, *FPaths::Combine(Evidence, TEXT("inputs"), File)))) return false;
        InputTexts.Add(Input);
        const FString AssetName = FString(TEXT("DA_")) + Name;
        const FString PackageName = Root + AssetName;
        UPackage* Package = CreatePackage(*PackageName);
        PackageNames.Add(PackageName);
        Packages.Add(Package);
        UTableDefinitionAsset* Asset = NewObject<UTableDefinitionAsset>(Package, FName(*AssetName), RF_Public | RF_Standalone);
        Originals.Add(Asset);
        Asset->DefinitionText = MoveTemp(Input);
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        if (!TestTrue(TEXT("Save ") + AssetName, UPackage::SavePackage(Package, Asset, *Filename, SaveArgs)) ||
            !TestTrue(TEXT("Nonempty .uasset ") + AssetName, IFileManager::Get().FileSize(*Filename) > 0)) return false;
    }
    FText UnloadError;
    if (!UPackageTools::UnloadPackages(Packages, UnloadError))
    {
        AddError(TEXT("Unload authored tables: ") + UnloadError.ToString());
        return false;
    }
    Packages.Reset();

    double FirstWidth = 0, FirstHeight = 0;
    for (int32 Index = 0; Index < PackageNames.Num(); ++Index)
    {
        const FString& Name = PackageNames[Index];
        if (!TestFalse(TEXT("Original asset released ") + Name, Originals[Index].IsValid()) ||
            !TestNull(TEXT("Package absent before disk reload ") + Name, FindPackage(nullptr, *Name))) return false;
        const FString ObjectPath = Name + TEXT(".") + FPackageName::GetShortName(Name);
        UTableDefinitionAsset* Loaded = LoadObject<UTableDefinitionAsset>(nullptr, *ObjectPath);
        if (!TestNotNull(TEXT("Reload .uasset ") + Name, Loaded)) return false;
        TestEqual(TEXT("Authored table text survives serialization ") + Name, Loaded->DefinitionText, InputTexts[Index]);
        FDataValidationContext Validation;
        TestTrue(TEXT("Editor validates ") + Name, Loaded->IsDataValid(Validation) == EDataValidationResult::Valid);
        Snooker::TableDefinition Table;
        FString Error = TEXT("stale error");
        if (!Loaded->TryToCore(Table, Error))
        {
            AddError(TEXT("Import ") + Name + TEXT(": ") + Error);
            return false;
        }
        TestTrue(TEXT("Successful import clears the error"), Error.IsEmpty());
        const double Width = Table.Table.Max.X - Table.Table.Min.X;
        const double Height = Table.Table.Max.Y - Table.Table.Min.Y;
        if (Index == 0) { FirstWidth = Width; FirstHeight = Height; }
        else TestTrue(TEXT("Second authored table changes both dimensions"), Width != FirstWidth && Height != FirstHeight);
        TestTrue(TEXT("Fixture exercises every table record category"), !Table.Cushions.empty() && !Table.Pockets.empty() &&
            !Table.Spots.empty() && !Table.InitialBalls.empty());

        const FString File = TEXT("table-") + FString(Names[Index]).ToLower() + TEXT(".snooker");
        const std::string Canonical = Table.Serialize();
        TArray<uint8> Reference;
        if (!TestTrue(TEXT("Read standalone CLI bytes ") + File,
            FFileHelper::LoadFileToArray(Reference, *FPaths::Combine(Evidence, TEXT("cli"), File)))) return false;
        TestTrue(TEXT("All canonical table bytes equal CLI ") + File,
            static_cast<size_t>(Reference.Num()) == Canonical.size() &&
            FMemory::Memcmp(Reference.GetData(), Canonical.data(), Canonical.size()) == 0);
        const FString OutputPath = FPaths::Combine(Evidence, TEXT("ue"), File);
        const TArrayView<const uint8> Bytes(reinterpret_cast<const uint8*>(Canonical.data()), static_cast<int32>(Canonical.size()));
        TestTrue(TEXT("Write independent UE bytes ") + File, FFileHelper::SaveArrayToFile(Bytes, *OutputPath));
        AddInfo(FString::Printf(TEXT("%s disk load -> %s, table %.6g x %.6g m, %d canonical bytes"),
            *Name, UTF8_TO_TCHAR(Table.ParameterVersion.c_str()), Width, Height, Bytes.Num()));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerTableAssetInvalidInputs, "Snooker.Data.TableDefinition.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerTableAssetInvalidInputs::RunTest(const FString& Parameters)
{
    FString Evidence;
    if (!TableEvidenceDirectory(*this, Evidence)) return false;
    UTableDefinitionAsset* Asset = NewObject<UTableDefinitionAsset>();
    if (!TestTrue(TEXT("Read valid control table"), FFileHelper::LoadFileToString(Asset->DefinitionText,
        *FPaths::Combine(Evidence, TEXT("inputs/table-standard.snooker"))))) return false;
    Snooker::TableDefinition Control;
    FString Error;
    if (!TestTrue(TEXT("Control imports successfully"), Asset->TryToCore(Control, Error))) return false;
    const std::string Before = Control.Serialize();
    auto CheckRejected = [&](const TCHAR* Label, const FString& InvalidText)
    {
        Asset->DefinitionText = InvalidText;
        Snooker::TableDefinition Output = Control;
        Error.Reset();
        TestFalse(Label, Asset->TryToCore(Output, Error));
        TestFalse(FString(Label) + TEXT(" gives the reason"), Error.IsEmpty());
        TestTrue(FString(Label) + TEXT(" preserves the output table"), Output.Serialize() == Before);
        FDataValidationContext Validation;
        TestTrue(FString(Label) + TEXT(" fails Editor validation"),
            Asset->IsDataValid(Validation) == EDataValidationResult::Invalid && Validation.GetNumErrors() > 0);
        AddInfo(FString(Label) + TEXT(": ") + Error);
    };
    const FString ValidText(UTF8_TO_TCHAR(Before.c_str()));
    CheckRejected(TEXT("Unknown table schema"), ValidText.Replace(TEXT("snooker-table-v1"), TEXT("unknown-schema")));
    CheckRejected(TEXT("Trailing record"), ValidText + TEXT("unexpected\n"));
    Snooker::TableDefinition Invalid = Control;
    Invalid.Cloth.Max.X = Invalid.Table.Max.X + 1.0;
    CheckRejected(TEXT("Cloth outside table"), UTF8_TO_TCHAR(Invalid.Serialize().c_str()));
    Invalid = Control;
    Invalid.InitialBalls.push_back(Control.InitialBalls.front());
    CheckRejected(TEXT("Duplicate ball ID"), UTF8_TO_TCHAR(Invalid.Serialize().c_str()));
    return true;
}

#endif
