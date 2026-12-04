#include "BallDefinitionAsset.h"

#include "SnookerTypeConversions.h"
#include <Snooker/Data/PhysicsBundleSchema.h>

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UBallDefinitionAsset::UBallDefinitionAsset()
{
    const Snooker::BallDefinition Defaults;
    RadiusCentimeters = Snooker::MetersToCentimeters(Defaults.RadiusMeters);
    MassKg = Defaults.MassKg;
    MaterialProfileId = UTF8_TO_TCHAR(Defaults.MaterialProfileId.c_str());
}

void UBallDefinitionAsset::PostInitProperties()
{
    Super::PostInitProperties();
    // Leave the class default empty so a new asset saves its schema as a property delta.
    // Loading must retain the version (or missing version) that was actually saved.
    if (SchemaVersion.IsEmpty() && !HasAnyFlags(RF_ClassDefaultObject | RF_NeedLoad | RF_WasLoaded))
    {
        SchemaVersion = UTF8_TO_TCHAR(Snooker::PhysicsBundleSchema);
    }
}

bool UBallDefinitionAsset::TryToCore(Snooker::BallDefinition& OutDefinition, FString& OutError) const
{
    if (!SchemaVersion.Equals(UTF8_TO_TCHAR(Snooker::PhysicsBundleSchema), ESearchCase::CaseSensitive))
    {
        OutError = FString::Printf(TEXT("Unsupported ball schema '%s' (expected %s)"),
                                   *SchemaVersion, UTF8_TO_TCHAR(Snooker::PhysicsBundleSchema));
        return false;
    }

    Snooker::BallDefinition Candidate;
    const FString TypeToken = StaticEnum<ESnookerBallType>()->GetNameStringByValue(static_cast<int64>(BallType));
    if (!Snooker::TryParseBallType(TCHAR_TO_UTF8(*TypeToken), Candidate.Type))
    {
        OutError = FString::Printf(TEXT("Unknown ball type %u"), static_cast<uint32>(BallType));
        return false;
    }

    if (SnookerUE::Conversions::UEPositionToCore(InitialPositionCentimeters, Candidate.InitialPositionMeters)
        != SnookerUE::Conversions::EConversionResult::Success)
    {
        OutError = TEXT("Ball initial position must be finite");
        return false;
    }

    Candidate.Id = BallId;
    Candidate.RadiusMeters = Snooker::CentimetersToMeters(RadiusCentimeters);
    Candidate.MassKg = MassKg;
    const FTCHARToUTF8 Profile(*MaterialProfileId, MaterialProfileId.Len() + 1);
    Candidate.MaterialProfileId.assign(Profile.Get(), Profile.Length());

    std::string Error;
    if (!Candidate.IsValid(&Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    OutDefinition = MoveTemp(Candidate);
    OutError.Reset();
    return true;
}

#if WITH_EDITOR
EDataValidationResult UBallDefinitionAsset::IsDataValid(FDataValidationContext& Context) const
{
    const EDataValidationResult ParentResult = Super::IsDataValid(Context);
    Snooker::BallDefinition Definition;
    FString Error;
    if (!TryToCore(Definition, Error))
    {
        Context.AddError(FText::FromString(Error));
        return EDataValidationResult::Invalid;
    }
    return CombineDataValidationResults(ParentResult, EDataValidationResult::Valid);
}
#endif
