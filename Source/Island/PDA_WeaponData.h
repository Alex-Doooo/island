#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PDA_WeaponData.generated.h"

class AProjectileBase;
class AWeaponBase;

UENUM(BlueprintType)
enum class EWeaponType : uint8 { Unarmed, OneHandedSword, TwoHandedClub, Bow };

UCLASS(BlueprintType)
class ISLAND_API UPDA_WeaponData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) EWeaponType Type = EWeaponType::Unarmed;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TSubclassOf<AWeaponBase> WeaponClass;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FName HandSocket = TEXT("hand_r");
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FTransform Grip = FTransform::Identity;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TSubclassOf<UAnimInstance> StanceLayer;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TArray<TObjectPtr<UAnimMontage>> ComboMontages;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TObjectPtr<UAnimMontage> HitReact;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0")) float Damage = 20;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0")) float StaminaCost = 12;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0.1")) float AttackRate = 1;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="1")) float AttackRange = 155;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="1")) float TraceRadius = 12;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TSubclassOf<AProjectileBase> ProjectileClass;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FName ArrowSocket = TEXT("ArrowSpawn");
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) bool bFullBodyFinisher = true;

    bool NeedsRoot(int32 Index) const
    {
        return Type == EWeaponType::TwoHandedClub ||
            (Type == EWeaponType::OneHandedSword && bFullBodyFinisher && ComboMontages.Num() > 1 && Index == ComboMontages.Num()-1);
    }
};
