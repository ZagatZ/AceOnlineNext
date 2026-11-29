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
 * Playable AceOnline Gear Pawn (B-Gear, I-Gear, A-Gear, M-Gear).
 * Designed for high-concurrency multiplayer with quantized flight replication,
 * Energy/Shield combat stats, and Enhanced Input bindings.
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
	float GetEnergyRatio() const { return CombatStats.MaxEnergy > 0.f ? CurrentEnergy / CombatStats.MaxEnergy : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetShieldRatio() const { return CombatStats.MaxShield > 0.f ? CurrentShield / CombatStats.MaxShield : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	bool IsDead() const { return bIsDead; }

	void SetFaction(EFactionType NewFaction) { Faction = NewFaction; }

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

	// Data-driven Gear configuration
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gear|Config")
	TObjectPtr<UGearDataAsset> GearConfig;

	// Enhanced Input Assets (assign in Blueprint child class)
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

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadOnly, Category = "Gear|Identity")
	EGearType GearType = EGearType::BGear;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Stats")
	float CurrentEnergy = 1000.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Stats")
	float CurrentShield = 1200.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "Gear|Stats")
	bool bIsDead = false;

	UFUNCTION()
	void OnRep_IsDead();

	// Input handlers
	void HandlePitchYaw(const FInputActionValue& Value);
	void HandlePitchYawReleased(const FInputActionValue& Value);
	void HandleRoll(const FInputActionValue& Value);
	void HandleThrottle(const FInputActionValue& Value);
	void HandleBoostStarted();
	void HandleBoostEnded();
	void HandleBarrelRollLeft();
	void HandleBarrelRollRight();
	void HandleStandardFireStarted();
	void HandleStandardFireEnded();
	void HandleAdvancedFire();

private:
	void ApplyGearConfig();

	FGearCombatStats CombatStats;
	float TimeSinceLastHit = 0.f;

	// Cached input state forwarded to FlightMovement each tick
	float InputPitch = 0.f;
	float InputYaw = 0.f;
	float InputRoll = 0.f;
	float InputThrottle = 0.f;
	bool bInputBoost = false;

	float DefaultFOV = 90.f;
	float BoostFOV = 106.f;
};
