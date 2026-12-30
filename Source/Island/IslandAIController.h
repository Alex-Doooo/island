#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "BehaviorTree/BTTaskNode.h"
#include "IslandAIController.generated.h"

UCLASS()
class ISLAND_API AIslandAIController : public AAIController
{
    GENERATED_BODY()
public:
    AIslandAIController();
    virtual void OnPossess(APawn* InPawn) override;
    void Decide();
    UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="0",ClampMax="1")) float DodgeChance = .35f;
    UPROPERTY(EditDefaultsOnly, Category="Combat") float AttackInterval = 1.65f;
private:
    UPROPERTY() TObjectPtr<class UAISenseConfig_Sight> Sight;
    UPROPERTY() TObjectPtr<UBehaviorTree> CombatTree;
    float NextAttack = 0;
    float NextDodge = 0;
    bool bSawSwing = false;
};

UCLASS()
class ISLAND_API UBTTask_IslandDuel : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UBTTask_IslandDuel();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent&,uint8*) override;
    virtual void TickTask(UBehaviorTreeComponent&,uint8*,float) override;
};
