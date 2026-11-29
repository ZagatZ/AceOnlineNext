#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/GearProjectile.h"
#include "GearWeaponComponent.generated.h"

class AGearPawn;

/**
 * Dual-weapon system modeled after AceOnline:
 * - Standard Weapon (Left Click): Rapid-fire machine guns / cannons.
 * - Advanced Weapon (Right Click): Lock-on homing missile salvos.
 * Uses server-authoritative fire RPCs + multicast pooled spawns for minimal bandwidth.
 */
UCLASS(ClassGroup = (AceOnline), meta = (BlueprintSpawnableComponent))
class ACEONLINENEXT_API UGearWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGearWeaponComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Start/stop Standard Weapon fire. */
	void SetStandardFireActive(bool bActive);

	/** Fire Advanced Weapon (homing missile salvo toward locked target). */
	void FireAdvancedWeapon();

	/** Returns the currently locked enemy Gear (if any). */
	UFUNCTION(BlueprintPure, Category = "Combat|LockOn")
	AGearPawn* GetLockedTarget() const { return LockedTarget.Get(); }

protected:
	// Standard weapon tuning
	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardFireInterval = 0.09f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardProjectileSpeed = 18000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardDamage = 28.f;

	// Advanced weapon (missiles) tuning
	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float AdvancedCooldown = 1.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileSpeed = 11500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileDamage = 110.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileTurnRate = 210.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnMaxRange = 28000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnHalfAngleDeg = 18.f;

	UFUNCTION(Server, Unreliable)
	void ServerFireWeapon(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSpawnProjectile(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor);

private:
	void UpdateTargetLock(float DeltaTime);
	void ExecuteFire(EProjectileKind Kind);

	bool bStandardFireActive = false;
	float StandardCooldownRemaining = 0.f;
	float AdvancedCooldownRemaining = 0.f;
	float LockScanTimer = 0.f;

	TWeakObjectPtr<AGearPawn> LockedTarget;
};
