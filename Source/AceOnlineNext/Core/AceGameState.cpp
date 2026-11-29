#include "Core/AceGameState.h"
#include "Net/UnrealNetwork.h"

void AAceGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAceGameState, BCUScore);
	DOREPLIFETIME(AAceGameState, ANIScore);
	DOREPLIFETIME(AAceGameState, bMothershipWarActive);
}
