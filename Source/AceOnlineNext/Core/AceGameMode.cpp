#include "Core/AceGameMode.h"
#include "Core/AceGameState.h"
#include "Core/AcePlayerController.h"
#include "AI/AceAIGearController.h"
#include "World/AceMothership.h"
#include "World/AceLandingPad.h"
#include "World/AceStrategicPoint.h"
#include "World/AceWarpGate.h"
#include "World/AcePvEMob.h"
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

	// Build connected AceOnline world: Safe Base -> PvE Grind Sector -> Warp Gate -> Nation War Mothership Arena
	FTimerHandle InitTimer;
	GetWorldTimerManager().SetTimer(InitTimer, this, &AAceGameMode::InitializeArenaAndSkirmish, 1.2f, false);
}

void AAceGameMode::InitializeArenaAndSkirmish()
{
	FVector PlayerStartLoc(0.f, 0.f, 4200.f);
	FVector PlayerForward(1.f, 0.f, 0.f);

	if (APlayerController* FirstPC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* PlayerPawn = FirstPC->GetPawn())
		{
			PlayerStartLoc = PlayerPawn->GetActorLocation();
			PlayerForward = PlayerPawn->GetActorForwardVector();
			PlayerForward.Z = 0.f;
			if (!PlayerForward.Normalize())
			{
				PlayerForward = FVector::ForwardVector;
			}
		}
	}

	const FVector SafeCenter(PlayerStartLoc.X, PlayerStartLoc.Y, FMath::Max(PlayerStartLoc.Z, 4000.f));

	// 1. PvE Grind Sector directly in front of player (+7500 cm ahead)
	const FVector PvECenter = SafeCenter + PlayerForward * 7500.f;
	SpawnPvEGrindZone(PvECenter);

	// 2. Full Nation War Arena (Motherships + Strategic Points + Base Pads + Warp Gates)
	const FVector WarCenter = SafeCenter + PlayerForward * 26000.f;
	StartMothershipWar(WarCenter);
}

void AAceGameMode::SpawnPvEGrindZone(const FVector& ZoneCenter)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const TArray<FString> MobNames = { TEXT("Tylent Scout"), TEXT("Assault Drone"), TEXT("Valkyrie Drone"), TEXT("Kael Interceptor") };

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 8 patrolling PvE Mobs around the grind zone
	for (int32 i = 0; i < 8; ++i)
	{
		const float Angle = (2.f * PI * i) / 8.f;
		const FVector SpawnLoc = ZoneCenter + FVector(FMath::Cos(Angle) * 3200.f, FMath::Sin(Angle) * 3200.f, FMath::FRandRange(-400.f, 700.f));
		if (AAcePvEMob* Mob = World->SpawnActor<AAcePvEMob>(AAcePvEMob::StaticClass(), SpawnLoc, FRotator::ZeroRotator, Params))
		{
			Mob->InitializeMob(MobNames[i % MobNames.Num()], 2 + (i % 5), false, ZoneCenter + FVector(FMath::FRandRange(-1500.f, 1500.f), FMath::FRandRange(-1500.f, 1500.f), 0.f));
		}
	}

	// 1 Iconic Sector Mini-Boss patrolling higher above the PvE field!
	const FVector BossLoc = ZoneCenter + FVector(0.f, 0.f, 1200.f);
	if (AAcePvEMob* Boss = World->SpawnActor<AAcePvEMob>(AAcePvEMob::StaticClass(), BossLoc, FRotator::ZeroRotator, Params))
	{
		Boss->InitializeMob(TEXT("[BOSS] HORNIAN COMMANDER"), 12, true, BossLoc);
	}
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

	// Place BCU Safe Base right near player's spawn area for instant safe landing/hangar access
	FVector BaseAnchor = ArenaCenter - FVector(26000.f, 0.f, 0.f);
	if (APlayerController* FirstPC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* PlayerPawn = FirstPC->GetPawn())
		{
			BaseAnchor = PlayerPawn->GetActorLocation() - PlayerPawn->GetActorForwardVector() * 2400.f;
		}
	}

	const FVector SafeCenter(ArenaCenter.X, ArenaCenter.Y, FMath::Max(ArenaCenter.Z, 4200.f));
	const float HalfSpan = 13500.f;

	const FVector BCUShipLoc = SafeCenter + FVector(-HalfSpan, 0.f, 700.f);
	const FVector ANIShipLoc = SafeCenter + FVector(HalfSpan, 0.f, 700.f);
	const FVector BCUPadLoc  = FVector(BaseAnchor.X, BaseAnchor.Y, FMath::Max(BaseAnchor.Z - 700.f, 2200.f));
	const FVector ANIPadLoc  = SafeCenter + FVector(HalfSpan, 0.f, -1400.f);

	const FVector BCUSPLoc   = SafeCenter + FVector(-6000.f, -6500.f, -300.f);
	const FVector ANISPLoc   = SafeCenter + FVector(6000.f, 6500.f, -300.f);

	// Warp Gate near Safe Base -> directly into Nation War Mothership Front, and Return Warp Gate back to Safe Base!
	const FVector BaseGateLoc = BCUPadLoc + FVector(3200.f, 2600.f, 900.f);
	const FVector WarGateLoc  = SafeCenter + FVector(-4500.f, 5500.f, 500.f);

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

	AAceWarpGate* NewBaseGate = World->SpawnActor<AAceWarpGate>(AAceWarpGate::StaticClass(), BaseGateLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewBaseGate) { NewBaseGate->ConfigureWarpGate(TEXT("WARP -> NATION WAR FRONT"), WarGateLoc + FVector(0.f, -1500.f, 200.f)); FrontlineWarpGate = NewBaseGate; }

	AAceWarpGate* NewWarGate = World->SpawnActor<AAceWarpGate>(AAceWarpGate::StaticClass(), WarGateLoc, FRotator::ZeroRotator, SpawnParams);
	if (NewWarGate) { NewWarGate->ConfigureWarpGate(TEXT("WARP -> SAFE BASE & PVE"), BaseGateLoc + FVector(0.f, -1500.f, 200.f)); OrbitWarpGate = NewWarGate; }

	GS->BCUMothership = BCUShip;
	GS->ANIMothership = ANIShip;
	GS->bMothershipWarActive = true;
	GS->LastWinningFaction = EFactionType::Neutral;

	SpawnAISquadron(SafeCenter, 4);

	BroadcastNoticeToAllPlayers(TEXT("PVE GRIND ZONE AHEAD! Fly through [WARP -> NATION WAR FRONT] for Mothership War!"), FLinearColor(1.f, 0.85f, 0.25f, 1.f));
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
