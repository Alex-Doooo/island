#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BPI_CombatInterface.generated.h"

class UAC_CombatComponent;

UINTERFACE(BlueprintType)
class ISLAND_API UBPI_CombatInterface : public UInterface
{
    GENERATED_BODY()
};

class ISLAND_API IBPI_CombatInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Combat")
    UAC_CombatComponent* GetCombatComponent() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Combat")
    USkeletalMeshComponent* GetCombatMesh() const;
};
