#include "Core/AceGameMode.h"
#include "Core/AceGameState.h"
#include "Core/AcePlayerController.h"
#include "AI/AceAIGearController.h"
#include "World/AceMothership.h"
#include "World/AceLandingPad.h"
#include "World/AceStrategicPoint.h"
#include "World/AceWarpGate.h"
#include "Combat/GearEquipmentComponent.h"
#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "TimerManager.h"
#include "EngineUtils.h"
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

	FTimerHandle InitTimer;
	GetWorldTimerManager().SetTimer(InitTimer, this, &AAceGameMode::InitializeArenaAndSkirmish, 1.5f, false);
}

void AAceGameMode::InitializeArenaAndSkirmish()
{
	FVector ArenaCenter(0.f, 0.f, 4500.f);
	if (APlayerController* FirstPC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* PlayerPawn = FirstPC->GetPawn())
		{
			ArenaCenter = PlayerPawn->GetActorLocation() + PlayerPawn->GetActorForwardVector() * 11000.f;
			ArenaCenter.Z = FMath::Max(ArenaCenter.Z, 4200.f);
		}
	}

	StartMothershipWar(ArenaCenter);
}

void AAceGameMode::StartMothershipWar(const FVector& ArenaCenter)
{
	UWorld* World = GetWorld();
	AAceGameState* GS = GetGameState<AAceGameState>();
	if (!World || !GS)
	{
		return;
	}

	// Clean up previous arena structures if resetting war
	if (IsValid(GS->BCUMothership)) GS->BCUMothership->Destroy();
	if (IsValid(GS->ANIMothership)) GS->ANIMothership->Destroy();
	if (BCUPad.IsValid()) BCUPad->Destroy();
	if (ANIPad.IsValid()) ANIPad->Destroy();
	if (BCUStrategicPoint.IsValid()) BCUStrategicPoint->Destroy();
	if (ANIStrategicPoint.IsValid()) ANIStrategicPoint->Destroy();
	if (FrontlineWarpGate.IsValid()) FrontlineWarpGate->Destroy();
	if (OrbitWarpGate.IsValid()) OrbitWarpGate->Destroy();

	const FVector SafeCenter(ArenaCenter.X, ArenaCenter.Y, FMath::Max(ArenaCenter.Z, 4200.f));
	const float HalfSpan = 14000.f;

	const FVector BCUShipLoc = SafeCenter + FVector(-HalfSpan, 0.f, 700.f);
	const FVector ANIShipLoc = SafeCenter + FVector(HalfSpan, 0.f, 700.f);
	const FVector BCUPadLoc  = SafeCenter + FVector(-HalfSpan, 0.f, -1400.f);
	const FVector ANIPadLoc  = SafeCenter + FVector(HalfSpan, 0.f, -1400.f);

	const FVector BCUSPLoc   = SafeCenter + FVector(-6500.f, -7000.f, -400.f);
	const FVector ANISPLoc   = SafeCenter + FVector(6500.f, 7000.f, -400.f);

	const FVector FrontGateLoc = SafeCenter + FVector(0.f, 8500.f, 200.f);
	const FVector OrbitGateLoc = SafeCenter + FVector(0.f, 0.f, 7500.f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AAceMothership* BCUShip = World->SpawnActor<AAceMothership>(AAceMothership::StaticClass(), BCUShipLoc, FRotator(0.f, 0.f, 0.f), SpawnParams);
	if (BCUShip) BCUShip->InitializeFaction(EFactionType::BCU);

	AAceMothership* ANIShip = World->SpawnActor<AAceMothership>(AAceMothership::StaticClass(), ANIShipLoc, FRotator(0.f, 180.f, 0.f), SpawnParams);
	if (ANIShip) ANIShip->InitializeFaction(EFactionType::ANI);

	AAceLandingPad* NewBCUPad = World->SpawnActor<AAceLandingPad>(AAceLandingPad::StaticClass(), BCUPadLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewBCUPad) { NewBCUPad->InitializeFaction(EFactionType::BCU); BCUPad = NewBCUPad; }

	AAceLandingPad* NewANIPad = World->SpawnActor<AAceLandingPad>(AAceLandingPad::StaticClass(), ANIPadLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewANIPad) { NewANIPad->InitializeFaction(EFactionType::ANI); ANIPad = NewANIPad; }

	AAceStrategicPoint* NewBCUSP = World->SpawnActor<AAceStrategicPoint>(AAceStrategicPoint::StaticClass(), BCUSPLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewBCUSP) { NewBCUSP->InitializePoint(EFactionType::BCU, TEXT("BCU SP-ALPHA")); BCUStrategicPoint = NewBCUSP; }

	AAceStrategicPoint* NewANISP = World->SpawnActor<AAceStrategicPoint>(AAceStrategicPoint::StaticClass(), ANISPLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewANISP) { NewANISP->InitializePoint(EFactionType::ANI, TEXT("ANI SP-BETA")); ANIStrategicPoint = NewANISP; }

	AAceWarpGate* NewFrontGate = World->SpawnActor<AAceWarpGate>(AAceWarpGate::StaticClass(), FrontGateLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewFrontGate) { NewFrontGate->ConfigureWarpGate(TEXT("WARP -> HIGH ORBIT"), OrbitGateLoc + FVector(0.f, -1200.f, 0.f)); FrontlineWarpGate = NewFrontGate; }

	AAceWarpGate* NewOrbitGate = World->SpawnActor<AAceWarpGate>(AAceWarpGate::StaticClass(), OrbitGateLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewOrbitGate) { NewOrbitGate->ConfigureWarpGate(TEXT("WARP -> FRONTLINE"), FrontGateLoc + FVector(0.f, -1200.f, 0.f)); OrbitWarpGate = NewOrbitGate; }

	GS->BCUMothership = BCUShip;
	GS->ANIMothership = ANIShip;
	GS->bMothershipWarActive = true;
	GS->LastWinningFaction = EFactionType::Neutral;

	SpawnAISquadron(SafeCenter, 3);

	BroadcastNoticeToAllPlayers(TEXT("MOTHERSHIP WAR LIVE! Destroy Enemy SP Towers [S] to breach Mothership Shields!"), FLinearColor(1.f, 0.8f, 0.2f, 1.f));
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
				FMath::FRandRange(-5500.f, 5500.f) + SideSign * 6500.f,
				FMath::FRandRange(-5500.f, 5500.f),
				FMath::FRandRange(-700.f, 1800.f)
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
			Gear->LoadPilotProfileIfPlayer();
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

	if (AAceGameState* GS = GetGameState<AAceGameState>())
	{
		if (VictimFaction == EFactionType::BCU) ++GS->ANIScore;
		else if (VictimFaction == EFactionType::ANI) ++GS->BCUScore;
	}

	if (IsValid(KillerController))
	{
		if (AGearPawn* KillerGear = Cast<AGearPawn>(KillerController->GetPawn()))
		{
			if (KillerGear != Victim && KillerGear->GetFaction() != VictimFaction)
			{
				KillerGear->AwardCombatRewards(250, 220, true);
			}
		}
	}

	if (AController* VictimController = Victim->GetController())
	{
		if (VictimController->IsPlayerController())
		{
			const EGearType SavedGear = Victim->GetGearType();
			const FAceProgressionState SavedProg = Victim->GetProgression();
			const FAceLoadoutState SavedLoadout = Victim->GetEquipmentComponent()
				? Victim->GetEquipmentComponent()->GetLoadout()
				: FAceLoadoutState();

			FTimerHandle RespawnTimer;
			FTimerDelegate RespawnDel = FTimerDelegate::CreateUObject(
				this,
				&AAceGameMode::RespawnPlayer,
				VictimController,
				VictimFaction,
				SavedGear,
				SavedProg,
				SavedLoadout
			);
			GetWorldTimerManager().SetTimer(RespawnTimer, RespawnDel, RespawnDelaySeconds, false);
		}
		else
		{
			VictimController->UnPossess();
			VictimController->Destroy();
			Victim->SetLifeSpan(1.5f);
		}
	}
}

void AAceGameMode::NotifyStrategicPointDestroyed(AAceStrategicPoint* DestroyedPoint, AController* KillerController)
{
	if (!IsValid(DestroyedPoint))
	{
		return;
	}

	const EFactionType LoserFaction = DestroyedPoint->GetFaction();
	const EFactionType WinnerFaction = (LoserFaction == EFactionType::BCU) ? EFactionType::ANI : EFactionType::BCU;

	if (AAceGameState* GS = GetGameState<AAceGameState>())
	{
		if (WinnerFaction == EFactionType::BCU) GS->BCUScore += 10;
		else GS->ANIScore += 10;

		// Breach the loser nation's Mothership shield!
		AAceMothership* TargetShip = (LoserFaction == EFactionType::BCU) ? GS->BCUMothership.Get() : GS->ANIMothership.Get();
		if (IsValid(TargetShip) && !TargetShip->IsDestroyed())
		{
			TargetShip->ApplyStrategicPointBreach(3500.f);
		}
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Gear = *It;
			if (IsValid(Gear) && Gear->GetFaction() == WinnerFaction)
			{
				Gear->AwardCombatRewards(600, 900, false);
			}
		}
	}

	BroadcastNoticeToAllPlayers(
		FString::Printf(TEXT("STRATEGIC POINT %s DESTROYED! Mothership Shield Breached (-3500)!"), *DestroyedPoint->GetPointName()),
		FLinearColor(1.f, 0.65f, 0.15f, 1.f)
	);
}

