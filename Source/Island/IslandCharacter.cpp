#include "IslandCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"

AIslandCharacter::AIslandCharacter()
{
    Combat = CreateDefaultSubobject<UAC_CombatComponent>(TEXT("AC_CombatComponent"));
}

void AIslandCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    if (auto* Enhanced = Cast<UEnhancedInputComponent>(Input))
    {
        if (MoveAction) Enhanced->BindActionValue(MoveAction);
        if (DodgeAction) Enhanced->BindAction(DodgeAction, ETriggerEvent::Started, this, &AIslandCharacter::Dodge);
        if (JumpAction)
        {
            Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &AIslandCharacter::StopJumping);
            Enhanced->BindAction(JumpAction, ETriggerEvent::Canceled, this, &AIslandCharacter::StopJumping);
        }
    }
}

void AIslandCharacter::Dodge()
{
    auto* Input = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Input || !MoveAction) return;
    const FVector2D Axis = Input->GetBoundActionValue(MoveAction).Get<FVector2D>();
    const FRotator Yaw(0, GetControlRotation().Yaw, 0);
    Combat->TryDodge(Yaw.RotateVector(FVector(Axis.Y, Axis.X, 0)));
}

bool UAC_CombatComponent::TryDodge(FVector WorldDirection)
{
    auto* Pawn = Cast<ACharacter>(GetOwner());
    if (!Pawn || !DodgeMontage || bIsDodging || Pawn->bIsCrouched ||
        !Pawn->GetCharacterMovement()->IsMovingOnGround()) return false;
    auto* Anim = Pawn->GetMesh()->GetAnimInstance();
    if (!Anim || Anim->IsAnyMontagePlaying()) return false;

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
    Pawn->ConsumeMovementInputVector();
    FOnMontageBlendingOutStarted Out;
    Out.BindUObject(this, &UAC_CombatComponent::BlendOut);
    Anim->Montage_SetBlendingOutDelegate(Out, DodgeMontage);
    FOnMontageEnded End;
    End.BindUObject(this, &UAC_CombatComponent::Finish);
    Anim->Montage_SetEndDelegate(End, DodgeMontage);
    return true;
}

void UAC_CombatComponent::Window(bool bOpen)
{
    bDodgeInvulnerable = bOpen && bIsDodging && !bClosing;
}

void UAC_CombatComponent::BlendOut(UAnimMontage*, bool)
{
    bClosing = true;
    Window(false);
}

void UAC_CombatComponent::Finish(UAnimMontage*, bool)
{
    Window(false);
    bIsDodging = false;
}

void UAC_CombatComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    Finish(nullptr, true);
    Super::EndPlay(Reason);
}

void AIslandCharacter::Jump()
{
    if (!Combat->bIsDodging) Super::Jump();
}

void AIslandCharacter::Crouch(bool bClientSimulation)
{
    if (!Combat->bIsDodging || bClientSimulation) Super::Crouch(bClientSimulation);
}

void AIslandCharacter::AddMovementInput(FVector Dir, float Scale, bool bForce)
{
    if (!Combat->bIsDodging) Super::AddMovementInput(Dir, Scale, bForce);
}

float AIslandCharacter::TakeDamage(float Amount, const FDamageEvent& Event, AController* Source, AActor* Causer)
{
    if (Combat->bDodgeInvulnerable) return 0.f;
    return Super::TakeDamage(Amount, Event, Source, Causer);
}

static void SetDodgeWindow(USkeletalMeshComponent* Mesh, bool bOpen)
{
    if (AActor* Owner = Mesh ? Mesh->GetOwner() : nullptr)
        if (auto* Combat = Owner->FindComponentByClass<UAC_CombatComponent>())
            Combat->Window(bOpen);
}

void UANS_Invulnerability::NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, float, const FAnimNotifyEventReference&)
{
    SetDodgeWindow(Mesh, true);
}

void UANS_Invulnerability::NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase*, const FAnimNotifyEventReference&)
{
    SetDodgeWindow(Mesh, false);
}
