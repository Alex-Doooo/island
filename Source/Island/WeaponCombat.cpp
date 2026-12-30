#include "AC_CombatComponent.h"
#include "BPI_CombatInterface.h"
#include "WeaponBase.h"
#include "ProjectileBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier_SkewWarp.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

UAC_CombatComponent* UAC_CombatComponent::Of(AActor* Actor)
{
    return IsValid(Actor) && Actor->Implements<UBPI_CombatInterface>()
        ? IBPI_CombatInterface::Execute_GetCombatComponent(Actor) : nullptr;
}

static bool Opponents(AActor* A, AActor* B)
{
    auto* P = Cast<APawn>(A);
    auto* Q = Cast<APawn>(B);
    return P && Q && P != Q && P->IsPlayerControlled() != Q->IsPlayerControlled();
}

bool UAC_CombatComponent::DealHit(AActor* Source, AActor* Victim, float Damage, AActor* Causer)
{
    auto* Other = Of(Victim);
    if (!Other || !Opponents(Source, Victim) || Other->bIsInvulnerable || Other->Health <= 0) return false;
    return UGameplayStatics::ApplyDamage(Victim, Damage, Source->GetInstigatorController(), Causer, nullptr) > 0;
}

bool UAC_CombatComponent::Equip(UPDA_WeaponData* Data)
{
    if (bIsDodging || IsAttacking() || bQueued || Health <= 0 || !Of(GetOwner())) return false;
    auto* Mesh = IBPI_CombatInterface::Execute_GetCombatMesh(GetOwner());
    auto* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    if (!Anim) return false;
    AWeaponBase* Next = nullptr;
    if (Data && Data->Type != EWeaponType::Unarmed)
    {
        FActorSpawnParameters Params;
        Params.Owner = GetOwner();
        Params.Instigator = Cast<APawn>(GetOwner());
        Next = GetWorld()->SpawnActor<AWeaponBase>(Data->WeaponClass ? Data->WeaponClass.Get() : AWeaponBase::StaticClass(),
            GetOwner()->GetActorTransform(), Params);
        if (!Next || !Next->AttachWeapon(Mesh, Data))
        {
            if (Next) Next->Destroy();
            return false;
        }
    }
    if (WeaponData && WeaponData->StanceLayer) Anim->UnlinkAnimClassLayers(WeaponData->StanceLayer);
    if (Weapon) Weapon->Destroy();
    Weapon = Next;
    WeaponData = Next ? Next->Data.Get() : Data;
    if (WeaponData && WeaponData->StanceLayer) Anim->LinkAnimClassLayers(WeaponData->StanceLayer);
    return true;
}

AActor* UAC_CombatComponent::FindTarget(float Range) const
{
    auto* Owner = GetOwner();
    TArray<FOverlapResult> Nearby;
    GetWorld()->OverlapMultiByObjectType(Nearby, Owner->GetActorLocation(), FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Range), FCollisionQueryParams(SCENE_QUERY_STAT(WeaponTarget), false, Owner));
    AActor* Best = nullptr;
    for (auto& Item : Nearby)
    {
        auto* Actor = Item.GetActor();
        if (!Opponents(Owner, Actor) || !Of(Actor) || Of(Actor)->Health <= 0) continue;
        const FVector Delta = Actor->GetActorLocation() - Owner->GetActorLocation();
        if (Delta.Size() > Range || FVector::DotProduct(Delta.GetSafeNormal2D(), Owner->GetActorForwardVector()) < .5f) continue;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(CombatLOS), false, Owner);
        Params.AddIgnoredActor(Actor);
        if (GetWorld()->LineTraceTestByChannel(Owner->GetActorLocation(), Actor->GetActorLocation(), ECC_Visibility, Params)) continue;
        Range = Delta.Size();
        Best = Actor;
    }
    return Best;
}

bool UAC_CombatComponent::TriggerAttack()
{
    if (IsAttacking()) return QueueNextCombo();
    return !bQueued && StartSwing(0);
}

