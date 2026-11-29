#include "Core/AceGameMode.h"
#include "Core/AceGameState.h"
#include "Core/AcePlayerController.h"
#include "AI/AceAIGearController.h"
#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AAceGameMode::AAceGameMode()
{
	DefaultPawnClass = AGearPawn::StaticClass();
	GameStateClass = AAceGameState::StaticClass();
	PlayerControllerClass = AAcePlayerController::StaticClass();
	HUDClass = AAceHUD::StaticClass();
}

void AAceGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Spawn a small initial BCU vs ANI AI skirmish 2 seconds after launch so solo tests immediately have targets
	FTimerHandle InitTimer;
	GetWorldTimerManager().SetTimer(InitTimer, this, &AAceGameMode::SpawnInitialSkirmish, 2.0f, false);
}

void AAceGameMode::SpawnInitialSkirmish()
{
	FVector Center(0.f, 0.f, 4500.f);
	if (APlayerController* FirstPC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* PlayerPawn = FirstPC->GetPawn())
		{
			Center = PlayerPawn->GetActorLocation() + PlayerPawn->GetActorForwardVector() * 8000.f;
			Center.Z = FMath::Max(Center.Z, 3500.f);
		}
	}

	SpawnAISquadron(Center, 3);
}

void AAceGameMode::SpawnAISquadron(const FVector& AroundLocation, int32 CountPerFaction)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const EGearType Classes[4] = { EGearType::BGear, EGearType::IGear, EGearType::AGear, EGearType::MGear };

	for (int32 FactionIdx = 0; FactionIdx < 2; ++FactionIdx)
	{
		const EFactionType Faction = (FactionIdx == 0) ? EFactionType::BCU : EFactionType::ANI;
		const float SideSign = (FactionIdx == 0) ? -1.f : 1.f;

		for (int32 i = 0; i < CountPerFaction; ++i)
		{
			const FVector Offset(
				FMath::FRandRange(-4500.f, 4500.f) + SideSign * 5500.f,
				FMath::FRandRange(-4500.f, 4500.f),
				FMath::FRandRange(-600.f, 1400.f)
			);
			FVector SpawnLoc = AroundLocation + Offset;
			SpawnLoc.Z = FMath::Max(SpawnLoc.Z, 2800.f);

			const FRotator SpawnRot = (AroundLocation - SpawnLoc).Rotation();

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			AGearPawn* BotGear = World->SpawnActor<AGearPawn>(AGearPawn::StaticClass(), SpawnLoc, SpawnRot, SpawnParams);
			if (BotGear)
			{
				BotGear->SetFaction(Faction);
				BotGear->ApplyGearPreset(Classes[FMath::RandRange(0, 3)], true);

				AAceAIGearController* BotController = World->SpawnActor<AAceAIGearController>(AAceAIGearController::StaticClass(), SpawnLoc, SpawnRot, SpawnParams);
				if (BotController)
				{
					BotController->Possess(BotGear);
				}
			}
		}
	}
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
		if (VictimController->IsPlayerController())
		{
			FTimerHandle RespawnTimer;
			FTimerDelegate RespawnDel = FTimerDelegate::CreateUObject(this, &AAceGameMode::RespawnPlayer, VictimController, VictimFaction);
			GetWorldTimerManager().SetTimer(RespawnTimer, RespawnDel, RespawnDelaySeconds, false);
		}
		else
		{
			// Clean up destroyed AI bot & controller after short delay
			VictimController->UnPossess();
			VictimController->Destroy();
			Victim->SetLifeSpan(1.5f);
		}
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
