#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Data/PocketProfile.h>
#include "PocketProfileAsset.generated.h"

/** Pocket geometry, capture and ejection parameters in PhysicsCore units. */
UCLASS()
class SNOOKERPHYSICSUE_API UPocketProfileAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    /** Must match the ProfileId of each table pocket using this profile. */
    UPROPERTY(EditAnywhere, Category = "Pocket")
    FString Id;

    UPROPERTY(EditAnywhere, Category = "Pocket")
    FString ParameterVersion;

    /** Positive mouth width, matching the table pocket's opening. */
    UPROPERTY(EditAnywhere, Category = "Pocket|Mouth", meta = (Units = "m", ClampMin = "0"))
    double OpeningWidth = 0;

    UPROPERTY(EditAnywhere, Category = "Pocket|Mouth", meta = (Units = "m", ClampMin = "0"))
    double JawRadius = 0;

    /** Signed jaw angle from -pi/2 to pi/2. */
    UPROPERTY(EditAnywhere, Category = "Pocket|Mouth", meta = (Units = "rad"))
    double JawAngle = 0;

    /** Positive depth below the cloth, matching the table pocket's depth. */
    UPROPERTY(EditAnywhere, Category = "Pocket|Floor", meta = (Units = "m", ClampMin = "0"))
    double BottomDepth = 0;

    /** Angle from horizontal, below pi/2. A finite floor requires a positive slope. */
    UPROPERTY(EditAnywhere, Category = "Pocket|Floor", meta = (Units = "rad", ClampMin = "0"))
    double BottomSlope = 0;

    /** Positive capture threshold at or above the bottom of the pocket. */
    UPROPERTY(EditAnywhere, Category = "Pocket|Response", meta = (Units = "m", ClampMin = "0"))
    double CaptureDepth = 0;

    UPROPERTY(EditAnywhere, Category = "Pocket|Response", meta = (ClampMin = "0", ClampMax = "1"))
    double JawRestitution = 0;

    UPROPERTY(EditAnywhere, Category = "Pocket|Response", meta = (Units = "m/s", ClampMin = "0"))
    double EjectionSpeedThreshold = 0;

    /** On failure, reports the core validator's reason without changing OutProfile. */
    bool TryToCore(Snooker::PocketProfile& OutProfile, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
