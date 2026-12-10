#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "TwinLightThemeCommandlet.generated.h"

// Editor-only, repeatable GT-25 asset migration. Inspect is read-only; Apply saves assets.
UCLASS()
class UTwinLightThemeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UTwinLightThemeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
