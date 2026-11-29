#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "AceGameState.generated.h"

/**
 * Replicated zone state (Nation War scores, Mothership status, active player counts).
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
};
