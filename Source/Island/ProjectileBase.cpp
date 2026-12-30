#include "ProjectileBase.h"
#include "AC_CombatComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AProjectileBase::AProjectileBase()
{
    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Tip"));
    SetRootComponent(Collision);
    Collision->InitSphereRadius(3.f);
    Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
    for (ECollisionChannel Channel : {ECC_WorldStatic, ECC_WorldDynamic, ECC_Pawn, ECC_PhysicsBody})
        Collision->SetCollisionResponseToChannel(Channel, ECR_Block);
    Collision->SetCanEverAffectNavigation(false);
    Shaft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shaft"));
    Shaft->SetupAttachment(Collision);
    Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Shaft->SetStaticMesh(Cube.Object);
    Shaft->SetRelativeScale3D(FVector(.65,.013,.013));
    Shaft->SetRelativeLocation(FVector(-32,0,0));
    Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Flight"));
    Movement->UpdatedComponent = Collision;
    Movement->InitialSpeed = Movement->MaxSpeed = 3600;
    Movement->ProjectileGravityScale = 0;
    Movement->bRotationFollowsVelocity = true;
    Movement->bAutoActivate = false;
    InitialLifeSpan = 5;
}

void AProjectileBase::Launch(FVector Direction, float Damage)
{
    Power = Damage;
    Collision->IgnoreActorWhenMoving(GetOwner(), true);
    Movement->OnProjectileStop.AddDynamic(this, &AProjectileBase::Stopped);
    Movement->Velocity = Direction.GetSafeNormal() * Movement->InitialSpeed;
    Movement->Activate();
}

void AProjectileBase::Stopped(const FHitResult& Hit)
{
    if (HasAuthority() && IsValid(GetOwner()))
        UAC_CombatComponent::DealHit(GetOwner(), Hit.GetActor(), Power, this);
    Destroy();
}
