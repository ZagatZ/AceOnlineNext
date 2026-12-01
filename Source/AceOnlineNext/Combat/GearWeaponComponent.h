#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/GearProjectile.h"
#include "Data/GearTypes.h"
#include "GearWeaponComponent.generated.h"

class AGearPawn;

/**
 * Authentic AceOnline Dual-Weapon Combat Component:
 * - Free-Cursor Soft Lock + [Tab] target cycling (supports Gears, PvE Mobs, SP Towers, Motherships)
 * - Standard Weapon (LMB): Twin rapid alternating laser-bolt streams with AceOnline auto-lead tracking!
 * - Advanced Weapon (RMB): Staggered swirling multi-missile volleys (2x2 / 3x2 Bawoo arcs) with Reattack Time!
 * - B-Gear Air Bombing explosive carpet & I-Gear Frenzy rapid-fire missile storm!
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

	/** Queue a staggered swirling Advanced Weapon missile volley (2x2 / 3x2). */
	void FireAdvancedWeapon();

	/** B-Gear signature Air Bombing carpet barrage (8 explosive aerial bombs). */
	void FireAirBombingSalvo();

	/** [Tab] cycle to next valid enemy in front/range. */
	void CycleNextTarget();

	/** Temporary skill buffs (Frenzy / Siege Mode). */
	void SetSkillBuffs(float InFireRateMultiplier, float InDamageMultiplier, float InMissileCooldownMultiplier = 1.0f);

	/** RPG Attack stat multiplier from FAceProgressionState. */
	void SetAttackStatMultiplier(float InAttackMultiplier) { AttackStatMult = FMath::Clamp(InAttackMultiplier, 0.5f, 4.0f); }

	/** Equipment, +1..+15 Enchanting, and Prefix/Suffix multipliers from UGearEquipmentComponent. */
	void SetLoadoutBonuses(float InStdDmg, float InStdFireRate, float InStdHeat, float InAdvDmg, int32 InBonusSalvo, float InLockRangeMult);

	/** Squadron Formation Attack multiplier (Triangle Formation +15%). */
	void SetFormationAttackMultiplier(float InFormationMult) { FormationAttackMult = FMath::Clamp(InFormationMult, 0.5f, 2.0f); }

	/** Returns the currently locked enemy (Gear, PvE Mob, SP Tower, or Mothership). */
	UFUNCTION(BlueprintPure, Category = "Combat|LockOn")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	UFUNCTION(BlueprintPure, Category = "Combat|StandardWeapon")
	float GetOverheatRatio() const { return FMath::Clamp(StandardHeat / 100.f, 0.f, 1.f); }

	UFUNCTION(BlueprintPure, Category = "Combat|StandardWeapon")
	bool IsOverheated() const { return bOverheated; }

	UFUNCTION(BlueprintPure, Category = "Combat|AdvancedWeapon")
	float GetMissileReadyRatio() const
	{
		const float EffCd = FMath::Max(0.15f, AdvancedCooldown * SkillMissileCdMult);
		return FMath::Clamp(1.f - (AdvancedCooldownRemaining / EffCd), 0.f, 1.f);
	}

	/** Allow AI controllers to set a locked target directly on the server. */
	void SetLockedTargetServer(AActor* NewTarget) { LockedTarget = NewTarget; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardFireInterval = 0.08f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardProjectileSpeed = 24000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float StandardDamage = 32.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float HeatPerShot = 3.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|StandardWeapon")
	float CoolRatePerSec = 28.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float AdvancedCooldown = 1.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileSpeed = 13500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileDamage = 105.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|AdvancedWeapon")
	float MissileTurnRate = 360.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnMaxRange = 36000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|LockOn")
	float LockOnHalfAngleDeg = 24.f;

	UFUNCTION(Server, Unreliable)
	void ServerFireSingleShot(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor, float DamageMultiplier);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSpawnSingleShot(EProjectileKind Kind, FVector_NetQuantize SpawnLocation, FRotator SpawnRotation, AActor* TargetActor, float DamageMultiplier);

private:
	void UpdateTargetLock(float DeltaTime);
	void GetCursorAimRay(FVector& OutOrigin, FVector& OutDir) const;
	void FireStandardTrackedShot();
	void FireStaggeredVolleyPair();

	bool bStandardFireActive = false;
	bool bOverheated = false;
	bool bAlternateWing = false;
	float StandardHeat = 0.f;
	float StandardCooldownRemaining = 0.f;
	float AdvancedCooldownRemaining = 0.f;
	float LockScanTimer = 0.f;

	// Staggered AceOnline Bawoo / Air Bombing volley queue
	int32 PendingVolleyPairs = 0;
	float VolleyPairTimer = 0.f;
	bool bPendingVolleyIsAirBomb = false;
	float PendingVolleyDamageMult = 1.f;
	TWeakObjectPtr<AActor> PendingVolleyTarget;

	// Multipliers
	int32 MissileSalvoCount = 2; // pairs (2 = 2x2 = 4 missiles, 3 = 3x2 = 6 missiles!)
	float BaseStandardDamageMult = 1.0f;
	float BaseMissileDamageMult = 1.0f;
	float SkillFireRateMult = 1.0f;
	float SkillDamageMult = 1.0f;
	float SkillMissileCdMult = 1.0f;
	float AttackStatMult = 1.0f;
	float FormationAttackMult = 1.0f;

	float EquipStdDmgMult = 1.0f;
	float EquipStdFireRateMult = 1.0f;
	float EquipStdHeatMult = 1.0f;
	float EquipAdvDmgMult = 1.0f;
	int32 EquipBonusSalvo = 0;
	float EquipLockRangeMult = 1.0f;

	TWeakObjectPtr<AActor> LockedTarget;
	TWeakObjectPtr<AActor> PreviousLockedTarget;
};
