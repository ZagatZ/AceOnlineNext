#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/GearTypes.h"
#include "GearDataAsset.generated.h"

class UStaticMesh;
class UNiagaraSystem;

/**
 * Data-driven archetype asset for B-Gear, I-Gear, A-Gear, and M-Gear.
 * Create one UDataAsset per Gear in the UE5 Content Browser to tune stats without recompiling.
 */
UCLASS(BlueprintType)
class ACEONLINENEXT_API UGearDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	EGearType GearType = EGearType::BGear;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UStaticMesh> ChassisMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	TSoftObjectPtr<UNiagaraSystem> ThrusterVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flight")
	FGearFlightParams FlightParams;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FGearCombatStats CombatStats;
};
