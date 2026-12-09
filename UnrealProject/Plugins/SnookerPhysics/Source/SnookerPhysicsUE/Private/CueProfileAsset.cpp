#include "CueProfileAsset.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UCueProfileAsset::UCueProfileAsset()
{
    const Snooker::CueProfile Defaults;
    Id = UTF8_TO_TCHAR(Defaults.Id.c_str());
    ParameterVersion = UTF8_TO_TCHAR(Defaults.ParameterVersion.c_str());
    LengthMeters = Defaults.LengthMeters;
    MassKg = Defaults.MassKg;
    TipRadiusMeters = Defaults.TipRadiusMeters;
    MaxPullbackMeters = Defaults.MaxPullbackMeters;
    MaxForwardSpeedMetersPerSecond = Defaults.MaxForwardSpeedMetersPerSecond;
    MaxOffsetRadiusRatio = Defaults.MaxOffsetRadiusRatio;
    MaxImpulseNewtonSeconds = Defaults.MaxImpulseNewtonSeconds;
    TipRestitution = Defaults.TipRestitution;
}

bool UCueProfileAsset::TryToCore(Snooker::CueProfile& OutProfile, FString& OutError) const
{
    const FTCHARToUTF8 IdUtf8(*Id, Id.Len() + 1);
    const FTCHARToUTF8 VersionUtf8(*ParameterVersion, ParameterVersion.Len() + 1);
    Snooker::CueProfile Candidate;
    Candidate.Id.assign(IdUtf8.Get(), IdUtf8.Length());
    Candidate.ParameterVersion.assign(VersionUtf8.Get(), VersionUtf8.Length());
    Candidate.LengthMeters = LengthMeters;
    Candidate.MassKg = MassKg;
    Candidate.TipRadiusMeters = TipRadiusMeters;
    Candidate.MaxPullbackMeters = MaxPullbackMeters;
    Candidate.MaxForwardSpeedMetersPerSecond = MaxForwardSpeedMetersPerSecond;
    Candidate.MaxOffsetRadiusRatio = MaxOffsetRadiusRatio;
    Candidate.MaxImpulseNewtonSeconds = MaxImpulseNewtonSeconds;
    Candidate.TipRestitution = TipRestitution;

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
EDataValidationResult UCueProfileAsset::IsDataValid(FDataValidationContext& Context) const
{
    const EDataValidationResult ParentResult = Super::IsDataValid(Context);
    Snooker::CueProfile Profile;
    FString Error;
    if (!TryToCore(Profile, Error))
    {
        Context.AddError(FText::FromString(Error));
        return EDataValidationResult::Invalid;
    }
    return CombineDataValidationResults(ParentResult, EDataValidationResult::Valid);
}
#endif