void AAceGameMode::NotifyMothershipDestroyed(AAceMothership* DestroyedShip, AController* KillerController)
{
	if (!IsValid(DestroyedShip))
	{
		return;
	}

	const EFactionType LoserFaction = DestroyedShip->GetFaction();
	const EFactionType WinnerFaction = (LoserFaction == EFactionType::BCU) ? EFactionType::ANI : EFactionType::BCU;

	if (AAceGameState* GS = GetGameState<AAceGameState>())
	{
		GS->bMothershipWarActive = false;
		GS->LastWinningFaction = WinnerFaction;
		if (WinnerFaction == EFactionType::BCU) GS->BCUScore += 25;
		else GS->ANIScore += 25;
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Gear = *It;
			if (IsValid(Gear) && Gear->GetFaction() == WinnerFaction)
			{
				Gear->AwardCombatRewards(1500, 2500, false);
			}
		}
	}

	const FString WinnerStr = (WinnerFaction == EFactionType::BCU) ? TEXT("BCU") : TEXT("ANI");
	BroadcastNoticeToAllPlayers(
		FString::Printf(TEXT("%s VICTORY! Enemy Mothership Destroyed (+1500 XP, +2500 SPI)! Press [M] for New War!"), *WinnerStr),
		FLinearColor(1.f, 0.85f, 0.15f, 1.f)
	);
}

void AAceGameMode::BroadcastNoticeToAllPlayers(const FString& Message, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			if (AGearPawn* Gear = Cast<AGearPawn>(PC->GetPawn()))
			{
				Gear->ClientNotifyCombatEvent(Message, Color);
			}
		}
	}
}

void AAceGameMode::RespawnPlayer(
	AController* ControllerToRespawn,
	EFactionType PreservedFaction,
	EGearType PreservedGear,
	FAceProgressionState PreservedProgression,
	FAceLoadoutState PreservedLoadout)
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
		NewGear->ApplyGearPreset(PreservedGear, false);
		if (UGearEquipmentComponent* EquipComp = NewGear->GetEquipmentComponent())
		{
			EquipComp->RestoreLoadout(PreservedLoadout);
		}
		NewGear->RestoreProgression(PreservedProgression);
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