bool UAC_CombatComponent::QueueNextCombo()
{
    if (!WeaponData || !IsAttacking() || !bCanCombo || bQueued ||
        !WeaponData->ComboMontages.IsValidIndex(ComboIndex) || Stamina < WeaponData->StaminaCost) return false;
    bQueued = true;
    bCanCombo = false;
    return true;
}

bool UAC_CombatComponent::StartSwing(int32 Index)
{
    if (Health <= 0 || bIsDodging || !Of(GetOwner())) return false;
    auto* Mesh = IBPI_CombatInterface::Execute_GetCombatMesh(GetOwner());
    auto* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    if (!Anim || (Index == 0 && Anim->IsAnyMontagePlaying())) return false;
    UAnimMontage* M = AttackMontage;
    float Rate = 1, Cost = 0;
    bool Root = false;
    if (WeaponData)
    {
        if (!Weapon || !WeaponData->ComboMontages.IsValidIndex(Index)) return false;
        M = WeaponData->ComboMontages[Index];
        Rate = WeaponData->AttackRate;
        Cost = WeaponData->StaminaCost;
        Root = WeaponData->NeedsRoot(Index);
        if (!M || !M->IsValidSlot(Root ? TEXT("FullBody") : TEXT("UpperBody")) ||
            Root != M->HasRootMotion() || Cost > Stamina || Rate <= 0) return false;
    }
    if (!M || M == DodgeMontage || Anim->Montage_Play(M, Rate, EMontagePlayReturnType::Duration, 0, false) <= 0) return false;
    Stamina -= Cost;
    GetWorld()->GetTimerManager().ClearTimer(RegenTimer);
    ActiveAttack = M;
    ComboIndex = Index + 1;
    bQueued = bFired = bCanCombo = false;
    HitThisSwing.Reset();
    FOnMontageBlendingOutStarted Out;
    Out.BindUObject(this, &UAC_CombatComponent::ResetCombo);
    Anim->Montage_SetBlendingOutDelegate(Out, M);
    if (!WeaponData || WeaponData->Type == EWeaponType::Bow) return true;
    if (auto* Victim = FindTarget(WeaponData->AttackRange))
    {
        const FVector Pos = GetOwner()->GetActorLocation();
        FRotator Turn = GetOwner()->GetActorRotation();
        Turn.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Turn.Yaw, (Victim->GetActorLocation()-Pos).Rotation().Yaw), -20.f, 20.f);
        auto* Warp = GetOwner()->FindComponentByClass<UMotionWarpingComponent>();
        if (Root && Warp)
        {
            Warp->AddOrUpdateWarpTargetFromTransform(TEXT("MeleeFacing"), FTransform(Turn,Pos));
            URootMotionModifier_SkewWarp::AddRootMotionModifierSkewWarp(Warp, M, 0, M->GetPlayLength()*.38f,
                TEXT("MeleeFacing"), EWarpPointAnimProvider::None, FTransform::Identity, NAME_None, false, true, true);
        }
        else GetOwner()->SetActorRotation(Turn);
    }
    return true;
}

void UAC_CombatComponent::ResetCombo(UAnimMontage* Montage, bool bInterrupted)
{
    if (Montage != ActiveAttack.Get()) return;
    ActiveAttack.Reset();
    bCanCombo = false;
    if (bQueued && !bInterrupted && !bIsDodging && Health > 0)
    {
        ComboTimer = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UAC_CombatComponent::ContinueCombo);
        return;
    }
    ComboIndex = 0;
    bQueued = false;
    if (!bIsDodging) ScheduleRegen();
}

void UAC_CombatComponent::ContinueCombo()
{
    if (!bQueued) return;
    bQueued = false;
    if (!StartSwing(ComboIndex))
    {
        ComboIndex = 0;
        ScheduleRegen();
    }
}

