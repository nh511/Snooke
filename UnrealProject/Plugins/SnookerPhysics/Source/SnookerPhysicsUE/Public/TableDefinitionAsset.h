#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include <Snooker/Data/TableDefinition.h>
#include "TableDefinitionAsset.generated.h"

/** A table configuration stored in the same text format read by the standalone core. */
UCLASS()
class SNOOKERPHYSICSUE_API UTableDefinitionAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    /** Paste or edit a complete snooker-table-v1 definition. Positions and dimensions are in core table-local meters. */
    UPROPERTY(EditAnywhere, Category = "Table", meta = (MultiLine = "true"))
    FString DefinitionText;

    /** On failure, returns the core parser's reason and preserves OutDefinition. Success clears OutError. */
    bool TryToCore(Snooker::TableDefinition& OutDefinition, FString& OutError) const;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
