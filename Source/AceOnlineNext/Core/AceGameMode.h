#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/GearTypes.h"
#include "AceGameMode.generated.h"

class AGearPawn;

/**
 * Zone / Nation War GameMode for dedicated server instances.
 * Handles BCU vs ANI team balancing, Nation War scoring, and automatic respawns.
 */
UCLASS()
class ACEONLINENEXT_API AAceGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAceGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Called on the server when a Gear is destroyed; updates Nation War score and schedules respawn. */
	void NotifyGearDestroyed(AGearPawn* Victim, AController* KillerController);

protected:
	EFactionType AssignBalancedFaction();
	void RespawnPlayer(AController* ControllerToRespawn, EFactionType PreservedFaction);

	UPROPERTY(EditDefaultsOnly, Category = "NationWar")
	float RespawnDelaySeconds = 4.0f;

private:
	int32 BCUCount = 0;
	int32 ANICount = 0;
};
