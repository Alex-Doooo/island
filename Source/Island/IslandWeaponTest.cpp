#include "IslandCharacter.h"

#if WITH_EDITOR
#include "Animation/AnimMontage.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "ProjectileBase.h"
#include "TimerManager.h"
#include "WeaponBase.h"

namespace
{
// The roll supplies root motion and a FullBody slot. No assets are saved.
struct FIslandWeaponTest
{
    int32 Step = 0;
    int32 Ticks = 0;
    TWeakObjectPtr<AIslandCharacter> Enemy;
    float InitialHealth = 0;
    float InitialStamina = 0;

    void Finish(bool Success)
    {
        UE_LOG(LogTemp, Display, TEXT("IslandWeaponTest %s step=%d"), Success ? TEXT("PASS") : TEXT("FAIL"), Step);
        FPlatformMisc::RequestExitWithStatus(false, Success ? 0 : 1);
    }

    void Tick(UWorld* World)
    {
        if (++Ticks > 500) return Finish(false);
        auto* Player = Cast<AIslandCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
        if (!Player) return;
        auto* C = Player->Combat.Get();
        if (Step == 0)
        {
            auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
            if (!Cube || !C->DodgeMontage) return Finish(false);
            auto* Club = NewObject<UPDA_WeaponData>();
            Club->Type = EWeaponType::TwoHandedClub;
            Club->Mesh = DuplicateObject<UStaticMesh>(Cube, GetTransientPackage());
            for (FName Name : {FName("TraceStart"), FName("TraceEnd")})
            {
                auto* Socket = NewObject<UStaticMeshSocket>(Club->Mesh);
                Socket->SocketName = Name;
                Club->Mesh->AddSocket(Socket);
            }
            for (int32 Index = 0; Index < 2; ++Index)
                Club->ComboMontages.Add(DuplicateObject<UAnimMontage>(C->DodgeMontage, Club));
            InitialStamina = C->Stamina;
            if (!C->Equip(Club) || !C->TriggerAttack() || C->TriggerAttack() || C->Equip(nullptr)) return Finish(false);
            C->ComboWindow(Club->ComboMontages[0], true);
            if (!C->TriggerAttack() || C->TriggerAttack()) return Finish(false);
            ++Step;
        }
        else if (Step == 1)
        {
            if (C->ComboIndex != 2) return;
            if (!C->IsAttacking() || C->Stamina != InitialStamina - 2 * C->WeaponData->StaminaCost) return Finish(false);
            C->ComboWindow(C->WeaponData->ComboMontages[1], true);
            if (C->TriggerAttack()) return Finish(false);
            ++Step;
        }
        else if (Step == 2)
        {
            if (C->IsAttacking()) return;
            if (C->ComboIndex || !C->Equip(nullptr) || C->Weapon) return Finish(false);
            auto* Type = LoadClass<AIslandCharacter>(nullptr, TEXT("/Game/Island/BP_EnemyBase.BP_EnemyBase_C"));
            if (!Type) return Finish(false);
            const FVector Origin = Player->GetActorLocation();
            const FVector Direction = Player->GetActorRightVector();
            Enemy = World->SpawnActor<AIslandCharacter>(Type, Origin + Direction * 350, FRotator::ZeroRotator);
            if (!Enemy.IsValid()) return Finish(false);
            InitialHealth = Enemy->Combat->Health;
            FActorSpawnParameters Params;
            Params.Owner = Player;
            Params.Instigator = Player;
            auto* Arrow = World->SpawnActor<AProjectileBase>(AProjectileBase::StaticClass(), Origin, Direction.Rotation(), Params);
            if (!Arrow) return Finish(false);
            Arrow->Launch(Direction, 17);
            ++Step;
        }
        else if (!Enemy.IsValid()) return Finish(false);
        else if (Enemy->Combat->Health != InitialHealth) Finish(Enemy->Combat->Health == InitialHealth - 17);
    }
};

FAutoConsoleCommandWithWorld WeaponTestCommand(TEXT("Island.TestWeapon"), TEXT("Check club combo and projectile damage"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!World || !World->IsGameWorld() || !FParse::Param(FCommandLine::Get(), TEXT("IslandWeaponTest"))) return;
        FTimerHandle Timer;
        auto Test = MakeShared<FIslandWeaponTest>();
        World->GetTimerManager().SetTimer(Timer, [Test, World] { Test->Tick(World); }, .02f, true, 1.f);
    }));
}
#endif
