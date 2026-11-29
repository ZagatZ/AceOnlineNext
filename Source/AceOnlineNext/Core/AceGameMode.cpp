#include "Core/AceGameMode.h"
#include "Core/AceGameState.h"
#include "Core/AcePlayerController.h"
#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "TimerManager.h"

AAceGameMode::AAceGameMode()
{
	DefaultPawnClass = AGearPawn::StaticClass();
	GameStateClass = AAceGameState::StaticClass();
	PlayerControllerClass = AAcePlayerController::StaticClass();
	HUDClass = AAceHUD::StaticClass();
}

void AAceGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (NewPlayer)
	{
		if (AGearPawn* Gear = Cast<AGearPawn>(NewPlayer->GetPawn()))
		{
			Gear->SetFaction(AssignBalancedFaction());
		}
	}
}

void AAceGameMode::NotifyGearDestroyed(AGearPawn* Victim, AController* KillerController)
{
	if (!IsValid(Victim))
	{
		return;
	}

	const EFactionType VictimFaction = Victim->GetFaction();

	// Update Nation War scoreboard
	if (AAceGameState* GS = GetGameState<AAceGameState>())
	{
		if (VictimFaction == EFactionType::BCU)
		{
			++GS->ANIScore;
		}
		else if (VictimFaction == EFactionType::ANI)
		{
			++GS->BCUScore;
		}
	}

	if (AController* VictimController = Victim->GetController())
	{
		FTimerHandle RespawnTimer;
		FTimerDelegate RespawnDel = FTimerDelegate::CreateUObject(this, &AAceGameMode::RespawnPlayer, VictimController, VictimFaction);
		GetWorldTimerManager().SetTimer(RespawnTimer, RespawnDel, RespawnDelaySeconds, false);
	}
}

void AAceGameMode::RespawnPlayer(AController* ControllerToRespawn, EFactionType PreservedFaction)
{
	if (!IsValid(ControllerToRespawn))
	{
		return;
	}

	if (APawn* OldPawn = ControllerToRespawn->GetPawn())
	{
		ControllerToRespawn->UnPossess();
		OldPawn->Destroy();
	}

	RestartPlayer(ControllerToRespawn);

	if (AGearPawn* NewGear = Cast<AGearPawn>(ControllerToRespawn->GetPawn()))
	{
		NewGear->SetFaction(PreservedFaction);
	}
}

EFactionType AAceGameMode::AssignBalancedFaction()
{
	if (BCUCount <= ANICount)
	{
		++BCUCount;
		return EFactionType::BCU;
	}

	++ANICount;
	return EFactionType::ANI;
}
