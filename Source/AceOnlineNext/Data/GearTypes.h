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
	AGear UMETA(DisplayName = "A-Gear (Hover Tank / Heavy Firepower)"),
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
 * Arcade flight handling parameters tuned per Gear archetype.
 */
USTRUCT(BlueprintType)
struct FGearFlightParams
{
	GENERATED_BODY()

	/** Minimum forward cruise speed (cm/s). A-Gear and M-Gear can hover or reverse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float MinSpeed = 800.f;

	/** Standard cruise speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float MaxNormalSpeed = 3500.f;

	/** Speed while boosting (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float BoostSpeed = 6200.f;

	/** Forward acceleration (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float Acceleration = 2600.f;

	/** Braking deceleration (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Speed")
	float Deceleration = 3200.f;

	/** Pitch rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float PitchRate = 115.f;

	/** Yaw rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float YawRate = 100.f;

	/** Roll rotation rate (deg/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Maneuverability")
	float RollRate = 160.f;

	/** Boost energy drain per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Boost")
	float BoostDrainRate = 25.f;

	/** Boost energy regen per second when not boosting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Boost")
	float BoostRegenRate = 18.f;

	/** Lateral impulse for evasive barrel roll (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Evasion")
	float BarrelRollImpulse = 2400.f;

	/** Cooldown between evasive barrel rolls (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Evasion")
	float BarrelRollCooldown = 2.5f;

	/** Whether this Gear can fly backwards (e.g., M-Gear). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Special")
	bool bCanReverseFlight = false;
};

/**
 * Base combat stats for a Gear archetype.
 */
USTRUCT(BlueprintType)
struct FGearCombatStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxEnergy = 1000.f; // HP

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxShield = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ShieldRegenPerSec = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ShieldRegenDelay = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxBoostEnergy = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float RadarRange = 35000.f; // 350m in UE cm
};

/**
 * Compact, bandwidth-optimized flight state replicated across 100+ clients.
 * Uses quantized vectors and packed rotation to minimize network footprint.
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
	uint16 SequenceNumber = 0;

	FReplicatedFlightState()
		: bIsBoosting(false)
		, bIsRolling(false)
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
	float DeltaTime = 0.f;

	UPROPERTY()
	uint16 SequenceNumber = 0;

	FGearFlightInput()
		: bBoost(false)
		, bBarrelRollLeft(false)
		, bBarrelRollRight(false)
	{
	}
};
