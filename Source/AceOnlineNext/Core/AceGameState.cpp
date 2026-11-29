#include "Core/AceGameState.h"
#include "World/AceMothership.h"
#include "Net/UnrealNetwork.h"

void AAceGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAceGameState, BCUScore);
	DOREPLIFETIME(AAceGameState, ANIScore);
	DOREPLIFETIME(AAceGameState, bMothershipWarActive);
	DOREPLIFETIME(AAceGameState, LastWinningFaction);
	DOREPLIFETIME(AAceGameState, BCUMothership);
	DOREPLIFETIME(AAceGameState, ANIMothership);
}
