#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AcePvEMob.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Authentic AceOnline PvE Grind Enemy (Drones, Tylent Scouts, and Sector Mini-Bosses).
 * Patrols the PvE Grind Zone outside the Safe Base, engages players who approach/fire,
 * drops XP, SPI, and bonus Supply Kits / Protect Cards on destruction, and respawns cleanly!
 */
UCLASS()
class ACEONLINENEXT_API AAcePvEMob : public AActor
{
	GENERATED_BODY()

public:
	AAcePvEMob();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	void InitializeMob(const FString& InName, int32 InLevel, bool bInIsBoss, const FVector& InPatrolCenter);

	UFUNCTION(BlueprintPure, Category = "PvE")
	const FString& GetMobName() const { return MobName; }

	UFUNCTION(BlueprintPure, Category = "PvE")
	int32 GetMobLevel() const { return MobLevel; }

	UFUNCTION(BlueprintPure, Category = "PvE")
	bool IsBoss() const { return bIsBoss; }

	UFUNCTION(BlueprintPure, Category = "PvE")
	float GetHealthRatio() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "PvE")
	bool IsDead() const { return bIsDead; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> MobCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoreMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WingRingMesh;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "PvE")
	FString MobName = TEXT("Tylent Scout");

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "PvE")
	int32 MobLevel = 3;

	UPROPERTY(ReplicatedUsing = OnRep_IsBoss, BlueprintReadOnly, Category = "PvE")
	bool bIsBoss = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "PvE")
	float MaxHealth = 700.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "PvE")
	float CurrentHealth = 700.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "PvE")
	bool bIsDead = false;

	UFUNCTION()
	void OnRep_IsDead();

	UFUNCTION()
	void OnRep_IsBoss();

private:
	void ApplyMobVisuals();
	void RespawnMob();

	FVector PatrolCenter = FVector::ZeroVector;
	float OrbitAngle = 0.f;
	float OrbitRadius = 2400.f;
	float FireCooldown = 2.0f;
	TWeakObjectPtr<AActor> AggroTarget;
};
