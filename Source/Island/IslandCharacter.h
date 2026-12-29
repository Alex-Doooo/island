#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "IslandCharacter.generated.h"

class UInputAction;

UCLASS(ClassGroup=Combat, meta=(BlueprintSpawnableComponent))
class ISLAND_API UAC_CombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Combat")
    bool TryDodge(FVector WorldDirection);

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    bool bIsDodging = false;

    UPROPERTY(BlueprintReadOnly, Category="Combat")
    bool bDodgeInvulnerable = false;

    UPROPERTY(EditAnywhere, Category="Combat")
    TObjectPtr<UAnimMontage> DodgeMontage;

    void Window(bool bOpen);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void BlendOut(UAnimMontage*, bool);
    void Finish(UAnimMontage*, bool);
    bool bClosing = false;
};

UCLASS()
class ISLAND_API AIslandCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AIslandCharacter();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    TObjectPtr<UAC_CombatComponent> Combat;

    UPROPERTY(EditDefaultsOnly, Category="Input")
    TObjectPtr<UInputAction> DodgeAction;

    UPROPERTY(EditDefaultsOnly, Category="Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, Category="Input")
    TObjectPtr<UInputAction> JumpAction;

    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Jump() override;
    virtual void Crouch(bool bClientSimulation = false) override;
    virtual void AddMovementInput(FVector Dir, float Scale, bool bForce) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* InstigatorController, AActor* Causer) override;
private:
    void Dodge();
};

UCLASS()
class ISLAND_API UANS_Invulnerability : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    virtual void NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, float, const FAnimNotifyEventReference&) override;
    virtual void NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, const FAnimNotifyEventReference&) override;
};
