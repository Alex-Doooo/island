#include "IslandCharacter.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"

AIslandCharacter::AIslandCharacter()
{
    Combat = CreateDefaultSubobject<UAC_CombatComponent>(TEXT("AC_CombatComponent"));
}

void AIslandCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::One, IE_Pressed, this, &AIslandCharacter::Sword);
    Input->BindKey(EKeys::Two, IE_Pressed, this, &AIslandCharacter::Club);
    Input->BindKey(EKeys::Three, IE_Pressed, this, &AIslandCharacter::Bow);
    Input->BindKey(EKeys::Zero, IE_Pressed, this, &AIslandCharacter::Unarm);
    Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AIslandCharacter::Attack);
    Input->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AIslandCharacter::Aim);
    Input->BindKey(EKeys::RightMouseButton, IE_Released, this, &AIslandCharacter::StopAim);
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
    if (Combat->bIsInvulnerable || Combat->Health <= 0) return 0.f;
    const float Applied = Super::TakeDamage(Amount, Event, Source, Causer);
    if (Applied > 0.f) Combat->ReceiveHit(Applied, Causer);
    return Applied;
}
