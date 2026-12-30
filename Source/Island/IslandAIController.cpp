#include "IslandAIController.h"
#include "AC_CombatComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

AIslandAIController::AIslandAIController()
{
    SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Senses")));
    Sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight"));
    Sight->SightRadius = 2200;
    Sight->LoseSightRadius = 2500;
    Sight->PeripheralVisionAngleDegrees = 75;
    Sight->DetectionByAffiliation.bDetectNeutrals = true;
    Sight->DetectionByAffiliation.bDetectEnemies = true;
    Sight->DetectionByAffiliation.bDetectFriendlies = false;
    GetPerceptionComponent()->ConfigureSense(*Sight);
    GetPerceptionComponent()->SetDominantSense(UAISense_Sight::StaticClass());
}

void AIslandAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (!CombatTree)
    {
        CombatTree = NewObject<UBehaviorTree>(this);
        auto* Root = NewObject<UBTComposite_Sequence>(CombatTree);
        CombatTree->RootNode = Root;
        Root->Children.AddDefaulted_GetRef().ChildTask = NewObject<UBTTask_IslandDuel>(Root);
    }
    RunBehaviorTree(CombatTree);
}

UBTTask_IslandDuel::UBTTask_IslandDuel()
{
    NodeName = TEXT("Duel: sight, spacing, dodge and attack");
    bNotifyTick = true;
    bTickIntervals = true;
}
EBTNodeResult::Type UBTTask_IslandDuel::ExecuteTask(UBehaviorTreeComponent& Tree,uint8* Memory)
{
    SetNextTickTime(Memory,.1f);
    return EBTNodeResult::InProgress;
}
void UBTTask_IslandDuel::TickTask(UBehaviorTreeComponent& Tree,uint8* Memory,float)
{
    SetNextTickTime(Memory,.1f);
    if (auto* AI = Cast<AIslandAIController>(Tree.GetAIOwner())) AI->Decide();
}

void AIslandAIController::Decide()
{
    ACharacter* Self = Cast<ACharacter>(GetPawn());
    auto* C = UAC_CombatComponent::Of(Self);
    if (!C) return;
    TArray<AActor*> Seen;
    GetPerceptionComponent()->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Seen);
    APawn* Player = nullptr;
    for (auto* Actor : Seen)
    {
        auto* P = Cast<APawn>(Actor);
        if (P && P->IsPlayerControlled() && UAC_CombatComponent::Of(P) && UAC_CombatComponent::Of(P)->Health > 0)
        {
            Player = P;
            break;
        }
    }
    C->SetTarget(Player);
    if (!Player || !C->WeaponData || C->Health <= 0)
    {
        StopMovement();
        ClearFocus(EAIFocusPriority::Gameplay);
        C->bAiming = false;
        return;
    }
    if (C->bIsDodging) return;
    const FVector Offset = Player->GetActorLocation() - Self->GetActorLocation();
    const float Distance = Offset.Size2D();
    const float Range = C->WeaponData->AttackRange;
    const float Now = GetWorld()->TimeSeconds;
    const bool Bow = C->WeaponData->Type == EWeaponType::Bow;
    C->bAiming = Bow;
    SetFocus(Player);
    // Flat gym: steer directly while sight is clear. No dependency on a baked navmesh.
    auto* Movement = Self->GetCharacterMovement();
    Movement->bOrientRotationToMovement = false;
    Movement->bUseControllerDesiredRotation = true;
    const FVector Direction = Offset.GetSafeNormal2D();
    const bool Threat = UAC_CombatComponent::Of(Player)->IsAttacking();
    const bool NewAttack = Threat && !bSawSwing;
    bSawSwing = Threat;
    if (NewAttack && Distance < 240 && Now >= NextDodge && FMath::FRand() < DodgeChance &&
        C->TryDodge(-Direction))
    {
        NextDodge = Now + 3;
        return;
    }
    if (C->IsAttacking()) return;
    if (Distance > Range*.85f)
    {
        Self->AddMovementInput(Direction, Distance > Range+150 ? 1.f : .45f);
        return;
    }
    if (Distance < Range*(Bow ? .32f : .52f))
    {
        Self->AddMovementInput(-Direction,.4f);
        return;
    }
    if (FVector::DotProduct(Self->GetActorForwardVector(), Direction) > .85f &&
        Now >= NextAttack && C->TriggerAttack()) NextAttack = Now + AttackInterval;
}
