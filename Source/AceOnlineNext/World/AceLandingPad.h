#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/GearTypes.h"
#include "AceLandingPad.generated.h"

class UStaticMeshComponent;

/**
 * Nation Base / Carrier Landing Deck (AceOnline City & Hangar Repair Pad).
 * Friendly Gears near the pad can press [L] to Land & rapidly restore Shield, Energy, SP, and Boost.
 */
UCLASS()
class ACEONLINENEXT_API AAceLandingPad : public AActor
{
	GENERATED_BODY()

public:
	AAceLandingPad();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeFaction(EFactionType InFaction);

	UFUNCTION(BlueprintPure, Category = "LandingPad")
	EFactionType GetFaction() const { return Faction; }

	UFUNCTION(BlueprintPure, Category = "LandingPad")
	float GetDockRadius() const { return DockRadius; }

	UFUNCTION(BlueprintPure, Category = "LandingPad")
	float GetSafeZoneRadius() const { return SafeZoneRadius; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DeckMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Faction, EditAnywhere, BlueprintReadOnly, Category = "LandingPad")
	EFactionType Faction = EFactionType::BCU;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LandingPad")
	float DockRadius = 3500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LandingPad")
	float SafeZoneRadius = 5200.f;

	UFUNCTION()
	void OnRep_Faction();

private:
	void ApplyFactionColors();
};
