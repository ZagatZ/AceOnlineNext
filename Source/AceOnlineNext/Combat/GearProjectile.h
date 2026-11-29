#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GearProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EProjectileKind : uint8
{
	StandardBullet UMETA(DisplayName = "Standard Weapon (Machine Gun / Cannon)"),
	HomingMissile  UMETA(DisplayName = "Advanced Weapon (Lock-On Missile)")
};

/**
 * Lightweight pooled projectile actor.
 * Recycled via UProjectilePoolSubsystem to eliminate Spawn/Destroy GC spikes
 * during massive 100+ player aerial battles.
 */
UCLASS()
class ACEONLINENEXT_API AGearProjectile : public AActor
{
	GENERATED_BODY()

public:
	AGearProjectile();

	virtual void Tick(float DeltaTime) override;

	/** Activate projectile from the pool. */
	void ActivateProjectile(
		AActor* InInstigator,
		const FVector& SpawnLocation,
		const FRotator& SpawnRotation,
		EProjectileKind InKind,
		float InSpeed,
		float InDamage,
		float InMaxLifeSeconds,
		AActor* InHomingTarget = nullptr,
		float InTurnRateDegPerSec = 180.f
	);

	/** Deactivate and return projectile to the pool. */
	void DeactivateProjectile();

	bool IsActiveInPool() const { return bActiveInPool; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ProjectileMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> TrailVFX;

	UFUNCTION()
	void OnProjectileOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	bool bActiveInPool = false;
	EProjectileKind Kind = EProjectileKind::StandardBullet;
	float Speed = 14000.f;
	float Damage = 35.f;
	float LifeRemaining = 0.f;
	float HomingTurnRate = 180.f;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ProjectileMID;

	TWeakObjectPtr<AActor> HomingTarget;
	TWeakObjectPtr<AActor> ShooterActor;
};
