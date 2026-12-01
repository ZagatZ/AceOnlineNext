#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Data/GearTypes.h"
#include "GearFlightMovementComponent.generated.h"

/**
 * Arcade 6-DoF flight movement component inspired by AceOnline.
 * Supports client-side prediction, server-authoritative validation,
 * and smooth quantized interpolation for 100+ simulated proxies.
 */
UCLASS(ClassGroup = (AceOnline), meta = (BlueprintSpawnableComponent))
class ACEONLINENEXT_API UGearFlightMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

public:
	UGearFlightMovementComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Apply flight parameters from a GearDataAsset. */
	void ApplyFlightParams(const FGearFlightParams& InParams, float InMaxBoostEnergy);

	/** Set per-frame flight input from the owning player controller or AI controller. */
	void SetFlightInput(float Pitch, float Yaw, float Roll, float Throttle, bool bBoost);

	/** Trigger an evasive barrel roll (-1 = left, +1 = right). */
	void RequestBarrelRoll(int32 Direction);

	/** Toggle A-Gear Siege Mode (anchors position while allowing pitch/yaw turret aim). */
	void SetSiegeMode(bool bEnable) { bPendingSiegeMode = bEnable; }

	/** Toggle Base Landing / Docked state (zero movement while repairing on landing pad). */
	void SetLanded(bool bEnable) { bPendingLanded = bEnable; }

	/** Apply Fuel & Agility RPG stat bonuses. */
	void SetStatBonuses(float InTurnRateMultiplier, float InExtraMaxBoost);

	/** Squadron Arrow Formation speed multiplier (+15%). */
	void SetFormationSpeedMultiplier(float InSpeedMult) { FormationSpeedMult = FMath::Clamp(InSpeedMult, 0.7f, 1.5f); }

	/** Refill boost gauge (used by I-Gear Frenzy / Overdrive / Base Repair). */
	void RefillBoost(float Amount) { BoostEnergy = FMath::Clamp(BoostEnergy + Amount, 0.f, MaxBoostEnergy); }

	UFUNCTION(BlueprintPure, Category = "Flight")
	float GetCurrentSpeed() const { return CurrentSpeed; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	float GetSpeedRatio() const { return FlightParams.BoostSpeed > 0.f ? FMath::Clamp(CurrentSpeed / FlightParams.BoostSpeed, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	float GetBoostEnergy() const { return BoostEnergy; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	float GetBoostRatio() const { return MaxBoostEnergy > 0.f ? BoostEnergy / MaxBoostEnergy : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	bool IsBoosting() const { return bIsBoosting; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	bool IsRolling() const { return bIsRolling; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	bool IsInSiegeMode() const { return bInSiegeMode; }

	UFUNCTION(BlueprintPure, Category = "Flight")
	bool IsLanded() const { return bIsLanded; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	FGearFlightParams FlightParams;

	UPROPERTY(ReplicatedUsing = OnRep_ServerFlightState)
	FReplicatedFlightState ServerFlightState;

	UFUNCTION()
	void OnRep_ServerFlightState();

	UFUNCTION(Server, Unreliable)
	void ServerSendFlightInput(const FGearFlightInput& Input);

	/** Core deterministic movement step shared by client prediction and server authority. */
	void SimulateStep(const FGearFlightInput& Input);

	/** Smoothly interpolate remote (simulated proxy) Gears toward the latest server state. */
	void InterpolateSimulatedProxy(float DeltaTime);

private:
	// Current local inputs
	float PendingPitch = 0.f;
	float PendingYaw = 0.f;
	float PendingRoll = 0.f;
	float PendingThrottle = 0.f;
	bool bPendingBoost = false;
	bool bPendingRollLeft = false;
	bool bPendingRollRight = false;
	bool bPendingSiegeMode = false;
	bool bPendingLanded = false;

	// Runtime flight state
	float CurrentSpeed = 1200.f;
	float BoostEnergy = 100.f;
	float BaseMaxBoostEnergy = 100.f;
	float MaxBoostEnergy = 100.f;
	float StatTurnMultiplier = 1.0f;
	float FormationSpeedMult = 1.0f;
	bool bIsBoosting = false;
	bool bIsRolling = false;
	bool bInSiegeMode = false;
	bool bIsLanded = false;
	float RollTimeRemaining = 0.f;
	float RollCooldownRemaining = 0.f;
	int32 ActiveRollDirection = 0;

	// Authentic AceOnline horizon-stabilized Euler angles (never flips upside down accidentally!)
	float FlightYaw = 0.f;
	float FlightPitch = 0.f;
	float VisualBankRoll = 0.f;
	float BarrelRollSpinDeg = 0.f;
	bool bAnglesInitialized = false;

	// Client prediction ring buffer (unacknowledged moves)
	uint16 NextSequenceNumber = 1;
	TArray<FGearFlightInput> UnacknowledgedInputs;

	// Interpolation tuning for remote players
	UPROPERTY(EditDefaultsOnly, Category = "Flight|Network")
	float ProxyLocationInterpSpeed = 14.f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Network")
	float ProxyRotationInterpSpeed = 16.f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Network")
	float CorrectionErrorThreshold = 150.f; // cm
};
