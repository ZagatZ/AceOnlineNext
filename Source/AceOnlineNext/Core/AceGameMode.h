#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/GearTypes.h"
#include "Data/GearEquipmentTypes.h"
#include "AceGameMode.generated.h"

class AGearPawn;
class AAceMothership;
class AAceLandingPad;
class AAceStrategicPoint;
class AAceWarpGate;

/**
 * Zone / Nation War GameMode for dedicated server instances.
 * Manages:
 * - BCU vs ANI team balancing & Nation War scoring
 * - Mothership War arena setup (BCU/ANI Motherships, Base Landing Pads, Strategic Point Towers, Warp Gates)
 * - XP / SPI progression rewards & loadout/stat-preserving player respawns
 * - AI Squadron dogfight, Strategic Point & Mothership assault waves (incl. 100+ Gear stress tests)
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

	/** Called on server when a Strategic Point tower falls; breaches enemy Mothership shield & rewards XP/SPI. */
	void NotifyStrategicPointDestroyed(AAceStrategicPoint* DestroyedPoint, AController* KillerController);

	/** Called on server when a Nation Mothership is destroyed; triggers Nation War victory rewards. */
	void NotifyMothershipDestroyed(AAceMothership* DestroyedShip, AController* KillerController);

	/** Launch or reset a full BCU vs ANI Mothership War arena around a reference point. */
	UFUNCTION(BlueprintCallable, Category = "NationWar")
	void StartMothershipWar(const FVector& ArenaCenter);

	/** Spawn balanced BCU & ANI AI Gears around a reference location. */
	UFUNCTION(BlueprintCallable, Category = "NationWar|AI")
	void SpawnAISquadron(const FVector& AroundLocation, int32 CountPerFaction = 3);

	/** Populate the PvE Grind Sector with patrolling drones and a Sector Mini-Boss. */
	UFUNCTION(BlueprintCallable, Category = "PvE")
	void SpawnPvEGrindZone(const FVector& ZoneCenter);

protected:
	EFactionType AssignBalancedFaction();
	void RespawnPlayer(
		AController* ControllerToRespawn,
		EFactionType PreservedFaction,
		EGearType PreservedGear,
		FAceProgressionState PreservedProgression,
		FAceLoadoutState PreservedLoadout
	);
	void InitializeArenaAndSkirmish();
	void BroadcastNoticeToAllPlayers(const FString& Message, const FLinearColor& Color);

	UPROPERTY(EditDefaultsOnly, Category = "NationWar")
	float RespawnDelaySeconds = 4.0f;

private:
	int32 BCUCount = 0;
	int32 ANICount = 0;

	TWeakObjectPtr<AAceLandingPad> BCUPad;
	TWeakObjectPtr<AAceLandingPad> ANIPad;
	TWeakObjectPtr<AAceStrategicPoint> BCUStrategicPoint;
	TWeakObjectPtr<AAceStrategicPoint> ANIStrategicPoint;
	TWeakObjectPtr<AAceWarpGate> FrontlineWarpGate;
	TWeakObjectPtr<AAceWarpGate> OrbitWarpGate;
};
