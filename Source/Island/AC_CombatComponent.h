#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "PDA_WeaponData.h"
#include "AC_CombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FIslandHitReact, float, Damage, AActor*, Causer);

UCLASS(ClassGroup=Combat, meta=(BlueprintSpawnableComponent))
class ISLAND_API UAC_CombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") TArray<TObjectPtr<UPDA_WeaponData>> Loadout;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") int32 StartingWeapon = 0;
    UPROPERTY(BlueprintReadOnly, Category="Combat") TObjectPtr<AWeaponBase> Weapon;
    UPROPERTY(BlueprintReadOnly, Category="Combat") TObjectPtr<UPDA_WeaponData> WeaponData;
    UPROPERTY(BlueprintReadOnly, Category="Combat") bool bAiming = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float Health = 100;
    UFUNCTION(BlueprintCallable, Category="Combat") bool Equip(UPDA_WeaponData* Data);
    UFUNCTION(BlueprintCallable, Category="Combat") bool QueueNextCombo();
    UFUNCTION(BlueprintPure, Category="Combat") bool IsAttacking() const { return ActiveAttack.IsValid(); }
    UFUNCTION(BlueprintCallable, Category="Combat") void SetTarget(AActor* Actor) { Target = Actor; }
    static UAC_CombatComponent* Of(AActor* Actor);
    static bool DealHit(AActor* Source, AActor* Victim, float Damage, AActor* Causer);
    void ReceiveHit(float Damage, AActor* Causer);
    void TraceSwing(UAnimSequenceBase* Source);
    void ComboWindow(UAnimSequenceBase* Source, bool bOpen);
    void ReleaseArrow(UAnimSequenceBase* Source);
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
    bool StartSwing(int32 Index);
    void StopAttack();
    void ScheduleRegen();
    AActor* FindTarget(float Range) const;
    TWeakObjectPtr<AActor> Target;
    TSet<TWeakObjectPtr<AActor>> HitThisSwing;
    bool bQueued = false;
    bool bFired = false;
    FTimerHandle ComboTimer;
    void ContinueCombo();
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
