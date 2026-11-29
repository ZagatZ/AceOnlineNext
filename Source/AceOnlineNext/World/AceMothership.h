#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/GearTypes.h"
#include "AceMothership.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * Iconic AceOnline Nation War Mothership (BCU / ANI).
 * Colossal floating dreadnought with replicated Shield/Energy boss bars,
 * multi-part procedural hull, and anti-air defense turrets using UProjectilePoolSubsystem.
 */
UCLASS()
class ACEONLINENEXT_API AAceMothership : public AActor
{
	GENERATED_BODY()

public:
	AAceMothership();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	void InitializeFaction(EFactionType InFaction);

	/** Called when a friendly Strategic Point tower falls — breaches Mothership shield directly. */
	void ApplyStrategicPointBreach(float ShieldDamage);

	UFUNCTION(BlueprintPure, Category = "Mothership")
	EFactionType GetFaction() const { return Faction; }

	UFUNCTION(BlueprintPure, Category = "Mothership")
	float GetShieldRatio() const { return MaxShield > 0.f ? CurrentShield / MaxShield : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Mothership")
	float GetEnergyRatio() const { return MaxEnergy > 0.f ? CurrentEnergy / MaxEnergy : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Mothership")
	float GetCurrentShield() const { return CurrentShield; }

	UFUNCTION(BlueprintPure, Category = "Mothership")
	float GetCurrentEnergy() const { return CurrentEnergy; }

	UFUNCTION(BlueprintPure, Category = "Mothership")
	bool IsDestroyed() const { return bIsDestroyed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> HullCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MainHullMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BridgeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PortWingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StarboardWingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EnergyCoreMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Faction, EditAnywhere, BlueprintReadOnly, Category = "Mothership")
	EFactionType Faction = EFactionType::BCU;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mothership|Stats")
	float MaxShield = 12000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mothership|Stats")
	float MaxEnergy = 20000.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Mothership|Stats")
	float CurrentShield = 12000.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Mothership|Stats")
	float CurrentEnergy = 20000.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDestroyed, BlueprintReadOnly, Category = "Mothership|Stats")
	bool bIsDestroyed = false;

	UFUNCTION()
	void OnRep_Faction();

	UFUNCTION()
	void OnRep_IsDestroyed();

private:
	void ApplyFactionColors();
	void FireDefenseTurrets();

	float TurretFireTimer = 2.0f;
	float TimeSinceLastHit = 0.f;
	float BaseZ = 0.f;
	float HoverPhase = 0.f;
};
