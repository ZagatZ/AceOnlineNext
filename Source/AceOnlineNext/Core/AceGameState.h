#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Data/GearTypes.h"
#include "AceGameState.generated.h"

class AAceMothership;

/**
 * Replicated zone state (Nation War scores, live Motherships, victory banner).
 */
UCLASS()
class ACEONLINENEXT_API AAceGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	int32 BCUScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	int32 ANIScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	bool bMothershipWarActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	EFactionType LastWinningFaction = EFactionType::Neutral;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	TObjectPtr<AAceMothership> BCUMothership;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NationWar")
	TObjectPtr<AAceMothership> ANIMothership;
};
