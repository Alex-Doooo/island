#include "IslandCharacter.h"

#if WITH_EDITOR
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AIController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// Run with -game -IslandDodgeTest -ExecCmds=Island.TestDodge on a flat map.
namespace
{
struct FDodgeTest
{
    int32 Step = 0;
    int32 Ticks = 0;
    bool bSawProtection = false;
    bool bStarted = false;
    FVector Origin;
    FVector Heading;
    float RunSpeed = 0;
    float SprintSpeed = 0;
    bool bJumped = false;
    bool bCrouched = false;
    bool bStrafed = false;
    bool bInitiallyStrafing = false;
    bool bRolled = false;
    TWeakObjectPtr<AIslandCharacter> Enemy;
    FVector EnemyStart;
    bool bEnemyProtected = false;
    bool bEnemyFinished = false;
    bool bRegen = false;

    static float Hit(AIslandCharacter* Target)
    {
        return UGameplayStatics::ApplyDamage(Target, 1.f, nullptr, nullptr, nullptr);
    }

    bool CheckEnemy(AIslandCharacter* Player, UWorld* World)
    {
        if (bEnemyFinished) return true;
        if (Ticks == 1)
        {
            UClass* Type = LoadClass<AIslandCharacter>(nullptr, TEXT("/Game/Island/BP_EnemyBase.BP_EnemyBase_C"));
            if (!Type) return false;
            EnemyStart = Player->GetActorLocation() + FVector(0, -500, 5);
            Enemy = World->SpawnActor<AIslandCharacter>(Type, EnemyStart, FRotator::ZeroRotator);
        }
        if (!Enemy.IsValid() || !Cast<AAIController>(Enemy->GetController()) ||
            !Player->IsPlayerControlled() || World->GetFirstPlayerController()->GetViewTarget() != Player) return false;
        auto* AICombat = IBPI_CombatInterface::Execute_GetCombatComponent(Enemy.Get());
        if (!AICombat || AICombat == Player->Combat) return false;
        if (Ticks < 10) return true;
        if (Ticks == 10)
        {
            if (AICombat->TryDodgeToLocation(Enemy->GetActorLocation())) return false;
            return AICombat->TryDodgeToLocation(EnemyStart + FVector(500, 50, 0));
        }
        if (AICombat->bIsInvulnerable)
        {
            bEnemyProtected = true;
            if (Hit(Enemy.Get()) != 0) return false;
        }
        if (!AICombat->bIsDodging)
        {
            const FVector Travel = Enemy->GetActorLocation() - EnemyStart;
            UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest NPC travel=%s protected=%d stamina=%.1f"),
                *Travel.ToString(), bEnemyProtected, AICombat->Stamina);
            bEnemyFinished = bEnemyProtected && Travel.X > 100 && FMath::Abs(Travel.Y) < 30 &&
                FMath::IsNearlyEqual(AICombat->Stamina, AICombat->MaxStamina - AICombat->DodgeCost) && Hit(Enemy.Get()) > 0;
            return bEnemyFinished;
        }
        return Ticks < 110;
    }
    double MaxPelvis = 0, MaxRoot = 0, MaxCamera = 0, MaxHeightChange = 0;
    double FloorHeight = 0;

    void CheckPose(AIslandCharacter* Pawn)
    {
        auto* Mesh = Pawn->GetMesh();
        Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        const FVector Center = Pawn->GetActorLocation();
        const FVector Root = Mesh->GetBoneLocation(Mesh->GetBoneName(0)) - Center;
        const FVector Pelvis = Mesh->GetSocketLocation(TEXT("pelvis")) - Center;
        const FVector Camera = CastChecked<APlayerController>(Pawn->GetController())->PlayerCameraManager->GetCameraLocation() - Center;
        if (Ticks == 1 || (Pawn->Combat->bIsDodging && Ticks % 10 == 0))
            UE_LOG(LogTemp, Display, TEXT("DodgePose step=%d actor=%s root=%s pelvis=%s camera=%s"), Step,
                *Center.ToString(), *Root.ToString(), *Pelvis.ToString(), *Camera.ToString());
        MaxRoot = FMath::Max(MaxRoot, Root.Size());
        MaxPelvis = FMath::Max(MaxPelvis, Pelvis.Size());
        MaxCamera = FMath::Max(MaxCamera, Camera.Size());
        if (Pawn->Combat->bIsDodging)
            MaxHeightChange = FMath::Max(MaxHeightChange, FMath::Abs(Center.Z - FloorHeight));
        else FloorHeight = Center.Z;
    }

