#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/GearTypes.h"
#include "AceGameMode.generated.h"

class AGearPawn;

/**
 * Zone / Nation War GameMode for dedicated server instances.
 * Handles BCU vs ANI balancing, Nation War scoring, automatic respawns,
 * and AI Squadron spawning for solo playtesting & 100+ Gear stress tests.
 */
UCLASS()
class ACEONLINENEXT_API AAceGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAceGameMode();

	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Called on the server when a Gear is destroyed; updates Nation War score and schedules respawn. */
	void NotifyGearDestroyed(AGearPawn* Victim, AController* KillerController);

	/** Spawn balanced BCU & ANI AI Gears around a reference location. */
	UFUNCTION(BlueprintCallable, Category = "NationWar|AI")
	void SpawnAISquadron(const FVector& AroundLocation, int32 CountPerFaction = 3);

protected:
	EFactionType AssignBalancedFaction();
	void RespawnPlayer(AController* ControllerToRespawn, EFactionType PreservedFaction);
	void SpawnInitialSkirmish();

	UPROPERTY(EditDefaultsOnly, Category = "NationWar")
	float RespawnDelaySeconds = 4.0f;

private:
	int32 BCUCount = 0;
	int32 ANICount = 0;
};
