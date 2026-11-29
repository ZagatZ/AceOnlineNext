#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Combat/GearProjectile.h"
#include "ProjectilePoolSubsystem.generated.h"

/**
 * World-level object pool for projectiles.
 * Pre-allocates a fixed pool of AGearProjectile instances to avoid runtime
 * SpawnActor/Destroy overhead and GC pauses during 100+ player battles.
 */
UCLASS()
class ACEONLINENEXT_API UProjectilePoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Acquire an inactive projectile from the pool (or grow up to MaxPoolSize). */
	AGearProjectile* SpawnPooledProjectile(
		AActor* InstigatorActor,
		const FVector& Location,
		const FRotator& Rotation,
		EProjectileKind Kind,
		float Speed,
		float Damage,
		float MaxLifeSeconds,
		AActor* HomingTarget = nullptr,
		float TurnRateDegPerSec = 180.f
	);

	int32 GetActiveCount() const;
	int32 GetPoolCapacity() const { return Pool.Num(); }

private:
	AGearProjectile* CreateNewPoolEntry();

	UPROPERTY()
	TArray<TObjectPtr<AGearProjectile>> Pool;

	int32 InitialPoolSize = 128;
	int32 MaxPoolSize = 1024;
	int32 RoundRobinCursor = 0;
};
