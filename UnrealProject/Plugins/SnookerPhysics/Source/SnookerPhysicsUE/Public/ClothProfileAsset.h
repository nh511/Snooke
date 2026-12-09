#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Data/ClothProfile.h>
#include "ClothProfileAsset.generated.h"

/** Editor-authored cloth parameters in the SI units used by PhysicsCore. */
UCLASS()
class SNOOKERPHYSICSUE_API UClothProfileAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UClothProfileAsset();

    /** Version token for this set of physical parameters. */
    UPROPERTY(EditAnywhere, Category = "Cloth")
    FString ParameterVersion;

    /** Cloth condition token, for example "engineering" or "worn". */
    UPROPERTY(EditAnywhere, Category = "Cloth")
    FString Condition;

    UPROPERTY(EditAnywhere, Category = "Cloth|Friction", meta = (DisplayName = "Sliding Friction", ClampMin = "0"))
    double Sliding;

    UPROPERTY(EditAnywhere, Category = "Cloth|Friction", meta = (DisplayName = "Rolling Resistance", ClampMin = "0"))
    double Rolling;

    /** Rate at which the cloth damps vertical spin, in radians per second squared. */
    UPROPERTY(EditAnywhere, Category = "Cloth|Friction", meta = (DisplayName = "Spin Deceleration", ClampMin = "0"))
    double Spin;

    UPROPERTY(EditAnywhere, Category = "Cloth|Sleep", meta = (Units = "m/s", ClampMin = "0"))
    double SleepLinearSpeed;

    UPROPERTY(EditAnywhere, Category = "Cloth|Sleep", meta = (Units = "rad/s", ClampMin = "0"))
    double SleepAngularSpeed;

    UPROPERTY(EditAnywhere, Category = "Cloth|Sleep", meta = (Units = "m", ClampMin = "0"))
    double SleepPositionTolerance;

    UPROPERTY(EditAnywhere, Category = "Cloth|Sleep", meta = (Units = "s", ClampMin = "0"))
    double SleepDuration;

    /** On failure, supplies the core validator's reason and preserves OutProfile. */
    bool TryToCore(Snooker::ClothProfile& OutProfile, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
