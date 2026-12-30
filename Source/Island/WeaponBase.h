#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class UPDA_WeaponData;
UCLASS()
class ISLAND_API AWeaponBase : public AActor
{
    GENERATED_BODY()
public:
    AWeaponBase();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UPDA_WeaponData> Data;
    bool AttachWeapon(USkeletalMeshComponent* Hand, UPDA_WeaponData* InData);
    FVector Socket(FName Name) const;
};
