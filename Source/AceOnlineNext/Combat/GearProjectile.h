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
	StandardBullet UMETA(DisplayName = "Standard Weapon (Twin Laser / Vulcan)"),
	HomingMissile  UMETA(DisplayName = "Advanced Weapon (Swirling Bawoo Missile)"),
	AirBomb        UMETA(DisplayName = "B-Gear Air Bombing Carpet Explosive")
};

/**
 * Lightweight pooled projectile actor with authentic AceOnline combat visuals:
 * - Stretched glowing laser-bolt tracers for Standard Weapons
 * - Two-phase launch-out swirl + high-G curve-in + pooled contrail smoke puffs + AoE splash for Missiles
 * - Recycled via UProjectilePoolSubsystem for zero-GC performance in 100+ player battles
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
		float InTurnRateDegPerSec = 340.f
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
	void HandleImpact(AActor* DirectHitActor);

	bool bActiveInPool = false;
	EProjectileKind Kind = EProjectileKind::StandardBullet;
	float Speed = 18000.f;
	float Damage = 35.f;
	float LifeRemaining = 0.f;
	float HomingTurnRate = 340.f;

	// AceOnline 2-phase swirling missile launch + contrail timer
	float SwirlDelayRemaining = 0.f;
	float ContrailTimer = 0.f;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ProjectileMID;

	TWeakObjectPtr<AActor> HomingTarget;
	TWeakObjectPtr<AActor> ShooterActor;
};
