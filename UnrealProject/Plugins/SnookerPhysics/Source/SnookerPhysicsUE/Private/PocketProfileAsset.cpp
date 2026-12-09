#include "PocketProfileAsset.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

bool UPocketProfileAsset::TryToCore(Snooker::PocketProfile& OutProfile, FString& OutError) const
{
    const FTCHARToUTF8 IdUtf8(*Id, Id.Len() + 1);
    const FTCHARToUTF8 VersionUtf8(*ParameterVersion, ParameterVersion.Len() + 1);
    Snooker::PocketProfile Candidate;
    Candidate.Id.assign(IdUtf8.Get(), IdUtf8.Length());
    Candidate.ParameterVersion.assign(VersionUtf8.Get(), VersionUtf8.Length());
    Candidate.OpeningWidth = OpeningWidth;
    Candidate.JawRadius = JawRadius;
    Candidate.JawAngle = JawAngle;
    Candidate.BottomDepth = BottomDepth;
    Candidate.BottomSlope = BottomSlope;
    Candidate.CaptureDepth = CaptureDepth;
    Candidate.JawRestitution = JawRestitution;
    Candidate.EjectionSpeedThreshold = EjectionSpeedThreshold;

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
EDataValidationResult UPocketProfileAsset::IsDataValid(FDataValidationContext& Context) const
{
    const EDataValidationResult ParentResult = Super::IsDataValid(Context);
    Snooker::PocketProfile Profile;
    FString Error;
    if (!TryToCore(Profile, Error))
    {
        Context.AddError(FText::FromString(Error));
        return EDataValidationResult::Invalid;
    }
    return CombineDataValidationResults(ParentResult, EDataValidationResult::Valid);
}
#endif
