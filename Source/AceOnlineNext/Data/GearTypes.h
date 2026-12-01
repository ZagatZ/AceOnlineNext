#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GearTypes.generated.h"

/**
 * Playable Gear archetypes from AceOnline.
 */
UENUM(BlueprintType)
enum class EGearType : uint8
{
	BGear UMETA(DisplayName = "B-Gear (Bomber / All-Rounder)"),
	IGear UMETA(DisplayName = "I-Gear (Interceptor / High Speed)"),
	AGear UMETA(DisplayName = "A-Gear (Hover Tank / Siege Artillery)"),
	MGear UMETA(DisplayName = "M-Gear (Support / Reverse Flight)")
};

/**
 * Playable Nations / Factions for Nation Wars & Mothership Battles.
 */
UENUM(BlueprintType)
enum class EFactionType : uint8
{
	Neutral UMETA(DisplayName = "Neutral"),
	BCU     UMETA(DisplayName = "Bygeniou City United (BCU)"),
	ANI     UMETA(DisplayName = "Arlington National Influence (ANI)")
};

/**
 * Signature AceOnline active SP skills per Gear class.
 */
UENUM(BlueprintType)
enum class EGearSkillType : uint8
{
	None        UMETA(DisplayName = "None"),
	AirBombing  UMETA(DisplayName = "Air Bombing (B-Gear)"),
	Frenzy      UMETA(DisplayName = "Frenzy (I-Gear)"),
	SiegeMode   UMETA(DisplayName = "Siege Mode (A-Gear)"),
	RepairField UMETA(DisplayName = "Shield/Energy Repair (M-Gear)")
};

/**
 * Combat hit feedback type for AceOnline floating damage popups.
 */
UENUM(BlueprintType)
enum class EAceHitFlag : uint8
{
	ShieldHit = 0,
	EnergyHit = 1,
	Critical  = 2,
	Evaded    = 3
};

/**
 * Classic AceOnline 6-attribute RPG stat indices.
 */
UENUM(BlueprintType)
enum class EAceStatType : uint8
{
	Attack  = 0 UMETA(DisplayName = "Attack (Weapon Damage)"),
	Defense = 1 UMETA(DisplayName = "Defense (Damage Mitigation)"),
	Fuel    = 2 UMETA(DisplayName = "Fuel (Boost Capacity & Speed)"),
	Spirit  = 3 UMETA(DisplayName = "Spirit (Max SP & Regen)"),
	Agility = 4 UMETA(DisplayName = "Agility (Evasion & Turn Rate)"),
	Shield  = 5 UMETA(DisplayName = "Shield (Max Shield & Regen)")
};

/**
 * Classic AceOnline 6-stat build + progression state (replicated per Gear).
 */
USTRUCT(BlueprintType)
struct FAceProgressionState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 CurrentXP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 XPToNextLevel = 500;

	/** Standard AceOnline currency earned from kills & Nation Wars. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 SPI = 1000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 UnspentStatPoints = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 Kills = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 Deaths = 0;

	// The 6 classic AceOnline stats
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Attack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Defense = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Fuel = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Spirit = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Agility = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Shield = 10;

	/** Damage multiplier from Attack stat (+2% per point over 10). */
	float GetAttackMultiplier() const { return 1.0f + FMath::Max(0, Attack - 10) * 0.02f; }

	/** Incoming damage reduction from Defense stat (capped at 55%). */
	float GetDefenseMitigation() const { return FMath::Clamp(FMath::Max(0, Defense - 10) * 0.012f, 0.f, 0.55f); }

	/** Evasion probability from Agility stat (capped at 45%, iconic AceOnline evade builds!). */
	float GetEvasionChance() const { return FMath::Clamp(0.05f + FMath::Max(0, Agility - 10) * 0.008f, 0.f, 0.45f); }

	/** Maneuverability bonus from Agility. */
	float GetTurnRateMultiplier() const { return 1.0f + FMath::Max(0, Agility - 10) * 0.006f; }

	/** Max Boost bonus from Fuel stat. */
	float GetBoostBonus() const { return FMath::Max(0, Fuel - 10) * 4.5f; }

	/** Max SP bonus from Spirit stat. */
	float GetSPBonus() const { return FMath::Max(0, Spirit - 10) * 14.f; }

	/** Max Shield bonus from Shield stat. */
	float GetShieldBonus() const { return FMath::Max(0, Shield - 10) * 45.f; }
};

