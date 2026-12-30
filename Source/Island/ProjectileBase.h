#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBase.generated.h"

UCLASS()
class ISLAND_API AProjectileBase : public AActor
{
    GENERATED_BODY()
public:
    AProjectileBase();
    void Launch(FVector Direction, float Damage);
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UProjectileMovementComponent> Movement;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class USphereComponent> Collision;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Shaft;
private:
    UFUNCTION() void Stopped(const FHitResult& Hit);
    float Power = 0;
};
