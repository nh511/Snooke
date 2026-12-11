#include "SnookerCreateInputCommandlet.h"

#include "HAL/FileManager.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
const TCHAR* InputRoot = TEXT("/Game/Snooker/Data/Input/");

template <class T>
T* NewInputAsset(const TCHAR* Name, TArray<UObject*>& Assets)
{
    UPackage* Package = CreatePackage(*(FString(InputRoot) + Name));
    T* Asset = NewObject<T>(Package, FName(Name), RF_Public | RF_Standalone);
    Assets.Add(Asset);
    return Asset;
}
}

int32 USnookerCreateInputCommandlet::Main(const FString& Params)
{
    const FString Directory = FPackageName::LongPackageNameToFilename(InputRoot);
    TArray<FString> Existing;
    IFileManager::Get().FindFiles(Existing, *(Directory / TEXT("*.uasset")), true, false);
    if (!Existing.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Refusing to overwrite input assets in %s"), *Directory);
        return 1;
    }

    TArray<UObject*> Assets;
    auto Action = [&Assets](const TCHAR* Name, EInputActionValueType Type = EInputActionValueType::Boolean)
    {
        UInputAction* Result = NewInputAsset<UInputAction>(Name, Assets);
        Result->ValueType = Type;
        return Result;
    };

    constexpr auto Axis = EInputActionValueType::Axis2D;
    UInputMappingContext* Context = NewInputAsset<UInputMappingContext>(TEXT("IMC_Snooker"), Assets);
    UInputAction* Move = Action(TEXT("IA_Move"), Axis);
    Move->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
    Context->MapKey(Move, EKeys::D);
    Context->MapKey(Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Context));
    Context->MapKey(Move, EKeys::W).Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
    auto& Back = Context->MapKey(Move, EKeys::S);
    Back.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
    Back.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));

    Context->MapKey(Action(TEXT("IA_Crouch")), EKeys::C);
    Context->MapKey(Action(TEXT("IA_Approach")), EKeys::E);
    UInputAction* Cancel = Action(TEXT("IA_Cancel"));
    Context->MapKey(Cancel, EKeys::Q);
    Context->MapKey(Cancel, EKeys::Escape);

    // Enhanced Input adds chord blockers to subsequent mappings of the same key.
    // Explicit Down keeps a stationary held button from producing a drag.
    auto Drag = [&](const TCHAR* Name, const TCHAR* HoldName, FKey Button)
    {
        UInputAction* Hold = Action(HoldName);
        Context->MapKey(Hold, Button);
        auto& Mapping = Context->MapKey(Action(Name, Axis), EKeys::Mouse2D);
        auto* Chord = NewObject<UInputTriggerChordAction>(Context);
        Chord->ChordAction = Hold;
        Mapping.Triggers.Add(Chord);
        auto* Motion = NewObject<UInputTriggerDown>(Context);
        Motion->ActuationThreshold = UE_SMALL_NUMBER;
        Mapping.Triggers.Add(Motion);
    };
    Drag(TEXT("IA_Pullback"), TEXT("IA_PullbackHold"), EKeys::LeftMouseButton);
    Drag(TEXT("IA_Spin"), TEXT("IA_SpinHold"), EKeys::MiddleMouseButton);
    Drag(TEXT("IA_Aim"), TEXT("IA_AimHold"), EKeys::RightMouseButton);
    Context->MapKey(Action(TEXT("IA_Look"), Axis), EKeys::Mouse2D);

    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    // Save the referenced actions before the mapping context.
    for (int32 Index = Assets.Num() - 1; Index >= 0; --Index)
    {
        UObject* Asset = Assets[Index];
        UPackage* Package = Asset->GetPackage();
        const FString File = FPackageName::LongPackageNameToFilename(
            Package->GetName(), FPackageName::GetAssetPackageExtension());
        if (!UPackage::SavePackage(Package, Asset, *File, Args))
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to save %s"), *File);
            return 1;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("INT-002 saved %d input assets in %s"), Assets.Num(), InputRoot);
    return 0;
}
