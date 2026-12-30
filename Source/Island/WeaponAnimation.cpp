#include "WeaponAnimation.h"
#include "AC_CombatComponent.h"

void UIslandAnimInstance::NativeUpdateAnimation(float Seconds)
{
    Super::NativeUpdateAnimation(Seconds);
    auto* Combat = UAC_CombatComponent::Of(GetOwningActor());
    WeaponWeight = FMath::FInterpConstantTo(WeaponWeight, Combat && Combat->Weapon ? 1.f : 0.f, Seconds, 8.f);
    AimWeight = FMath::FInterpConstantTo(AimWeight, Combat && Combat->bAiming ? 1.f : 0.f, Seconds, 6.f);
}

void UANS_AttackTrace::NotifyBegin(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Source,float,const FAnimNotifyEventReference&)
{
    if (auto* C = UAC_CombatComponent::Of(Mesh->GetOwner())) C->TraceSwing(Source);
}
void UANS_AttackTrace::NotifyTick(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Source,float,const FAnimNotifyEventReference&)
{
    if (auto* C = UAC_CombatComponent::Of(Mesh->GetOwner())) C->TraceSwing(Source);
}
void UANS_ComboWindow::NotifyBegin(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Source,float,const FAnimNotifyEventReference&)
{
    if (auto* C = UAC_CombatComponent::Of(Mesh->GetOwner())) C->ComboWindow(Source,true);
}
void UANS_ComboWindow::NotifyEnd(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Source,const FAnimNotifyEventReference&)
{
    if (auto* C = UAC_CombatComponent::Of(Mesh->GetOwner())) C->ComboWindow(Source,false);
}
void UAN_ReleaseArrow::Notify(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Source,const FAnimNotifyEventReference&)
{
    if (auto* C = UAC_CombatComponent::Of(Mesh->GetOwner())) C->ReleaseArrow(Source);
}