void UAC_CombatComponent::StopAttack()
{
    GetWorld()->GetTimerManager().ClearTimer(ComboTimer);
    bQueued = bCanCombo = false;
    ComboIndex = 0;
    if (auto* M = ActiveAttack.Get())
    {
        if (auto* Mesh = IBPI_CombatInterface::Execute_GetCombatMesh(GetOwner()))
            if (auto* Anim = Mesh->GetAnimInstance()) Anim->Montage_Stop(.08f, M);
        if (ActiveAttack.IsValid()) ResetCombo(M, true);
    }
}

void UAC_CombatComponent::ReceiveHit(float Damage, AActor* Causer)
{
    if (bIsInvulnerable || Health <= 0) return;
    Health = FMath::Max(0.f, Health - Damage);
    if (bIsDodging) return;
    StopAttack();
    if (WeaponData && WeaponData->HitReact)
    {
        auto* Mesh = IBPI_CombatInterface::Execute_GetCombatMesh(GetOwner());
        if (Mesh && Mesh->GetAnimInstance()) Mesh->GetAnimInstance()->Montage_Play(WeaponData->HitReact);
    }
    OnHitReact.Broadcast(Damage, Causer);
}

void UAC_CombatComponent::ComboWindow(UAnimSequenceBase* Source, bool bOpen)
{
    if (ActiveAttack.Get() == Source) SetComboWindow(bOpen && !bQueued);
}

void UAC_CombatComponent::TraceSwing(UAnimSequenceBase* Source)
{
    if (!Weapon || !WeaponData || !GetOwner()->HasAuthority() || ActiveAttack.Get() != Source || WeaponData->Type == EWeaponType::Bow) return;
    const FVector A = Weapon->Socket(TEXT("TraceStart")), B = Weapon->Socket(TEXT("TraceEnd"));
    TArray<FHitResult> Hits;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(IslandSwing),false,GetOwner());
    Query.AddIgnoredActor(Weapon);
    GetWorld()->SweepMultiByObjectType(Hits,A,B,FQuat::Identity,FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeSphere(WeaponData->TraceRadius),Query);
    for (const auto& Hit : Hits)
    {
        auto* Victim = Hit.GetActor();
        if (!Victim || HitThisSwing.Contains(Victim)) continue;
        FCollisionQueryParams LOS = Query;
        LOS.AddIgnoredActor(Victim);
        if (GetWorld()->LineTraceTestByChannel(GetOwner()->GetActorLocation(),Victim->GetActorLocation(),ECC_Visibility,LOS)) continue;
        HitThisSwing.Add(Victim);
        DealHit(GetOwner(), Victim, WeaponData->Damage, Weapon);
    }
}

void UAC_CombatComponent::ReleaseArrow(UAnimSequenceBase* Source)
{
    auto* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn || !Pawn->HasAuthority() || ActiveAttack.Get() != Source || bFired || !Weapon ||
        !WeaponData || WeaponData->Type != EWeaponType::Bow || !WeaponData->ProjectileClass) return;
    const FVector Start = Weapon->Socket(WeaponData->ArrowSocket);
    FVector Aim;
    if (auto* PC = Cast<APlayerController>(Pawn->GetController()))
    {
        FVector View;
        FRotator Rotation;
        PC->GetPlayerViewPoint(View,Rotation);
        Aim = View + Rotation.Vector()*WeaponData->AttackRange;
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, View, Aim, ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(IslandAim),false,Pawn)))
            Aim = Hit.ImpactPoint;
    }
    else if (Target.IsValid()) Aim = Target->GetActorLocation();
    else return;
    bFired = true;
    FActorSpawnParameters Params;
    Params.Owner = Pawn;
    Params.Instigator = Pawn;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (auto* Arrow = GetWorld()->SpawnActor<AProjectileBase>(WeaponData->ProjectileClass, Start, (Aim-Start).Rotation(), Params))
        Arrow->Launch(Aim-Start,WeaponData->Damage);
}
