#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Data/GearTypes.h"
#include "GearPawn.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UGearFlightMovementComponent;
class UGearWeaponComponent;
class UGearDataAsset;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Playable & AI-capable AceOnline Gear Pawn (B-Gear, I-Gear, A-Gear, M-Gear).
 * Implements authentic AceOnline Energy/Shield/SP combat, virtual cursor steering,
 * class signature SP skills, camera toggle, and Iris-friendly quantized replication.
 */
UCLASS()
class ACEONLINENEXT_API AGearPawn : public APawn
{
	GENERATED_BODY()

public:
	AGearPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Gear|Identity")
	EFactionType GetFaction() const { return Faction; }

	UFUNCTION(BlueprintPure, Category = "Gear|Identity")
	EGearType GetGearType() const { return GearType; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentEnergy() const { return CurrentEnergy; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentShield() const { return CurrentShield; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentSP() const { return CurrentSP; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetEnergyRatio() const { return CombatStats.MaxEnergy > 0.f ? CurrentEnergy / CombatStats.MaxEnergy : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetShieldRatio() const { return CombatStats.MaxShield > 0.f ? CurrentShield / CombatStats.MaxShield : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetSPRatio() const { return CombatStats.MaxSP > 0.f ? CurrentSP / CombatStats.MaxSP : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Gear|Skills")
	bool IsInSiegeMode() const { return bInSiegeMode; }

	UFUNCTION(BlueprintPure, Category = "Gear|Skills")
	bool IsFrenzyActive() const { return bFrenzyActive; }

	void SetFaction(EFactionType NewFaction) { Faction = NewFaction; }

	/** Apply an AceOnline Gear class preset (B / I / A / M) on server or local preview. */
	void ApplyGearPreset(EGearType NewType, bool bResetVitals = true);

	/** Restore shield/energy (used by M-Gear Repair Field). */
	void ReceiveSupportRepair(float ShieldAmount, float EnergyAmount);

protected:
	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> RootCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ChassisMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGearFlightMovementComponent> FlightMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGearWeaponComponent> WeaponComponent;

	// Optional Data-driven Gear configuration asset
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gear|Config")
	TObjectPtr<UGearDataAsset> GearConfig;

	// Optional Editor Enhanced Input Assets (falls back to AAcePlayerController runtime actions)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> FlightMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_PitchYaw;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Roll;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Throttle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Boost;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_BarrelRollLeft;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_BarrelRollRight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_FireStandard;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_FireAdvanced;

	// Replicated Gear state
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadOnly, Category = "Gear|Identity")
	EFactionType Faction = EFactionType::Neutral;

	UPROPERTY(ReplicatedUsing = OnRep_GearType, EditAnywhere, BlueprintReadOnly, Category = "Gear|Identity")
	EGearType GearType = EGearType::BGear;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Stats")
	float CurrentEnergy = 1200.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Stats")
	float CurrentShield = 1250.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Stats")
	float CurrentSP = 320.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "Gear|Stats")
	bool bIsDead = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Skills")
	bool bInSiegeMode = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Skills")
	bool bFrenzyActive = false;

	UFUNCTION()
	void OnRep_IsDead();

	UFUNCTION()
	void OnRep_GearType();

	// Server RPCs for class switching, SP skills, and test AI spawning
	UFUNCTION(Server, Reliable)
	void ServerSelectGearType(EGearType NewType);

	UFUNCTION(Server, Reliable)
	void ServerUseSkill(int32 SkillSlot);

	UFUNCTION(Server, Reliable)
	void ServerRequestSpawnAIWave();

	// Input handlers
	void HandlePitchYaw(const FInputActionValue& Value);
	void HandleRoll(const FInputActionValue& Value);
	void HandleThrottle(const FInputActionValue& Value);
	void HandleBoostStarted();
	void HandleBoostEnded();
	void HandleBarrelRollLeft();
	void HandleBarrelRollRight();
	void HandleStandardFireStarted();
	void HandleStandardFireEnded();
	void HandleAdvancedFire();

	void HandleSelectBGear();
	void HandleSelectIGear();
	void HandleSelectAGear();
	void HandleSelectMGear();
	void HandleSkillF1();
	void HandleSkillF2();
	void HandleSkillF3();
	void HandleToggleCamera();
	void HandleSpawnAIWave();

private:
	void ApplyGearConfig();
	void UpdateChassisSilhouette();
	void UpdateSkillBuffs();

	FGearCombatStats CombatStats;
	float TimeSinceLastHit = 0.f;
	float FrenzyTimeRemaining = 0.f;

	// Cached input state forwarded to FlightMovement each tick
	float InputRoll = 0.f;
	float InputThrottle = 0.f;
	bool bInputBoost = false;
	bool bFirstPersonCamera = false;

	float DefaultFOV = 90.f;
	float BoostFOV = 108.f;
};
