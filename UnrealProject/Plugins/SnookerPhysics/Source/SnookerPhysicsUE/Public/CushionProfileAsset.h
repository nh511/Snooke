#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Data/CushionProfile.h>
#include "CushionProfileAsset.generated.h"

/** A named rail material and its pocket transitions, in PhysicsCore units. */
UCLASS()
class SNOOKERPHYSICSUE_API UCushionProfileAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    /** Must match the ProfileId of the cushions in the table definition. */
    UPROPERTY(EditAnywhere, Category = "Cushion")
    FString Id;

    UPROPERTY(EditAnywhere, Category = "Cushion")
    FString ParameterVersion;

    UPROPERTY(EditAnywhere, Category = "Cushion|Response", meta = (ClampMin = "0", ClampMax = "1"))
    double Restitution = 0;

    UPROPERTY(EditAnywhere, Category = "Cushion|Response", meta = (ClampMin = "0"))
    double TangentialFriction = 0;

    /** Positive height above the cloth, matching both rail endpoints. */
    UPROPERTY(EditAnywhere, Category = "Cushion|Geometry", meta = (Units = "m", ClampMin = "0"))
    double ContactHeight = 0;

    UPROPERTY(EditAnywhere, Category = "Cushion|Geometry", meta = (Units = "m", ClampMin = "0"))
    double PocketTransitionLength = 0;

    /** Signed departure from the straight rail, in radians from -pi/2 to pi/2. */
    UPROPERTY(EditAnywhere, Category = "Cushion|Geometry", meta = (Units = "rad"))
    double PocketTransitionAngle = 0;

    /** On failure, reports the core validator's reason without changing OutProfile. */
    bool TryToCore(Snooker::CushionProfile& OutProfile, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
