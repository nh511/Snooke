#include "ClothProfileAsset.h"

#include <Snooker/Service/PocketSimulation.h>

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UClothProfileAsset::UClothProfileAsset()
{
    const Snooker::ClothProfile Defaults = Snooker::PocketSimulationConfig{}.Cloth;
    ParameterVersion = UTF8_TO_TCHAR(Defaults.ParameterVersion.c_str());
    Condition = UTF8_TO_TCHAR(Defaults.Condition.c_str());
    Sliding = Defaults.Sliding;
    Rolling = Defaults.Rolling;
    Spin = Defaults.Spin;
    SleepLinearSpeed = Defaults.SleepLinearSpeed;
    SleepAngularSpeed = Defaults.SleepAngularSpeed;
    SleepPositionTolerance = Defaults.SleepPositionTolerance;
    SleepDuration = Defaults.SleepDuration;
}

bool UClothProfileAsset::TryToCore(Snooker::ClothProfile& OutProfile, FString& OutError) const
{
    const FTCHARToUTF8 VersionUtf8(*ParameterVersion, ParameterVersion.Len() + 1);
    const FTCHARToUTF8 ConditionUtf8(*Condition, Condition.Len() + 1);
    Snooker::ClothProfile Candidate;
    Candidate.ParameterVersion.assign(VersionUtf8.Get(), VersionUtf8.Length());
    Candidate.Condition.assign(ConditionUtf8.Get(), ConditionUtf8.Length());
    Candidate.Sliding = Sliding;
    Candidate.Rolling = Rolling;
    Candidate.Spin = Spin;
    Candidate.SleepLinearSpeed = SleepLinearSpeed;
    Candidate.SleepAngularSpeed = SleepAngularSpeed;
    Candidate.SleepPositionTolerance = SleepPositionTolerance;
    Candidate.SleepDuration = SleepDuration;

    std::string Error;
    if (!Candidate.IsValid(&Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    OutProfile = MoveTemp(Candidate);
    OutError.Reset();
    return true;
}

#if WITH_EDITOR
EDataValidationResult UClothProfileAsset::IsDataValid(FDataValidationContext& Context) const
{
    const EDataValidationResult ParentResult = Super::IsDataValid(Context);
    Snooker::ClothProfile Profile;
    FString Error;
    if (!TryToCore(Profile, Error))
    {
        Context.AddError(FText::FromString(Error));
        return EDataValidationResult::Invalid;
    }
    return CombineDataValidationResults(ParentResult, EDataValidationResult::Valid);
}
#endif