/**
 * Arcade flight handling parameters tuned per Gear archetype.
 */
USTRUCT(BlueprintType)
struct FGearFlightParams
{
	GENERATED_BODY()

	/** Minimum forward cruise speed (cm/s). A-Gear can hover (0), M-Gear can reverse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float MinSpeed = 850.f;

	/** Standard cruise speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float MaxNormalSpeed = 3600.f;

	/** Speed while boosting (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float BoostSpeed = 6400.f;

	/** Forward acceleration (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float Acceleration = 2800.f;

	/** Braking deceleration (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float Deceleration = 3400.f;

	/** Pitch rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float PitchRate = 115.f;

	/** Yaw rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float YawRate = 105.f;

	/** Roll rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float RollRate = 165.f;

	/** Boost energy drain per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Boost")
	float BoostDrainRate = 24.f;

	/** Boost energy regen per second when not boosting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Boost")
	float BoostRegenRate = 18.f;

	/** Lateral impulse for evasive barrel roll (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Evasion")
	float BarrelRollImpulse = 2400.f;

	/** Cooldown between evasive barrel rolls (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Evasion")
	float BarrelRollCooldown = 2.2f;

	/** Whether this Gear can fly backwards (M-Gear). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Special")
	bool bCanReverseFlight = false;

	/** Whether this Gear can hover at 0 speed (A-Gear). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Special")
	bool bCanHover = false;
};

/**
 * Base combat stats for a Gear archetype (AceOnline Energy / Shield / SP model).
 */
USTRUCT(BlueprintType)
struct FGearCombatStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxEnergy = 1100.f; // HP

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxShield = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxSP = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SPRegenPerSec = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ShieldRegenPerSec = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ShieldRegenDelay = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxBoostEnergy = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float RadarRange = 45000.f; // 450m in UE cm

	/** Number of missiles fired per Advanced Weapon salvo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	int32 MissileSalvoCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	float StandardDamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	float MissileDamageMultiplier = 1.0f;
};

/**
 * Compact, bandwidth-optimized flight state replicated across 100+ clients.
 */
USTRUCT()
struct FReplicatedFlightState
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize10 Location = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantize10 Velocity = FVector::ZeroVector;

	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY()
	uint8 bIsBoosting : 1;

	UPROPERTY()
	uint8 bIsRolling : 1;

	UPROPERTY()
	uint8 bInSiegeMode : 1;

	UPROPERTY()
	uint8 bIsLanded : 1;

	UPROPERTY()
	uint16 SequenceNumber = 0;

	FReplicatedFlightState()
		: bIsBoosting(false)
		, bIsRolling(false)
		, bInSiegeMode(false)
		, bIsLanded(false)
	{
	}
};

/**
 * Compact input frame sent from client to server for authoritative validation.
 */
USTRUCT()
struct FGearFlightInput
{
	GENERATED_BODY()

	UPROPERTY()
	float Pitch = 0.f;

	UPROPERTY()
	float Yaw = 0.f;

	UPROPERTY()
	float Roll = 0.f;

	UPROPERTY()
	float Throttle = 0.f; // -1 (brake) to +1 (accelerate)

	UPROPERTY()
	uint8 bBoost : 1;

	UPROPERTY()
	uint8 bBarrelRollLeft : 1;

	UPROPERTY()
	uint8 bBarrelRollRight : 1;

	UPROPERTY()
	uint8 bSiegeMode : 1;

	UPROPERTY()
	uint8 bLanded : 1;

	UPROPERTY()
	float DeltaTime = 0.f;

	UPROPERTY()
	uint16 SequenceNumber = 0;

	FGearFlightInput()
		: bBoost(false)
		, bBarrelRollLeft(false)
		, bBarrelRollRight(false)
		, bSiegeMode(false)
		, bLanded(false)
	{
	}
};

/**
 * Built-in AceOnline archetype presets for B-Gear, I-Gear, A-Gear, and M-Gear.
 */
