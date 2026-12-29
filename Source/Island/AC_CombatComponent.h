#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AC_CombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FIslandHitReact, float, Damage, AActor*, Causer);

UCLASS(ClassGroup=Combat, meta=(BlueprintSpawnableComponent))
class ISLAND_API UAC_CombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Combat")
    bool TryDodge(FVector WorldDirection = FVector::ZeroVector);

    UFUNCTION(BlueprintCallable, Category="Combat")
    bool TryDodgeToLocation(FVector TacticalPoint);

    UFUNCTION(BlueprintCallable, Category="Combat")
    bool TriggerAttack();

    UFUNCTION(BlueprintCallable, Category="Combat")
    void SetComboWindow(bool bOpen);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
    TObjectPtr<UAnimMontage> AttackMontage;

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    int32 ComboIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    bool bCanCombo = false;

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    bool bIsDodging = false;

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    bool bIsInvulnerable = false;

    UPROPERTY(BlueprintAssignable, Category="Combat")
    FIslandHitReact OnHitReact;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Stamina", meta=(ClampMin="1"))
    float MaxStamina = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Stamina", meta=(ClampMin="0"))
    float DodgeCost = 20.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Stamina", meta=(ClampMin="0"))
    float RegenDelay = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Stamina", meta=(ClampMin="0"))
    float RegenPerSecond = 20.f;

    UPROPERTY(BlueprintReadOnly, Category="Combat|Stamina")
    float Stamina = 0.f;

    UPROPERTY(EditAnywhere, Category="Combat")
    TObjectPtr<UAnimMontage> DodgeMontage;

    void Window(bool bOpen, UAnimSequenceBase* Source);
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void BlendOut(UAnimMontage*, bool);
    void Finish(UAnimMontage*, bool);
    void ResetCombo(UAnimMontage*, bool);
    void Regenerate();
    FTimerHandle RegenTimer;
    TWeakObjectPtr<UAnimMontage> ActiveAttack;
    bool bClosing = false;
};

UCLASS()
class ISLAND_API UANS_Invulnerability : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    virtual void NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, float, const FAnimNotifyEventReference&) override;
    virtual void NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, const FAnimNotifyEventReference&) override;
};
