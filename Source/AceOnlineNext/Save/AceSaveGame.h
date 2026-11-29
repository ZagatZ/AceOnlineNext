#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Data/GearTypes.h"
#include "Data/GearEquipmentTypes.h"
#include "AceSaveGame.generated.h"

/**
 * Local persistent profile save for AceOnlineNext pilot progression,
 * 6-stat build, Gear class, SPI, and enchanted equipment loadout.
 */
UCLASS()
class ACEONLINENEXT_API UAceSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "Pilot")
	EGearType SavedGearType = EGearType::BGear;

	UPROPERTY(VisibleAnywhere, Category = "Pilot")
	FAceProgressionState SavedProgression;

	UPROPERTY(VisibleAnywhere, Category = "Pilot")
	FAceLoadoutState SavedLoadout;
};
