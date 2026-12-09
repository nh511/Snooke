#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Shot/CueProfile.h>
#include "CueProfileAsset.generated.h"

/** Cue dimensions, input limits and impact parameters in PhysicsCore units. */
UCLASS()
class SNOOKERPHYSICSUE_API UCueProfileAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UCueProfileAsset();

    /** Must match ShotInput::CueProfileId. */
    UPROPERTY(EditAnywhere, Category = "Cue")
    FString Id;

    UPROPERTY(EditAnywhere, Category = "Cue")
    FString ParameterVersion;

    UPROPERTY(EditAnywhere, Category = "Cue|Dimensions", meta = (Units = "m", ClampMin = "0"))
    double LengthMeters;

    UPROPERTY(EditAnywhere, Category = "Cue|Dimensions", meta = (Units = "kg", ClampMin = "0"))
    double MassKg;

    /** The tip radius also limits the reachable offset on the cue ball. */
    UPROPERTY(EditAnywhere, Category = "Cue|Dimensions", meta = (Units = "m", ClampMin = "0"))
    double TipRadiusMeters;

    UPROPERTY(EditAnywhere, Category = "Cue|Input", meta = (Units = "m", ClampMin = "0"))
    double MaxPullbackMeters;

    UPROPERTY(EditAnywhere, Category = "Cue|Input", meta = (Units = "m/s", ClampMin = "0"))
    double MaxForwardSpeedMetersPerSecond;

    /** Fraction of the cue ball radius, from zero inclusive to one exclusive. */
    UPROPERTY(EditAnywhere, Category = "Cue|Input", meta = (ClampMin = "0", UIMax = "1"))
    double MaxOffsetRadiusRatio;

    /** Impulse cap in N·s, applied by the core impact solver. */
    UPROPERTY(EditAnywhere, Category = "Cue|Impact", meta = (ClampMin = "0"))
    double MaxImpulseNewtonSeconds;

    UPROPERTY(EditAnywhere, Category = "Cue|Impact", meta = (ClampMin = "0", ClampMax = "1"))
    double TipRestitution;

    /** On failure, reports the core validator's reason without changing OutProfile. */
    bool TryToCore(Snooker::CueProfile& OutProfile, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