    void CheckInput(AIslandCharacter* Pawn)
    {
        auto* PC = CastChecked<APlayerController>(Pawn->GetController());
        auto Key = [PC](const FKey& K, bool bDown)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0),
                K, bDown ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
        };
        const float Speed = Pawn->GetVelocity().Size2D();
        if (Ticks == 10) Key(EKeys::W, true);
        if (Ticks == 45) { RunSpeed = Speed; Key(EKeys::LeftShift, true); }
        if (Ticks == 80)
        {
            SprintSpeed = Speed;
            Key(EKeys::LeftShift, false);
            Key(EKeys::W, false);
        }
        if (Ticks == 100) Key(EKeys::SpaceBar, true);
        if (Ticks == 108) Key(EKeys::SpaceBar, false);
        if (Ticks > 100 && Ticks < 150) bJumped |= Pawn->GetVelocity().Z > 50;
        if (Ticks == 170 || Ticks == 190) Key(EKeys::C, true);
        if (Ticks == 173 || Ticks == 193) Key(EKeys::C, false);
        if (Ticks == 180) bCrouched = Pawn->bIsCrouched;
        if (Ticks == 204)
        {
            bInitiallyStrafing = Pawn->GetCharacterMovement()->bUseControllerDesiredRotation;
            UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest initialStrafe=%d"), bInitiallyStrafing);
            if (!bInitiallyStrafing) Key(EKeys::MiddleMouseButton, true);
        }
        if (Ticks == 208 && !bInitiallyStrafing) Key(EKeys::MiddleMouseButton, false);
        if (Ticks == 210) Key(EKeys::D, true);
        if (Ticks == 230)
        {
            UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest lateral velocity=%s right=%s view=%s"),
                *Pawn->GetVelocity().ToString(), *Pawn->GetActorRightVector().ToString(), *PC->GetControlRotation().ToString());
            bStrafed = FVector::DotProduct(Pawn->GetVelocity(), Pawn->GetActorRightVector()) > 80;
            Key(EKeys::D, false);
            Key(EKeys::MiddleMouseButton, true);
        }
        if (Ticks == 234) Key(EKeys::MiddleMouseButton, false);
        if (Ticks == 245) bStrafed &= !Pawn->GetCharacterMovement()->bUseControllerDesiredRotation;
        if (Ticks == 250)
        {
            bRegen = Pawn->Combat->Stamina >= Pawn->Combat->DodgeCost;
            Key(EKeys::LeftAlt, true);
        }
        if (Ticks == 253) Key(EKeys::LeftAlt, false);
        if (Ticks > 250) bRolled |= Pawn->Combat->bIsInvulnerable;
        if (Ticks == 320)
        {
            UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest run=%.1f sprint=%.1f jump=%d crouch=%d strafe=%d dodge=%d"),
                RunSpeed, SprintSpeed, bJumped, bCrouched, bStrafed, bRolled);
            UE_LOG(LogTemp, Display, TEXT("DodgePose peaks root=%.1f pelvis=%.1f camera=%.1f heightChange=%.1f"),
                MaxRoot, MaxPelvis, MaxCamera, MaxHeightChange);
            Finish(MaxRoot < 190 && MaxPelvis < 160 && MaxCamera < 800 && MaxHeightChange < 15 &&
                RunSpeed > 100 && SprintSpeed > RunSpeed && bJumped && bCrouched &&
                bEnemyFinished && bRegen && bStrafed && bRolled && !Pawn->Combat->bIsDodging);
        }
    }

    static void Finish(bool bSuccess)
    {
        UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest %s"), bSuccess ? TEXT("PASS") : TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 1);
    }

    void Tick(UWorld* World)
    {
        AIslandCharacter* Pawn = Cast<AIslandCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
        if (++Ticks > 1500) return Finish(false);
        if (!Pawn) return;
        if (!CheckEnemy(Pawn, World)) return Finish(false);
        CheckPose(Pawn);
        if (Step == 5) return CheckInput(Pawn);
        if (!Pawn->GetCharacterMovement()->IsMovingOnGround()) return;
        auto* Combat = Pawn->Combat.Get();
        if (!bStarted)
        {
            Origin = Pawn->GetActorLocation();
            Heading = Pawn->GetActorForwardVector().RotateAngleAxis((Step % 4) * 90.f, FVector::UpVector);
            if (Step == 0)
            {
                // Transient stand-in for an attack, without a weapon asset dependency.
                if (!Combat->AttackMontage)
                {
                    Combat->AttackMontage = DuplicateObject<UAnimMontage>(Combat->DodgeMontage, GetTransientPackage());
                    if (!Combat->TriggerAttack()) return Finish(false);
                    return;
                }
                auto* Anim = Pawn->GetMesh()->GetAnimInstance();
                if (!Anim->Montage_IsPlaying(Combat->AttackMontage)) return Finish(false);
                if (Anim->Montage_GetPosition(Combat->AttackMontage) < .1f) return;
                Combat->SetComboWindow(true);
                if (!Combat->bCanCombo || Combat->ComboIndex != 1) return Finish(false);
            }
            const float Before = Combat->Stamina;
            if (!Combat->TryDodge(Heading) || Combat->TryDodge(Heading) || Combat->TriggerAttack() ||
                Combat->bCanCombo || Combat->ComboIndex ||
                !FMath::IsNearlyEqual(Combat->Stamina, Before - Combat->DodgeCost)) return Finish(false);
            if (Step == 0)
            {
                if (Pawn->GetMesh()->GetAnimInstance()->Montage_IsActive(Combat->AttackMontage)) return Finish(false);
                UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest attack cancelled and combo cleared"));
            }
            bStarted = true;
            return;
        }
        if (Combat->bIsInvulnerable)
        {
            if (!Combat->bIsDodging || Hit(Pawn) != 0) return Finish(false);
            if (!bSawProtection && Step == 4) Pawn->GetMesh()->GetAnimInstance()->Montage_Stop(.05f);
            bSawProtection = true;
        }
        if (Combat->bIsDodging) return;
        const FVector Delta = Pawn->GetActorLocation() - Origin;
        UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest step=%d heading=%s delta=%s protected=%d"),
            Step, *Heading.ToString(), *Delta.ToString(), bSawProtection);
        if (!bSawProtection || Hit(Pawn) <= 0 ||
            FVector::DotProduct(Delta, Heading) < (Step == 4 ? 10 : 100)) return Finish(false);
        if (++Step == 5)
        {
            if (Combat->Stamina != 0 || Combat->TryDodge(Heading)) return Finish(false);
            UE_LOG(LogTemp, Display, TEXT("IslandDodgeTest exhausted, repeat blocked"));
            Ticks = 0;
        }
        bStarted = false;
        bSawProtection = false;
    }
};

FAutoConsoleCommandWithWorld DodgeTestCommand(TEXT("Island.TestDodge"), TEXT("Check four rolls and interruption in a test process"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!World || !World->IsGameWorld() || !FParse::Param(FCommandLine::Get(), TEXT("IslandDodgeTest"))) return;
        FTimerHandle Timer;
        auto Test = MakeShared<FDodgeTest>();
        World->GetTimerManager().SetTimer(Timer, [Test, World] { Test->Tick(World); }, .02f, true, 1.f);
    }));
}
#endif