namespace AceGearPresets
{
	inline void GetPreset(EGearType Type, FGearFlightParams& OutFlight, FGearCombatStats& OutStats)
	{
		OutFlight = FGearFlightParams();
		OutStats = FGearCombatStats();

		switch (Type)
		{
		case EGearType::BGear:
			OutFlight.MinSpeed = 900.f;
			OutFlight.MaxNormalSpeed = 3600.f;
			OutFlight.BoostSpeed = 6200.f;
			OutFlight.PitchRate = 115.f;
			OutFlight.YawRate = 105.f;
			OutFlight.RollRate = 165.f;
			OutStats.MaxEnergy = 1200.f;
			OutStats.MaxShield = 1250.f;
			OutStats.MaxSP = 320.f;
			OutStats.MissileSalvoCount = 3;
			OutStats.MissileDamageMultiplier = 1.15f;
			break;

		case EGearType::IGear:
			OutFlight.MinSpeed = 1200.f;
			OutFlight.MaxNormalSpeed = 4400.f;
			OutFlight.BoostSpeed = 7600.f;
			OutFlight.Acceleration = 3600.f;
			OutFlight.PitchRate = 140.f;
			OutFlight.YawRate = 130.f;
			OutFlight.RollRate = 210.f;
			OutFlight.BoostDrainRate = 19.f;
			OutFlight.BarrelRollCooldown = 1.6f;
			OutStats.MaxEnergy = 950.f;
			OutStats.MaxShield = 1000.f;
			OutStats.MaxSP = 300.f;
			OutStats.MissileSalvoCount = 2;
			OutStats.MissileDamageMultiplier = 1.25f;
			break;

		case EGearType::AGear:
			OutFlight.MinSpeed = 0.f;
			OutFlight.MaxNormalSpeed = 2600.f;
			OutFlight.BoostSpeed = 4600.f;
			OutFlight.PitchRate = 85.f;
			OutFlight.YawRate = 85.f;
			OutFlight.RollRate = 110.f;
			OutFlight.bCanHover = true;
			OutStats.MaxEnergy = 1800.f;
			OutStats.MaxShield = 1900.f;
			OutStats.MaxSP = 280.f;
			OutStats.MissileSalvoCount = 2;
			OutStats.StandardDamageMultiplier = 1.45f;
			break;

		case EGearType::MGear:
			OutFlight.MinSpeed = 800.f;
			OutFlight.MaxNormalSpeed = 3300.f;
			OutFlight.BoostSpeed = 5800.f;
			OutFlight.PitchRate = 125.f;
			OutFlight.YawRate = 120.f;
			OutFlight.RollRate = 180.f;
			OutFlight.bCanReverseFlight = true;
			OutStats.MaxEnergy = 1150.f;
			OutStats.MaxShield = 1650.f;
			OutStats.ShieldRegenPerSec = 75.f;
			OutStats.MaxSP = 450.f;
			OutStats.SPRegenPerSec = 20.f;
			OutStats.MissileSalvoCount = 2;
			break;
		}
	}

	inline FString GetGearShortName(EGearType Type)
	{
		switch (Type)
		{
		case EGearType::BGear: return TEXT("B-GEAR");
		case EGearType::IGear: return TEXT("I-GEAR");
		case EGearType::AGear: return TEXT("A-GEAR");
		case EGearType::MGear: return TEXT("M-GEAR");
		default: return TEXT("GEAR");
		}
	}

	inline EGearSkillType GetSignatureSkill(EGearType Type)
	{
		switch (Type)
		{
		case EGearType::BGear: return EGearSkillType::AirBombing;
		case EGearType::IGear: return EGearSkillType::Frenzy;
		case EGearType::AGear: return EGearSkillType::SiegeMode;
		case EGearType::MGear: return EGearSkillType::RepairField;
		default: return EGearSkillType::None;
		}
	}

	inline FLinearColor GetFactionColor(EFactionType Faction)
	{
		switch (Faction)
		{
		case EFactionType::BCU: return FLinearColor(0.12f, 0.58f, 1.0f, 1.0f);
		case EFactionType::ANI: return FLinearColor(1.0f, 0.22f, 0.16f, 1.0f);
		default:                return FLinearColor(0.75f, 0.8f, 0.85f, 1.0f);
		}
	}
}
