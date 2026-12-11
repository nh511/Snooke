#pragma once

#include "Commandlets/Commandlet.h"
#include "SnookerCreateInputCommandlet.generated.h"

// One-time editor authoring tool. Never regenerates or overwrites saved player mappings.
UCLASS()
class USnookerCreateInputCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    int32 Main(const FString& Params) override;
};
