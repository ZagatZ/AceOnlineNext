#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/GearTypes.h"
#include "AceGameMode.generated.h"

class AGearPawn;
class AAceMothership;
class AAceLandingPad;

/**
 * Zone / Nation War GameMode for dedicated server instances.
 * Manages:
 * - BCU vs ANI team balancing & Nation War scoring
 * - Mothership War arena setup (BCU & ANI Motherships + Base Landing Pads)
 * - XP / SPI progression rewards & stat-preserving player respawns
 * - AI Squadron dogfight & Mothership assault waves
 */
UCLASS()
class ACEONLINENEXT_API AAceGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAceGameMode();

	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Called on server when a Gear is destroyed; awards XP/SPI, updates score, and schedules respawn. */
	void NotifyGearDestroyed(AGearPawn* Victim, AController* KillerController);

	/** Called on server when a Nation Mothership is destroyed; triggers Nation War victory rewards. */
	void NotifyMothershipDestroyed(AAceMothership* DestroyedShip, AController* KillerController);

	/** Launch or reset a full BCU vs ANI Mothership War arena around a reference point. */
	UFUNCTION(BlueprintCallable, Category = "NationWar")
	void StartMothershipWar(const FVector& ArenaCenter);

	/** Spawn balanced BCU & ANI AI Gears around a reference location. */
	UFUNCTION(BlueprintCallable, Category = "NationWar|AI")
	void SpawnAISquadron(const FVector& AroundLocation, int32 CountPerFaction = 3);

protected:
	EFactionType AssignBalancedFaction();
	void RespawnPlayer(AController* ControllerToRespawn, EFactionType PreservedFaction, EGearType PreservedGear, FAceProgressionState PreservedProgression);
	void InitializeArenaAndSkirmish();
	void BroadcastNoticeToAllPlayers(const FString& Message, const FLinearColor& Color);

	UPROPERTY(EditDefaultsOnly, Category = "NationWar")
	float RespawnDelaySeconds = 4.0f;

private:
	int32 BCUCount = 0;
	int32 ANICount = 0;

	TWeakObjectPtr<AAceLandingPad> BCUPad;
	TWeakObjectPtr<AAceLandingPad> ANIPad;
};
