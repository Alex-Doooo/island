#include "AC_CombatComponent.h"
#include "BPI_CombatInterface.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

static UAnimInstance* GetCombatAnimation(AActor* Owner)
{
    if (!Owner || !Owner->Implements<UBPI_CombatInterface>()) return nullptr;
    auto* Mesh = IBPI_CombatInterface::Execute_GetCombatMesh(Owner);
    return Mesh ? Mesh->GetAnimInstance() : nullptr;
}

void UAC_CombatComponent::BeginPlay()
{
    Super::BeginPlay();
    Stamina = MaxStamina;
}

void UAC_CombatComponent::Regenerate()
{
    Stamina = FMath::Min(MaxStamina, Stamina + RegenPerSecond * .1f);
    if (Stamina >= MaxStamina || RegenPerSecond <= 0)
        GetWorld()->GetTimerManager().ClearTimer(RegenTimer);
}

void UAC_CombatComponent::SetComboWindow(bool bOpen)
{
    bCanCombo = bOpen && ActiveAttack.IsValid() && !bIsDodging;
}

void UAC_CombatComponent::ResetCombo(UAnimMontage* Montage, bool)
{
    if (Montage != ActiveAttack.Get()) return;
    ActiveAttack.Reset();
    ComboIndex = 0;
    bCanCombo = false;
}

bool UAC_CombatComponent::TriggerAttack()
{
    auto* Anim = GetCombatAnimation(GetOwner());
    if (!Anim || bIsDodging || !AttackMontage || AttackMontage == DodgeMontage) return false;
    if (ActiveAttack.IsValid())
    {
        if (!bCanCombo || ActiveAttack.Get() != AttackMontage || !Anim->Montage_IsPlaying(AttackMontage)) return false;
        const FName Next(*FString::Printf(TEXT("Attack_%02d"), ComboIndex + 1));
        if (!AttackMontage->IsValidSectionName(Next)) return false;
        bCanCombo = false;
        ++ComboIndex;
        Anim->Montage_JumpToSection(Next, AttackMontage);
        return true;
    }
    if (Anim->IsAnyMontagePlaying() || Anim->Montage_Play(AttackMontage) <= 0.f) return false;
    ActiveAttack = AttackMontage;
    ComboIndex = 1;
    FOnMontageBlendingOutStarted Out;
    Out.BindUObject(this, &UAC_CombatComponent::ResetCombo);
    Anim->Montage_SetBlendingOutDelegate(Out, AttackMontage);
    return true;
}

bool UAC_CombatComponent::TryDodgeToLocation(FVector TacticalPoint)
{
    if (!GetOwner()) return false;
    const FVector Offset = TacticalPoint - GetOwner()->GetActorLocation();
    return Offset.SizeSquared2D() > 1.0 && TryDodge(Offset.GetSafeNormal2D());
}

bool UAC_CombatComponent::TryDodge(FVector WorldDirection)
{
    auto* Pawn = Cast<ACharacter>(GetOwner());
    if (!Pawn || !DodgeMontage || bIsDodging || Pawn->bIsCrouched || WorldDirection.ContainsNaN() ||
        Stamina < DodgeCost || !DodgeMontage->HasRootMotion() || !DodgeMontage->IsValidSlot(TEXT("FullBody")) ||
        !Pawn->GetCharacterMovement()->IsMovingOnGround()) return false;
    auto* Anim = GetCombatAnimation(Pawn);
    if (!Anim) return false;
    UAnimMontage* Cancel = ActiveAttack.Get();
    // Never cancel an unrelated montage such as a hit reaction or a stun.
    for (const FAnimMontageInstance* Instance : Anim->MontageInstances)
    {
        if (Instance && Instance->IsActive() && Instance->Montage != Cancel) return false;
    }
    WorldDirection.Z = 0;

    // The sample provides a forward roll. Snap to the closest local cardinal axis once.
    const FVector Local = Pawn->GetActorQuat().UnrotateVector(WorldDirection);
    const float Angle = Local.SizeSquared2D() < 0.0225 ? 0.f :
        FMath::GridSnap(static_cast<float>(Local.Rotation().Yaw), 90.f);
    const FRotator Start = Pawn->GetActorRotation();
    Pawn->SetActorRotation(FRotator(0, Start.Yaw + Angle, 0));
    bIsDodging = true;
    bClosing = false;
    if (Anim->Montage_Play(DodgeMontage, 1.f, EMontagePlayReturnType::Duration, 0.f, false) <= 0.f)
    {
        Pawn->SetActorRotation(Start);
        Finish(DodgeMontage, true);
        return false;
    }
    // Same-group attacks already blend out when the dodge starts.
    if (Cancel && Anim->Montage_IsActive(Cancel)) Anim->Montage_Stop(.08f, Cancel);
    ResetCombo(Cancel, true);
    GetWorld()->GetTimerManager().ClearTimer(RegenTimer);
    Stamina = FMath::Max(0.f, Stamina - DodgeCost);
    Pawn->ConsumeMovementInputVector();
    FOnMontageBlendingOutStarted Out;
    Out.BindUObject(this, &UAC_CombatComponent::BlendOut);
    Anim->Montage_SetBlendingOutDelegate(Out, DodgeMontage);
    FOnMontageEnded End;
    End.BindUObject(this, &UAC_CombatComponent::Finish);
    Anim->Montage_SetEndDelegate(End, DodgeMontage);
    return true;
}

void UAC_CombatComponent::Window(bool bOpen, UAnimSequenceBase* Source)
{
    if (Source == DodgeMontage) bIsInvulnerable = bOpen && bIsDodging && !bClosing;
}

void UAC_CombatComponent::BlendOut(UAnimMontage*, bool)
{
    bClosing = true;
    bIsInvulnerable = false;
}

void UAC_CombatComponent::Finish(UAnimMontage*, bool)
{
    bIsInvulnerable = false;
    bIsDodging = false;
    if (Stamina < MaxStamina && RegenPerSecond > 0)
        GetWorld()->GetTimerManager().SetTimer(RegenTimer, this, &UAC_CombatComponent::Regenerate,
            .1f, true, RegenDelay + .1f);
}

void UAC_CombatComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorld()->GetTimerManager().ClearTimer(RegenTimer);
    bIsInvulnerable = bIsDodging = false;
    ResetCombo(ActiveAttack.Get(), true);
    Super::EndPlay(Reason);
}

static void SetDodgeWindow(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Source, bool bOpen)
{
    AActor* Owner = Mesh ? Mesh->GetOwner() : nullptr;
    if (!Owner || !Owner->Implements<UBPI_CombatInterface>() ||
        IBPI_CombatInterface::Execute_GetCombatMesh(Owner) != Mesh) return;
    if (auto* Combat = IBPI_CombatInterface::Execute_GetCombatComponent(Owner))
        Combat->Window(bOpen, Source);
}

void UANS_Invulnerability::NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Source, float, const FAnimNotifyEventReference&)
{
    SetDodgeWindow(Mesh, Source, true);
}

void UANS_Invulnerability::NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Source, const FAnimNotifyEventReference&)
{
    SetDodgeWindow(Mesh, Source, false);
}
