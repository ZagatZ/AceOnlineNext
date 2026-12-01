#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Data/GearTypes.h"
#include "Data/GearEquipmentTypes.h"
#include "GearPawn.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USpringArmComponent;
class UCameraComponent;
class UGearFlightMovementComponent;
class UGearWeaponComponent;
class UGearEquipmentComponent;
class UGearDataAsset;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Playable & AI-capable AceOnline Gear Pawn (B-Gear, I-Gear, A-Gear, M-Gear).
 * Full AceOnline feature set:
 * - Multi-part procedural sci-fi fighter silhouette & faction livery (BCU Blue / ANI Red)
 * - 6-stat RPG progression (ATK/DEF/FUEL/SPI/AGI/SHD), XP, Leveling & SPI persistence
 * - +0..+15 Equipment Enchanting, Prefix/Suffix Gambling, Instant Repair Kits (Z/X/V)
 * - Squadron Formation Buffs (Triangle / Arrow / Diamond / Star)
 * - Base Landing/Takeoff rapid repair, Warp Gate travel, SP skills, and Iris-friendly replication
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

	UFUNCTION(BlueprintPure, Category = "Gear|Identity")
	EAceFormationType GetActiveFormation() const { return ActiveFormation; }

	UFUNCTION(BlueprintPure, Category = "Gear|Components")
	UGearEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentEnergy() const { return CurrentEnergy; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentShield() const { return CurrentShield; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetCurrentSP() const { return CurrentSP; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetEffectiveMaxEnergy() const;

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetEffectiveMaxShield() const;

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetEffectiveMaxSP() const { return CombatStats.MaxSP + Progression.GetSPBonus(); }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetEnergyRatio() const { const float MaxE = GetEffectiveMaxEnergy(); return MaxE > 0.f ? CurrentEnergy / MaxE : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetShieldRatio() const { const float MaxS = GetEffectiveMaxShield(); return MaxS > 0.f ? CurrentShield / MaxS : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	float GetSPRatio() const { const float MaxS = GetEffectiveMaxSP(); return MaxS > 0.f ? CurrentSP / MaxS : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	const FAceProgressionState& GetProgression() const { return Progression; }

	UFUNCTION(BlueprintPure, Category = "Gear|Stats")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Gear|Skills")
	bool IsInSiegeMode() const { return bInSiegeMode; }

	UFUNCTION(BlueprintPure, Category = "Gear|Skills")
	bool IsFrenzyActive() const { return bFrenzyActive; }

	UFUNCTION(BlueprintPure, Category = "Gear|Flight")
	bool IsLanded() const { return bIsLanded; }

	UFUNCTION(BlueprintPure, Category = "Gear|Flight")
	bool IsNearFriendlyLandingPad() const;

	/** Returns true if inside friendly Nation Safe Base / City dome (100% damage immunity). */
	UFUNCTION(BlueprintPure, Category = "Gear|Flight")
	bool IsInSafeZone() const;

	void SetFaction(EFactionType NewFaction);

	/** Apply an AceOnline Gear class preset (B / I / A / M) on server or local preview. */
	void ApplyGearPreset(EGearType NewType, bool bResetVitals = true);

	/** Restore persisted RPG build & loadout after respawn or SaveGame load. */
	void RestoreProgression(const FAceProgressionState& SavedState);

	/** Called whenever equipment/enchanting changes to refresh Weapon/Shield/Energy bonuses. */
	void OnEquipmentChanged();

	/** Server-authoritative SPI expenditure for Enchanting, Gambling, and Hangar Shop. */
	bool TrySpendSPI(int32 Cost);

	/** Award XP & SPI on server (handles Level-Ups, SaveGame persistence & client notifications). */
	void AwardCombatRewards(int32 XPAmount, int32 SPIAmount, bool bCountAsKill);

	/** Restore shield/energy + grant M-Gear Defense/Evasion support buff. */
	void ReceiveSupportRepair(float ShieldAmount, float EnergyAmount, float BuffDurationSec = 15.f);

	/** Rapid restore when docked on friendly Base Pad or consuming Repair Kits. */
	void ReceiveBaseDockRepair(float ShieldAmount, float EnergyAmount, float SPAmount, float BoostAmount);

	/** Warp Gate support with brief arrival cooldown. */
	bool CanUseWarpGate() const { return WarpCooldownRemaining <= 0.f; }
	void ExecuteWarpTo(const FVector& Destination, const FString& GateLabel);

	/** Persist/Restore local pilot progression & enchanted loadout to SaveGame slot. */
	void SavePilotProfile();
	void LoadPilotProfileIfPlayer();

	/** Local visual alert when an enemy homing missile targets this Gear. */
	void NotifyLocalMissileWarning();

	UFUNCTION(Client, Reliable)
	void ClientNotifyCombatEvent(const FString& Message, FLinearColor Color);

	UFUNCTION(Client, Unreliable)
	void ClientNotifyHitConfirm();

	UFUNCTION(Client, Unreliable)
	void ClientSpawnFloatingDamage(FVector_NetQuantize WorldPos, int32 DamageValue, EAceHitFlag HitFlag);

protected:
	// Core components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> RootCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ChassisMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftWingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightWingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CockpitMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TailFinMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftThrusterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightThrusterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGearFlightMovementComponent> FlightMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGearWeaponComponent> WeaponComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGearEquipmentComponent> EquipmentComponent;

	// Optional Data-driven Gear configuration asset
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gear|Config")
	TObjectPtr<UGearDataAsset> GearConfig;

	// Optional Editor Enhanced Input Assets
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
	UPROPERTY(ReplicatedUsing = OnRep_Faction, EditAnywhere, BlueprintReadOnly, Category = "Gear|Identity")
	EFactionType Faction = EFactionType::Neutral;

	UPROPERTY(ReplicatedUsing = OnRep_GearType, EditAnywhere, BlueprintReadOnly, Category = "Gear|Identity")
	EGearType GearType = EGearType::BGear;

	UPROPERTY(ReplicatedUsing = OnRep_Formation, BlueprintReadOnly, Category = "Gear|Formation")
	EAceFormationType ActiveFormation = EAceFormationType::None;

	UPROPERTY(ReplicatedUsing = OnRep_Progression, BlueprintReadOnly, Category = "Gear|Progression")
	FAceProgressionState Progression;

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

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Gear|Flight")
	bool bIsLanded = false;

	UFUNCTION()
	void OnRep_IsDead();

	UFUNCTION()
	void OnRep_GearType();

	UFUNCTION()
	void OnRep_Faction();

	UFUNCTION()
	void OnRep_Progression();

	UFUNCTION()
	void OnRep_Formation();

	// Server RPCs
	UFUNCTION(Server, Reliable)
	void ServerSelectGearType(EGearType NewType);

	UFUNCTION(Server, Reliable)
	void ServerUseSkill(int32 SkillSlot);

	UFUNCTION(Server, Reliable)
	void ServerRequestSpawnAIWave();

	UFUNCTION(Server, Reliable)
	void ServerRequestStressTestWave();

	UFUNCTION(Server, Reliable)
	void ServerToggleLanding();

	UFUNCTION(Server, Reliable)
	void ServerAllocateStat(EAceStatType StatType);

	UFUNCTION(Server, Reliable)
	void ServerRequestMothershipWar();

	UFUNCTION(Server, Reliable)
	void ServerCycleFormation();

	UFUNCTION(Server, Reliable)
	void ServerEnchantSlot(int32 SlotIndex);

	UFUNCTION(Server, Reliable)
	void ServerGambleWeapon();

	UFUNCTION(Server, Reliable)
	void ServerBuySupplyBundle();

	UFUNCTION(Server, Reliable)
	void ServerUseRepairKit(int32 KitType);

	// Input handlers
	void HandlePitchYaw(const FInputActionValue& Value);
	void HandleRoll(const FInputActionValue& Value);
	void HandleThrottle(const FInputActionValue& Value);
	void HandleBoostStarted();
	void HandleBoostEnded();
	void HandleBarrelRollLeft();
	void HandleBarrelRollRight();
	void HandleTapLeft();
	void HandleTapRight();
	void HandleCycleTarget();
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
	void HandleStressTestWave();
	void HandleToggleLanding();
	void HandleToggleStats();
	void HandleToggleHangar();
	void HandleToggleTelemetry();
	void HandleStartMothershipWar();
	void HandleCycleFormation();

	void HandleEnchantStandard();
	void HandleEnchantAdvanced();
	void HandleEnchantArmor();
	void HandleGambleWeapon();
	void HandleBuySupplyBundle();
	void HandleUseShieldKit();
	void HandleUseEnergyKit();
	void HandleUseSPKit();

	void HandleAllocAttack();
	void HandleAllocDefense();
	void HandleAllocFuel();
	void HandleAllocSpirit();
	void HandleAllocAgility();
	void HandleAllocShield();

private:
	void ApplyGearConfig();
	void ApplyProgressionBonuses();
	void ApplyFormationBonuses();
	void UpdateChassisSilhouette();
	void ApplyFactionLivery();
	void UpdateSkillBuffs();

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LeftThrusterMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RightThrusterMID;

	FGearCombatStats CombatStats;
	float TimeSinceLastHit = 0.f;
	float FrenzyTimeRemaining = 0.f;
	float SupportBuffRemaining = 0.f;
	float WarpCooldownRemaining = 0.f;
	float LastTapLeftTime = -10.f;
	float LastTapRightTime = -10.f;
	bool bGambleToggleAdvanced = false;
	bool bProfileLoaded = false;

	float InputRoll = 0.f;
	float InputThrottle = 0.f;
	bool bInputBoost = false;
	bool bFirstPersonCamera = false;

	float DefaultFOV = 90.f;
	float BoostFOV = 108.f;
	float SiegeFOV = 58.f;
};
