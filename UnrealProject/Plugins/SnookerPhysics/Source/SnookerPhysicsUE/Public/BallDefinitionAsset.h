#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Data/BallDefinition.h>
#include "BallDefinitionAsset.generated.h"

class UMaterialInterface;

/** Names are the BallDefinition text tokens parsed by PhysicsCore. */
UENUM()
enum class ESnookerBallType : uint8
{
    Cue,
    Red,
    Yellow,
    Green,
    Brown,
    Blue,
    Pink,
    Black
};

/** Editor-authored ball definition with a table-local UE position. */
UCLASS()
class SNOOKERPHYSICSUE_API UBallDefinitionAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UBallDefinitionAsset();
    virtual void PostInitProperties() override;

    /** Enclosing PhysicsBundle schema for this ball record. */
    UPROPERTY(VisibleAnywhere, Category = "Ball")
    FString SchemaVersion;

    UPROPERTY(EditAnywhere, Category = "Ball")
    uint32 BallId = 1;

    UPROPERTY(EditAnywhere, Category = "Ball")
    ESnookerBallType BallType = ESnookerBallType::Cue;

    UPROPERTY(EditAnywhere, Category = "Ball", meta = (Units = "cm"))
    double RadiusCentimeters;

    UPROPERTY(EditAnywhere, Category = "Ball", meta = (Units = "kg"))
    double MassKg;

    /** Ball center in centimeters in the UE table frame. */
    UPROPERTY(EditAnywhere, Category = "Ball", meta = (Units = "cm"))
    FVector InitialPositionCentimeters = FVector::ZeroVector;

    /** Engine-independent material profile token in the core ball record. */
    UPROPERTY(EditAnywhere, Category = "Ball")
    FString MaterialProfileId;

    /** Optional presentation material. Import never resolves or exports this reference. */
    UPROPERTY(EditAnywhere, Category = "Presentation")
    TSoftObjectPtr<UMaterialInterface> Material;

    /** On failure, supplies a reason and preserves OutDefinition. Success clears OutError. */
    bool TryToCore(Snooker::BallDefinition& OutDefinition, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
