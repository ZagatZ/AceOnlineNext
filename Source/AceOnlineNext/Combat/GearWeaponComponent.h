#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/GearProjectile.h"
#include "Data/GearTypes.h"
#include "GearWeaponComponent.generated.h"

class AGearPawn;

/**
 * Dual-weapon system modeled after AceOnline:
 * - Standard Weapon (Left Click): Rapid-fire machine guns / cannons with Overheat gauge.
 * - Advanced Weapon (Right Click): Multi-missile lock-on salvos (2x / 3x wing launches).
 * - Supports B-Gear Air Bombing salvo, I-Gear Frenzy, and A-Gear Siege Mode buffs.
 */
UCLASS(ClassGroup = (AceOnline), meta = (BlueprintSpawnableComponent))
class ACEONLINENEXT_API UGearWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGearWeaponComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Apply per-Gear weapon multipliers and salvo size. */
	void ApplyCombatStats(const FGearCombatStats& Stats);

	/** Start/stop Standard Weapon fire. */
	void SetStandardFireActive(bool bActive);

	/** Fire Advanced Weapon (homing missile salvo toward locked target). */
	void FireAdvancedWeapon();

	/** B-Gear signature Air Bombing burst (heavy 6-missile/bomb spread). */
	void FireAirBombingSalvo();

	/** Temporary skill buffs (Frenzy / Siege Mode). */
	void SetSkillBuffs(float InFireRateMultiplier, float InDamageMultiplier);

	/** RPG Attack stat multiplier from FAceProgressionState. */
	void SetAttackStatMultiplier(float InAttackMultiplier) { AttackStatMult = FMath::Clamp(InAttackMultiplier, 0.5f, 4.0f); }

	/** Equipment, +1..+15 Enchanting, and Prefix/Suffix multipliers from UGearEquipmentComponent. */
	void SetLoadoutBonuses(float InStdDmg, float InStdFireRate, float InStdHeat, float InAdvDmg, int32 InBonusSalvo, float InLockRangeMult);

	/** Squadron Formation Attack multiplier (Triangle Formation +15%). */
	void SetFormationAttackMultiplier(float InFormationMult) { FormationAttackMult = FMath::Clamp(InFormationMult, 0.5f, 2.0f); }

	/** Returns the currently locked enemy Gear or enemy Mothership (if any). */
	UFUNCTION(BlueprintPure, Category = "Combat|LockOn")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	UFUNCTION(BlueprintPure, Category = "Combat|StandardWeapon")
	float GetOverheatRatio() const { return FMath::Clamp(StandardHeat / 100.f, 0.f, 1.f); }

	UFUNCTION(BlueprintPure, Category = "Combat|StandardWeapon")
	bool IsOverheated() const { return bOverheated; }

	UFUNCTION(BlueprintPure, Category = "Combat|AdvancedWeapon")
	float GetMissileReadyRatio() const
	{
		return AdvancedCooldown > 0.f ? FMath::Clamp(1.f - (AdvancedCooldownRemaining / AdvancedCooldown), 0.f, 1.f) : 1.f;
	}

	/** Allow AI controllers to set a locked target directly on the server. */
	void SetLockedTargetServer(AActor* NewTarget) { LockedTarget = NewTarget; }

protected:
	// Standard weapon tuning
	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardFireInterval = 0.085f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardProjectileSpeed = 19000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardDamage = 28.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float HeatPerShot = 4.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float CoolRatePerSec = 26.f;

	// Advanced weapon (missiles) tuning
	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float AdvancedCooldown = 1.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileSpeed = 12000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileDamage = 95.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileTurnRate = 225.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnMaxRange = 32000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnHalfAngleDeg = 20.f;

	UFUNCTION(Server, Unreliable)
	void ServerFireWeapon(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor, int32 SalvoCount, float DamageMultiplier);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSpawnProjectile(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor, int32 SalvoCount, float DamageMultiplier);

private:
	void UpdateTargetLock(float DeltaTime);
	void ExecuteFire(EProjectileKind Kind, int32 SalvoCount, float ExtraDamageMult = 1.0f);

	bool bStandardFireActive = false;
	bool bOverheated = false;
	float StandardHeat = 0.f;
	float StandardCooldownRemaining = 0.f;
	float AdvancedCooldownRemaining = 0.f;
	float LockScanTimer = 0.f;

	// Per-Gear and skill multipliers
	int32 MissileSalvoCount = 2;
	float BaseStandardDamageMult = 1.0f;
	float BaseMissileDamageMult = 1.0f;
	float SkillFireRateMult = 1.0f;
	float SkillDamageMult = 1.0f;
	float AttackStatMult = 1.0f;
	float FormationAttackMult = 1.0f;

	float EquipStdDmgMult = 1.0f;
	float EquipStdFireRateMult = 1.0f;
	float EquipStdHeatMult = 1.0f;
	float EquipAdvDmgMult = 1.0f;
	int32 EquipBonusSalvo = 0;
	float EquipLockRangeMult = 1.0f;

	TWeakObjectPtr<AActor> LockedTarget;
};
