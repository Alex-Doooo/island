#include "WeaponBase.h"
#include "PDA_WeaponData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"

AWeaponBase::AWeaponBase()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
}

bool AWeaponBase::AttachWeapon(USkeletalMeshComponent* Hand, UPDA_WeaponData* InData)
{
    if (!Hand || !InData || !InData->Mesh || !Hand->DoesSocketExist(InData->HandSocket)) return false;
    Mesh->SetStaticMesh(InData->Mesh);
    if (InData->Type == EWeaponType::Bow ? !Mesh->DoesSocketExist(InData->ArrowSocket) :
        (!Mesh->DoesSocketExist(TEXT("TraceStart")) || !Mesh->DoesSocketExist(TEXT("TraceEnd")))) return false;
    if (!AttachToComponent(Hand, FAttachmentTransformRules::SnapToTargetNotIncludingScale, InData->HandSocket)) return false;
    Mesh->SetRelativeTransform(InData->Grip);
    Data = InData;
    return true;
}

FVector AWeaponBase::Socket(FName Name) const
{
    return Mesh->GetSocketLocation(Name);
}
