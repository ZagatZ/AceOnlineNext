#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ExplosionPoolSubsystem.generated.h"

class APooledExplosionActor;

/**
 * World-level zero-GC object pool for explosions and impact bursts.
 */
UCLASS()
class ACEONLINENEXT_API UExplosionPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	void SpawnExplosion(const FVector& Location, float MaxScale = 2.5f, float Duration = 0.45f, const FLinearColor& Color = FLinearColor(2.8f, 0.7f, 0.15f, 1.f));

	int32 GetActiveCount() const;
	int32 GetPoolCapacity() const { return Pool.Num(); }

private:
	APooledExplosionActor* CreateEntry();

	UPROPERTY()
	TArray<TObjectPtr<APooledExplosionActor>> Pool;

	int32 InitialPoolSize = 48;
	int32 MaxPoolSize = 256;
	int32 Cursor = 0;
};
