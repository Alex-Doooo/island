#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AC_CombatComponent.h"
#include "BPI_CombatInterface.h"
#include "IslandCharacter.generated.h"

class UInputAction;

UCLASS()
class ISLAND_API AIslandCharacter : public ACharacter, public IBPI_CombatInterface
{
    GENERATED_BODY()
public:
    AIslandCharacter();
    virtual UAC_CombatComponent* GetCombatComponent_Implementation() const override { return Combat; }
    virtual USkeletalMeshComponent* GetCombatMesh_Implementation() const override { return GetMesh(); }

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
