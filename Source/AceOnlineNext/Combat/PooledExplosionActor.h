#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PooledExplosionActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Zero-GC pooled explosion shockwave effect for projectile impacts, Gear kills,
 * Strategic Point breaches, and Mothership detonations during 100+ player battles.
 */
UCLASS()
class ACEONLINENEXT_API APooledExplosionActor : public AActor
{
	GENERATED_BODY()

public:
	APooledExplosionActor();

	virtual void Tick(float DeltaTime) override;

	void ActivateExplosion(const FVector& Location, float InMaxScale, float InDuration, const FLinearColor& InColor);
	void DeactivateExplosion();

	bool IsActiveInPool() const { return bActiveInPool; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FlashSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ShockwaveRing;

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FlashMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMID;

	bool bActiveInPool = false;
	float Elapsed = 0.f;
	float Duration = 0.5f;
	float MaxScale = 3.0f;
	FLinearColor BaseColor = FLinearColor(2.5f, 0.7f, 0.15f, 1.f);
};
