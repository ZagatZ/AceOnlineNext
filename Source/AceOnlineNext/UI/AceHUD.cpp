#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "World/AceMothership.h"
#include "World/AceLandingPad.h"
#include "World/AceStrategicPoint.h"
#include "World/AceWarpGate.h"
#include "Core/AcePlayerController.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Combat/GearWeaponComponent.h"
#include "Combat/GearEquipmentComponent.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "Core/AceGameState.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void AAceHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		const float Dt = FMath::Clamp(World->GetDeltaSeconds(), 0.0005f, 0.25f);
		SmoothedFrameTime = FMath::Lerp(SmoothedFrameTime, Dt, 0.08f);
	}

	const float ScreenW = Canvas->ClipX;
	const float ScreenH = Canvas->ClipY;
	const float CenterX = ScreenW * 0.5f;
	const float CenterY = ScreenH * 0.5f;

	DrawReticle(CenterX, CenterY);
	DrawMothershipBossBars(ScreenW);

	APlayerController* PC = GetOwningPlayerController();
	AGearPawn* Gear = PC ? Cast<AGearPawn>(PC->GetPawn()) : nullptr;
	if (!IsValid(Gear))
	{
		return;
	}

	DrawStatusBars(Gear, ScreenW, ScreenH);
	DrawLockOnAndLead(Gear);
	DrawRadar(Gear, ScreenW, ScreenH);
	DrawCombatNotices(ScreenW);
	DrawStatPanel(Gear);
	DrawHangarPanel(Gear);
	DrawTelemetryPanel(ScreenW);

	// Missile incoming alert (flashing!)
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(PC))
	{
		if (AcePC->IsMissileWarningActive())
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 18.f);
			DrawText(
				TEXT("!! MISSILE INCOMING — PRESS [Q] OR [E] TO BARREL ROLL !!"),
				FLinearColor(1.f, 0.15f, 0.15f, 0.55f + 0.45f * Pulse),
				CenterX - 215.f,
				CenterY + 135.f,
				nullptr,
				1.12f
			);
		}
	}

	// Base Landing / Docked prompt
	if (Gear->IsLanded())
	{
		DrawText(
			TEXT("DOCKED ON BASE DECK — RAPID REPAIRING — PRESS [L] TO TAKEOFF"),
			FLinearColor(0.3f, 1.0f, 0.55f, 1.0f),
			CenterX - 210.f,
			CenterY - 155.f,
			nullptr,
			1.1f
		);
	}
	else if (Gear->IsNearFriendlyLandingPad())
	{
		DrawText(
			TEXT("FRIENDLY BASE IN RANGE — PRESS [L] TO LAND & REPAIR"),
			FLinearColor(0.35f, 0.9f, 1.0f, 1.0f),
			CenterX - 180.f,
			CenterY - 155.f,
			nullptr,
			1.05f
		);
	}
}

void AAceHUD::DrawReticle(float CenterX, float CenterY)
{
	// Classic AceOnline circular steering boundary
	const float RingRadius = 115.f;
	const int32 Segments = 32;
	const FLinearColor RingColor(0.25f, 0.85f, 0.55f, 0.35f);

	for (int32 i = 0; i < Segments; ++i)
	{
		const float A0 = (2.f * PI * i) / Segments;
		const float A1 = (2.f * PI * (i + 1)) / Segments;
		DrawLine(
			CenterX + FMath::Cos(A0) * RingRadius, CenterY + FMath::Sin(A0) * RingRadius,
			CenterX + FMath::Cos(A1) * RingRadius, CenterY + FMath::Sin(A1) * RingRadius,
			RingColor, 1.0f
		);
	}

	// Center fixed boresight crosshair
	const FLinearColor ReticleColor(0.2f, 1.0f, 0.45f, 0.85f);
	const float Gap = 7.f;
	const float Len = 12.f;

	DrawLine(CenterX - Gap - Len, CenterY, CenterX - Gap, CenterY, ReticleColor, 1.5f);
	DrawLine(CenterX + Gap, CenterY, CenterX + Gap + Len, CenterY, ReticleColor, 1.5f);
	DrawLine(CenterX, CenterY - Gap - Len, CenterX, CenterY - Gap, ReticleColor, 1.5f);
	DrawLine(CenterX, CenterY + Gap, CenterX, CenterY + Gap + Len, ReticleColor, 1.5f);

	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController()))
	{
		// Hit confirm diagonal X flash
		if (AcePC->IsHitConfirmActive())
		{
			const FLinearColor HitCol(1.f, 0.9f, 0.25f, 1.f);
			DrawLine(CenterX - 16.f, CenterY - 16.f, CenterX - 6.f, CenterY - 6.f, HitCol, 2.2f);
			DrawLine(CenterX + 6.f,  CenterY - 6.f,  CenterX + 16.f, CenterY - 16.f, HitCol, 2.2f);
			DrawLine(CenterX - 16.f, CenterY + 16.f, CenterX - 6.f, CenterY + 6.f, HitCol, 2.2f);
			DrawLine(CenterX + 6.f,  CenterY + 6.f,  CenterX + 16.f, CenterY + 16.f, HitCol, 2.2f);
		}

		// Virtual AceOnline steering cursor inside the ring
		const FVector2D Cursor = AcePC->GetVirtualCursor();
		const float CurX = CenterX + Cursor.X * RingRadius;
		const float CurY = CenterY - Cursor.Y * RingRadius;
		const FLinearColor CursorColor(0.95f, 1.0f, 0.35f, 0.95f);

		DrawLine(CenterX, CenterY, CurX, CurY, FLinearColor(0.95f, 1.0f, 0.35f, 0.35f), 1.0f);
		DrawLine(CurX - 6.f, CurY - 6.f, CurX + 6.f, CurY + 6.f, CursorColor, 1.8f);
		DrawLine(CurX - 6.f, CurY + 6.f, CurX + 6.f, CurY - 6.f, CursorColor, 1.8f);
	}
}

void AAceHUD::DrawMothershipBossBars(float ScreenW)
{
	AAceGameState* GS = GetWorld() ? GetWorld()->GetGameState<AAceGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	const float CenterX = ScreenW * 0.5f;
	const FString ScoreStr = FString::Printf(TEXT("NATION WAR   |   BCU: %d   vs   ANI: %d"), GS->BCUScore, GS->ANIScore);
	DrawText(ScoreStr, FLinearColor::White, CenterX - 135.f, 12.f, nullptr, 1.15f);

	auto DrawShipBar = [&](AAceMothership* Ship, float X, const FString& Title, const FLinearColor& Accent)
	{
		const float W = 210.f;
		const float Y = 36.f;
		DrawRect(FLinearColor(0.04f, 0.06f, 0.09f, 0.78f), X, Y, W, 34.f);

		if (IsValid(Ship) && !Ship->IsDestroyed())
		{
			DrawText(Title, Accent, X + 6.f, Y + 2.f, nullptr, 0.85f);
			DrawRect(FLinearColor(0.2f, 0.7f, 1.f, 0.95f), X + 6.f, Y + 17.f, (W - 12.f) * Ship->GetShieldRatio(), 5.f);
			DrawRect(Accent, X + 6.f, Y + 24.f, (W - 12.f) * Ship->GetEnergyRatio(), 6.f);
		}
		else
		{
			DrawText(Title + TEXT(" — DESTROYED"), FLinearColor(0.6f, 0.6f, 0.6f, 0.9f), X + 6.f, Y + 10.f, nullptr, 0.85f);
		}
	};

	DrawShipBar(GS->BCUMothership, CenterX - 230.f, TEXT("BCU MOTHERSHIP"), FLinearColor(0.25f, 0.7f, 1.f, 1.f));
	DrawShipBar(GS->ANIMothership, CenterX + 20.f,  TEXT("ANI MOTHERSHIP"), FLinearColor(1.f, 0.35f, 0.25f, 1.f));

	if (!GS->bMothershipWarActive && GS->LastWinningFaction != EFactionType::Neutral)
	{
		const FString Winner = (GS->LastWinningFaction == EFactionType::BCU) ? TEXT("BCU") : TEXT("ANI");
		DrawText(
			FString::Printf(TEXT("%s NATION WAR VICTORY!  Press [M] to launch a new Mothership War"), *Winner),
			FLinearColor(1.f, 0.88f, 0.2f, 1.f),
			CenterX - 220.f,
			76.f,
			nullptr,
			1.05f
		);
	}
}

void AAceHUD::DrawStatusBars(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	const float BarW = 220.f;
	const float BarH = 13.f;
	const float BaseX = 28.f;
	const float BaseY = ScreenH - 210.f;

	const FAceProgressionState& Prog = Gear->GetProgression();
	const float EnergyRatio = FMath::Clamp(Gear->GetEnergyRatio(), 0.f, 1.f);
	const float ShieldRatio = FMath::Clamp(Gear->GetShieldRatio(), 0.f, 1.f);
	const float SPRatio = FMath::Clamp(Gear->GetSPRatio(), 0.f, 1.f);
	const float XPRatio = Prog.XPToNextLevel > 0 ? FMath::Clamp(static_cast<float>(Prog.CurrentXP) / Prog.XPToNextLevel, 0.f, 1.f) : 0.f;

	float BoostRatio = 0.f;
	float SpeedKmh = 0.f;
	if (UGearFlightMovementComponent* MoveComp = Gear->FindComponentByClass<UGearFlightMovementComponent>())
	{
		BoostRatio = FMath::Clamp(MoveComp->GetBoostRatio(), 0.f, 1.f);
		SpeedKmh = MoveComp->GetCurrentSpeed() * 0.036f;
	}

	float HeatRatio = 0.f;
	float MissileReady = 1.f;
	bool bOverheated = false;
	if (UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>())
	{
		HeatRatio = WeaponComp->GetOverheatRatio();
		MissileReady = WeaponComp->GetMissileReadyRatio();
		bOverheated = WeaponComp->IsOverheated();
	}

	auto DrawBar = [&](float X, float Y, float W, float Ratio, const FLinearColor& FillColor, const FString& Label)
	{
		DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.78f), X, Y, W, BarH);
		DrawRect(FillColor, X + 2.f, Y + 2.f, (W - 4.f) * FMath::Clamp(Ratio, 0.f, 1.f), BarH - 4.f);
		DrawText(Label, FLinearColor::White, X + W + 8.f, Y - 1.f, nullptr, 0.95f);
	};

	DrawBar(BaseX, BaseY,        BarW, ShieldRatio, FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FString::Printf(TEXT("SHIELD %.0f/%.0f"), Gear->GetCurrentShield(), Gear->GetEffectiveMaxShield()));
	DrawBar(BaseX, BaseY + 19.f, BarW, EnergyRatio, FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FString::Printf(TEXT("ENERGY %.0f/%.0f"), Gear->GetCurrentEnergy(), Gear->GetEffectiveMaxEnergy()));
	DrawBar(BaseX, BaseY + 38.f, BarW, SPRatio,     FLinearColor(0.75f, 0.35f, 1.0f, 0.95f), FString::Printf(TEXT("SP     %.0f/%.0f"), Gear->GetCurrentSP(), Gear->GetEffectiveMaxSP()));
	DrawBar(BaseX, BaseY + 57.f, BarW, BoostRatio,  FLinearColor(1.0f, 0.65f, 0.15f, 0.95f), FString::Printf(TEXT("BOOST  %.0f%%"), BoostRatio * 100.f));
	DrawBar(BaseX, BaseY + 76.f, BarW, XPRatio,     FLinearColor(0.95f, 0.85f, 0.2f, 0.95f), FString::Printf(TEXT("LV.%d  XP %d/%d"), Prog.Level, Prog.CurrentXP, Prog.XPToNextLevel));

	// Right-side weapon gauges, SPI, Kits & Enchant quick badge
	const float RightX = ScreenW - 330.f;
	const FLinearColor HeatColor = bOverheated ? FLinearColor(1.f, 0.15f, 0.15f, 1.f) : FLinearColor(1.f, 0.85f, 0.2f, 0.95f);
	DrawBar(RightX, BaseY + 19.f, 175.f, HeatRatio, HeatColor, bOverheated ? TEXT("OVERHEAT!") : TEXT("STD HEAT"));
	DrawBar(RightX, BaseY + 38.f, 175.f, MissileReady, FLinearColor(0.2f, 0.9f, 0.9f, 0.95f), TEXT("MISSILE"));

	if (UGearEquipmentComponent* Equip = Gear->GetEquipmentComponent())
	{
		const FAceLoadoutState& L = Equip->GetLoadout();
		DrawText(
			FString::Printf(TEXT("KITS: [Z]SHD:%d  [X]ENG:%d  [V]SP:%d  |  PROT:%d"), L.ShieldKits, L.EnergyKits, L.SPKits, L.ProtectCards),
			FLinearColor(0.7f, 0.95f, 1.f, 0.95f),
			RightX, BaseY + 60.f, nullptr, 0.9f
		);
	}

	DrawText(
		FString::Printf(TEXT("SPI: %d   |   K/D: %d/%d"), Prog.SPI, Prog.Kills, Prog.Deaths),
		FLinearColor(1.f, 0.9f, 0.35f, 0.95f),
		RightX, BaseY + 80.f, nullptr, 1.0f
	);

	if (Prog.UnspentStatPoints > 0)
	{
		DrawText(
			FString::Printf(TEXT("[K] %d UNSPENT STAT POINTS!"), Prog.UnspentStatPoints),
			FLinearColor(0.35f, 1.f, 0.5f, 1.f),
			RightX, BaseY + 100.f, nullptr, 1.0f
		);
	}

	const FString FactionStr = (Gear->GetFaction() == EFactionType::BCU) ? TEXT("BCU")
		: (Gear->GetFaction() == EFactionType::ANI ? TEXT("ANI") : TEXT("NEUTRAL"));
	const FString GearName = AceGearPresets::GetGearShortName(Gear->GetGearType());
	const FString FormName = AceEquipmentHelpers::GetFormationName(Gear->GetActiveFormation());
	FString StatusFlags;
	if (Gear->IsInSiegeMode()) StatusFlags += TEXT(" [SIEGE]");
	if (Gear->IsFrenzyActive()) StatusFlags += TEXT(" [FRENZY]");
	if (Gear->IsLanded()) StatusFlags += TEXT(" [LANDED]");

	DrawText(
		FString::Printf(TEXT("[%s] %s%s  |  SPEED: %.0f km/h  |  FORM: %s"), *FactionStr, *GearName, *StatusFlags, SpeedKmh, *FormName),
		FLinearColor(0.95f, 0.98f, 1.0f, 0.95f),
		BaseX, BaseY + 106.f, nullptr, 1.0f
	);

	// Bottom MMO hotbar
	DrawText(
		TEXT("[1-4]Gear [F1-F3]Skills [Z/X/V]Kits [G]Form [K]Stats [H]Hangar/Enchant [L]Land [C]Cam [F4]Perf [P]+6 [F9]+20 Bots [M]New War"),
		FLinearColor(0.8f, 0.9f, 1.0f, 0.88f),
		BaseX, ScreenH - 26.f, nullptr, 0.88f
	);
}

void AAceHUD::DrawStatPanel(AGearPawn* Gear)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	if (!AcePC || !AcePC->IsStatPanelVisible())
	{
		return;
	}

	const FAceProgressionState& Prog = Gear->GetProgression();
	const float X = 28.f;
	const float Y = 115.f;
	const float W = 325.f;
	const float H = 215.f;

	DrawRect(FLinearColor(0.03f, 0.06f, 0.1f, 0.88f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(0.25f, 0.8f, 1.f, 0.85f), 1.5f);

	DrawText(
		FString::Printf(TEXT("GEAR STATS (Lv.%d)  —  Free Pts: %d"), Prog.Level, Prog.UnspentStatPoints),
		FLinearColor(0.35f, 0.95f, 1.f, 1.f),
		X + 10.f, Y + 8.f, nullptr, 1.0f
	);

	const float RowY = Y + 34.f;
	const float Step = 24.f;
	const FLinearColor StatColor(0.92f, 0.96f, 1.f, 0.95f);

	DrawText(FString::Printf(TEXT("[5] ATTACK : %3d  (+%.0f%% Weapon Dmg)"),    Prog.Attack,  (Prog.GetAttackMultiplier() - 1.f) * 100.f), StatColor, X + 12.f, RowY + Step * 0, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[6] DEFENSE: %3d  (-%.0f%% Dmg Taken)"),     Prog.Defense, Prog.GetDefenseMitigation() * 100.f),          StatColor, X + 12.f, RowY + Step * 1, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[7] FUEL   : %3d  (+%.0f Max Boost)"),       Prog.Fuel,    Prog.GetBoostBonus()),                         StatColor, X + 12.f, RowY + Step * 2, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[8] SPIRIT : %3d  (+%.0f Max SP)"),          Prog.Spirit,  Prog.GetSPBonus()),                            StatColor, X + 12.f, RowY + Step * 3, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[9] AGILITY: %3d  (%.0f%% Evade Chance)"),   Prog.Agility, Prog.GetEvasionChance() * 100.f),              StatColor, X + 12.f, RowY + Step * 4, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[0] SHIELD : %3d  (+%.0f Max Shield)"),      Prog.Shield,  Prog.GetShieldBonus()),                        StatColor, X + 12.f, RowY + Step * 5, nullptr, 0.92f);

	DrawText(TEXT("Press [5]-[0] to invest points  |  [K] Close"), FLinearColor(0.75f, 0.85f, 0.95f, 0.85f), X + 12.f, Y + H - 24.f, nullptr, 0.85f);
}

void AAceHUD::DrawHangarPanel(AGearPawn* Gear)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	UGearEquipmentComponent* Equip = Gear->GetEquipmentComponent();
	if (!AcePC || !AcePC->IsHangarPanelVisible() || !Equip)
	{
		return;
	}

	const FAceLoadoutState& L = Equip->GetLoadout();
	const FAceProgressionState& Prog = Gear->GetProgression();

	const float X = 28.f;
	const float Y = 115.f;
	const float W = 455.f;
	const float H = 248.f;

	DrawRect(FLinearColor(0.04f, 0.05f, 0.1f, 0.90f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(1.f, 0.72f, 0.2f, 0.9f), 1.5f);

	DrawText(
		FString::Printf(TEXT("HANGAR FACTORY & ENCHANT (+15)  |  SPI: %d  |  Protect Cards: %d"), Prog.SPI, L.ProtectCards),
		FLinearColor(1.f, 0.82f, 0.25f, 1.f),
		X + 10.f, Y + 8.f, nullptr, 0.95f
	);

	const FString StdTitle = AceEquipmentHelpers::FormatWeaponTitle(TEXT("Vulcan"), L.StandardEnchant, L.StandardPrefix, L.StandardSuffix);
	const FString AdvTitle = AceEquipmentHelpers::FormatWeaponTitle(TEXT("Bawoo"),  L.AdvancedEnchant, L.AdvancedPrefix, L.AdvancedSuffix);
	const FString ArmTitle = FString::Printf(TEXT("Binder Armor +%d (+%.0f SHD / +%.0f ENG)"), L.ArmorEnchant, L.GetArmorBonusShield(), L.GetArmorBonusEnergy());

	const float RowY = Y + 36.f;
	const float Step = 32.f;

	DrawText(
		FString::Printf(TEXT("[F5] STD: %s  (Next: %d SPI | %.0f%%)"), *StdTitle, AceEquipmentHelpers::GetEnchantSPICost(L.StandardEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.StandardEnchant) * 100.f),
		FLinearColor(0.55f, 0.95f, 1.f, 1.f), X + 12.f, RowY + Step * 0, nullptr, 0.88f
	);
	DrawText(
		FString::Printf(TEXT("[F6] ADV: %s  (Next: %d SPI | %.0f%%)"), *AdvTitle, AceEquipmentHelpers::GetEnchantSPICost(L.AdvancedEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.AdvancedEnchant) * 100.f),
		FLinearColor(1.f, 0.65f, 0.35f, 1.f), X + 12.f, RowY + Step * 1, nullptr, 0.88f
	);
	DrawText(
		FString::Printf(TEXT("[F7] ARM: %s  (Next: %d SPI | %.0f%%)"), *ArmTitle, AceEquipmentHelpers::GetEnchantSPICost(L.ArmorEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.ArmorEnchant) * 100.f),
		FLinearColor(0.45f, 1.f, 0.65f, 1.f), X + 12.f, RowY + Step * 2, nullptr, 0.88f
	);
	DrawText(
		TEXT("[F8] GAMBLE CARD (300 SPI): Reroll Prefix & Suffix (Hyper / Vanguard / of Salvo / of Cooling)"),
		FLinearColor(0.88f, 0.55f, 1.f, 1.f), X + 12.f, RowY + Step * 3, nullptr, 0.86f
	);
	DrawText(
		TEXT("[B]  SUPPLY BUNDLE (600 SPI): +5 Shield/Energy/SP Kits & +1 Enchant Protect Card"),
		FLinearColor(0.35f, 0.95f, 0.95f, 1.f), X + 12.f, RowY + Step * 4, nullptr, 0.86f
	);
	DrawText(
		TEXT("Safe up to +5. Above +5 failure drops to +5 unless a Protect Card is held!  |  [H] Close"),
		FLinearColor(0.85f, 0.85f, 0.85f, 0.85f), X + 12.f, Y + H - 26.f, nullptr, 0.82f
	);
}

void AAceHUD::DrawTelemetryPanel(float ScreenW)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	UWorld* World = GetWorld();
	if (!AcePC || !AcePC->IsTelemetryPanelVisible() || !World)
	{
		return;
	}

	int32 TotalGears = 0;
	int32 AliveGears = 0;
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		++TotalGears;
		if (IsValid(*It) && !(*It)->IsDead()) ++AliveGears;
	}

	int32 ActiveProj = 0, CapProj = 0;
	if (UProjectilePoolSubsystem* ProjPool = World->GetSubsystem<UProjectilePoolSubsystem>())
	{
		ActiveProj = ProjPool->GetActiveCount();
		CapProj = ProjPool->GetPoolCapacity();
	}

	int32 ActiveExp = 0, CapExp = 0;
	if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
	{
		ActiveExp = ExpPool->GetActiveCount();
		CapExp = ExpPool->GetPoolCapacity();
	}

	const float FPS = (SmoothedFrameTime > 0.f) ? (1.f / SmoothedFrameTime) : 0.f;
	const float FrameMs = SmoothedFrameTime * 1000.f;

	const FString NetStr = (World->GetNetMode() == NM_Client) ? TEXT("Client (Iris)")
		: (World->GetNetMode() == NM_ListenServer ? TEXT("ListenServer (Iris)") : TEXT("Standalone"));

	const float W = 285.f;
	const float H = 148.f;
	const float X = ScreenW - W - 24.f;
	const float Y = 215.f;

	DrawRect(FLinearColor(0.02f, 0.05f, 0.08f, 0.86f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(0.2f, 1.f, 0.55f, 0.9f), 1.5f);

	DrawText(TEXT("UE 5.8 MASSIVE-BATTLE TELEMETRY"), FLinearColor(0.25f, 1.f, 0.55f, 1.f), X + 10.f, Y + 8.f, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("FPS: %.1f  (%.2f ms/frame)"), FPS, FrameMs), FLinearColor::White, X + 10.f, Y + 32.f, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("Active Gears: %d / %d"), AliveGears, TotalGears), FLinearColor::White, X + 10.f, Y + 52.f, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("Projectile Pool: %d / %d (0 GC)"), ActiveProj, CapProj), FLinearColor(0.4f, 0.9f, 1.f, 1.f), X + 10.f, Y + 72.f, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("Explosion Pool:  %d / %d (0 GC)"), ActiveExp, CapExp), FLinearColor(1.f, 0.75f, 0.3f, 1.f), X + 10.f, Y + 92.f, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("Net Mode: %s | [F9]+20 Bots"), *NetStr), FLinearColor(0.8f, 0.9f, 1.f, 0.9f), X + 10.f, Y + 116.f, nullptr, 0.85f);
}

void AAceHUD::DrawCombatNotices(float ScreenW)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	if (!AcePC)
	{
		return;
	}

	const TArray<FAceHudNotice>& Notices = AcePC->GetHudNotices();
	float Y = AcePC->IsTelemetryPanelVisible() ? 380.f : 215.f;
	for (const FAceHudNotice& Notice : Notices)
	{
		const float Alpha = FMath::Clamp(Notice.TimeRemaining, 0.f, 1.f);
		FLinearColor Col = Notice.Color;
		Col.A = Alpha;
		DrawText(Notice.Text, Col, ScreenW - 445.f, Y, nullptr, 0.92f);
		Y += 20.f;
	}
}

void AAceHUD::DrawLockOnAndLead(AGearPawn* Gear)
{
	UWorld* World = GetWorld();
	UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>();
	AActor* LockedTarget = WeaponComp ? WeaponComp->GetLockedTarget() : nullptr;

	if (World)
	{
		// 1. Gears
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Other = *It;
			if (!IsValid(Other) || Other == Gear || Other->IsDead()) continue;

			const FVector ScreenPos = Project(Other->GetActorLocation());
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
			const FLinearColor Color = bIsAlly ? FLinearColor(0.2f, 0.75f, 1.0f, 0.75f) : FLinearColor(1.0f, 0.3f, 0.25f, 0.85f);
			const float Half = (Other == LockedTarget) ? 24.f : 12.f;

			DrawLine(ScreenPos.X - Half, ScreenPos.Y - Half, ScreenPos.X + Half, ScreenPos.Y - Half, Color, Other == LockedTarget ? 2.2f : 1.2f);
			DrawLine(ScreenPos.X - Half, ScreenPos.Y + Half, ScreenPos.X + Half, ScreenPos.Y + Half, Color, Other == LockedTarget ? 2.2f : 1.2f);
			DrawLine(ScreenPos.X - Half, ScreenPos.Y - Half, ScreenPos.X - Half, ScreenPos.Y + Half, Color, Other == LockedTarget ? 2.2f : 1.2f);
			DrawLine(ScreenPos.X + Half, ScreenPos.Y - Half, ScreenPos.X + Half, ScreenPos.Y + Half, Color, Other == LockedTarget ? 2.2f : 1.2f);

			const float DistM = FVector::Dist(Gear->GetActorLocation(), Other->GetActorLocation()) * 0.01f;
			if (Other == LockedTarget || DistM < 320.f)
			{
				DrawText(FString::Printf(TEXT("%s %.0fm"), *AceGearPresets::GetGearShortName(Other->GetGearType()), DistM), Color, ScreenPos.X - 28.f, ScreenPos.Y + Half + 3.f, nullptr, 0.85f);
			}
		}

		// 2. Strategic Point Towers
		for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
		{
			AAceStrategicPoint* Tower = *It;
			if (!IsValid(Tower) || Tower->IsDestroyed()) continue;

			const FVector ScreenPos = Project(Tower->GetActorLocation() + FVector(0.f, 0.f, 500.f));
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsAlly = (Tower->GetFaction() == Gear->GetFaction());
			const FLinearColor Color = bIsAlly ? FLinearColor(0.3f, 0.85f, 1.f, 0.85f) : FLinearColor(1.f, 0.65f, 0.15f, 0.95f);
			const float DistM = FVector::Dist(Gear->GetActorLocation(), Tower->GetActorLocation()) * 0.01f;
			DrawText(FString::Printf(TEXT("[%s] %.0fm"), *Tower->GetPointName(), DistM), Color, ScreenPos.X - 45.f, ScreenPos.Y, nullptr, 0.88f);
		}

		// 3. Motherships
		for (TActorIterator<AAceMothership> It(World); It; ++It)
		{
			AAceMothership* Ship = *It;
			if (!IsValid(Ship) || Ship->IsDestroyed()) continue;

			const FVector ScreenPos = Project(Ship->GetActorLocation());
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsAlly = (Ship->GetFaction() == Gear->GetFaction());
			const FLinearColor Color = bIsAlly ? FLinearColor(0.25f, 0.8f, 1.f, 0.9f) : FLinearColor(1.f, 0.25f, 0.2f, 0.95f);
			const float Half = (Ship == LockedTarget) ? 34.f : 20.f;

			DrawLine(ScreenPos.X - Half, ScreenPos.Y - Half, ScreenPos.X + Half, ScreenPos.Y - Half, Color, 2.f);
			DrawLine(ScreenPos.X - Half, ScreenPos.Y + Half, ScreenPos.X + Half, ScreenPos.Y + Half, Color, 2.f);
			DrawLine(ScreenPos.X - Half, ScreenPos.Y - Half, ScreenPos.X - Half, ScreenPos.Y + Half, Color, 2.f);
			DrawLine(ScreenPos.X + Half, ScreenPos.Y - Half, ScreenPos.X + Half, ScreenPos.Y + Half, Color, 2.f);

			const float DistM = FVector::Dist(Gear->GetActorLocation(), Ship->GetActorLocation()) * 0.01f;
			DrawText(FString::Printf(TEXT("[MOTHERSHIP] %.0fm"), DistM), Color, ScreenPos.X - 48.f, ScreenPos.Y + Half + 4.f, nullptr, 0.9f);
		}

		// 4. Friendly Base Landing Pad
		for (TActorIterator<AAceLandingPad> It(World); It; ++It)
		{
			AAceLandingPad* Pad = *It;
			if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction()) continue;

			const FVector ScreenPos = Project(Pad->GetActorLocation() + FVector(0.f, 0.f, 300.f));
			if (ScreenPos.Z > 0.f)
			{
				const float DistM = FVector::Dist(Gear->GetActorLocation(), Pad->GetActorLocation()) * 0.01f;
				DrawText(FString::Printf(TEXT("[BASE PAD] %.0fm"), DistM), FLinearColor(0.3f, 1.f, 0.6f, 0.9f), ScreenPos.X - 42.f, ScreenPos.Y, nullptr, 0.88f);
			}
		}

		// 5. Warp Gates
		for (TActorIterator<AAceWarpGate> It(World); It; ++It)
		{
			AAceWarpGate* Gate = *It;
			if (!IsValid(Gate)) continue;

			const FVector ScreenPos = Project(Gate->GetActorLocation() + FVector(0.f, 0.f, 450.f));
			if (ScreenPos.Z > 0.f)
			{
				const float DistM = FVector::Dist(Gear->GetActorLocation(), Gate->GetActorLocation()) * 0.01f;
				DrawText(FString::Printf(TEXT("[%s] %.0fm"), *Gate->GetGateLabel(), DistM), FLinearColor(0.75f, 0.45f, 1.f, 0.95f), ScreenPos.X - 55.f, ScreenPos.Y, nullptr, 0.88f);
			}
		}
	}

	if (!IsValid(LockedTarget))
	{
		return;
	}

	// Top-center Target Info Frame
	const float FrameX = Canvas->ClipX * 0.5f - 115.f;
	const float FrameY = 82.f;
	FString TargetTitle = TEXT("TARGET");
	float TargetShieldRatio = 0.f;
	float TargetEnergyRatio = 0.f;

	if (AGearPawn* LockedGear = Cast<AGearPawn>(LockedTarget))
	{
		TargetTitle = FString::Printf(TEXT("LOCK: %s (Lv.%d)"), *AceGearPresets::GetGearShortName(LockedGear->GetGearType()), LockedGear->GetProgression().Level);
		TargetShieldRatio = LockedGear->GetShieldRatio();
		TargetEnergyRatio = LockedGear->GetEnergyRatio();
	}
	else if (AAceMothership* LockedShip = Cast<AAceMothership>(LockedTarget))
	{
		TargetTitle = TEXT("LOCK: ENEMY MOTHERSHIP");
		TargetShieldRatio = LockedShip->GetShieldRatio();
		TargetEnergyRatio = LockedShip->GetEnergyRatio();
	}
	else if (AAceStrategicPoint* LockedTower = Cast<AAceStrategicPoint>(LockedTarget))
	{
		TargetTitle = FString::Printf(TEXT("LOCK: %s"), *LockedTower->GetPointName());
		TargetShieldRatio = 0.f;
		TargetEnergyRatio = LockedTower->GetHealthRatio();
	}

	DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.82f), FrameX, FrameY, 230.f, 44.f);
	DrawText(TargetTitle, FLinearColor(1.f, 0.35f, 0.3f, 1.f), FrameX + 8.f, FrameY + 4.f, nullptr, 0.95f);
	DrawRect(FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FrameX + 8.f, FrameY + 22.f, 214.f * TargetShieldRatio, 6.f);
	DrawRect(FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FrameX + 8.f, FrameY + 31.f, 214.f * TargetEnergyRatio, 6.f);

	// Velocity lead-aim indicator
	const FVector TargetLoc = LockedTarget->GetActorLocation();
	const float BulletSpeed = 19000.f;
	const float TimeToImpact = FVector::Dist(Gear->GetActorLocation(), TargetLoc) / BulletSpeed;
	const FVector PredictedLoc = TargetLoc + LockedTarget->GetVelocity() * TimeToImpact;
	const FVector LeadScreen = Project(PredictedLoc);
	if (LeadScreen.Z > 0.f)
	{
		const FLinearColor LeadColor(1.0f, 0.85f, 0.15f, 0.95f);
		const float R = 8.f;
		DrawLine(LeadScreen.X - R, LeadScreen.Y, LeadScreen.X + R, LeadScreen.Y, LeadColor, 1.5f);
		DrawLine(LeadScreen.X, LeadScreen.Y - R, LeadScreen.X, LeadScreen.Y + R, LeadColor, 1.5f);
	}
}

void AAceHUD::DrawRadar(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float RadarRadius = 82.f;
	const float RadarCenterX = ScreenW - RadarRadius - 24.f;
	const float RadarCenterY = RadarRadius + 24.f;
	const float RadarRangeCm = 48000.f;

	DrawRect(
		FLinearColor(0.03f, 0.06f, 0.1f, 0.74f),
		RadarCenterX - RadarRadius,
		RadarCenterY - RadarRadius,
		RadarRadius * 2.f,
		RadarRadius * 2.f
	);
	DrawLine(RadarCenterX - RadarRadius, RadarCenterY, RadarCenterX + RadarRadius, RadarCenterY, FLinearColor(0.2f, 0.45f, 0.6f, 0.35f), 1.f);
	DrawLine(RadarCenterX, RadarCenterY - RadarRadius, RadarCenterX, RadarCenterY + RadarRadius, FLinearColor(0.2f, 0.45f, 0.6f, 0.35f), 1.f);

	DrawRect(FLinearColor::White, RadarCenterX - 3.f, RadarCenterY - 3.f, 6.f, 6.f);

	const FVector MyLoc = Gear->GetActorLocation();
	const FRotator MyYawRot(0.f, Gear->GetActorRotation().Yaw, 0.f);

	auto ProjectToRadar = [&](const FVector& WorldPos, float& OutX, float& OutY, float& OutDeltaZ)
	{
		const FVector DeltaWorld = WorldPos - MyLoc;
		const FVector LocalDelta = MyYawRot.UnrotateVector(DeltaWorld);
		OutX = RadarCenterX + FMath::Clamp(LocalDelta.Y / RadarRangeCm, -0.95f, 0.95f) * RadarRadius;
		OutY = RadarCenterY + FMath::Clamp(-LocalDelta.X / RadarRangeCm, -0.95f, 0.95f) * RadarRadius;
		OutDeltaZ = DeltaWorld.Z;
	};

	// 1. Gears (^ above / v below)
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Other = *It;
		if (!IsValid(Other) || Other == Gear || Other->IsDead()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Other->GetActorLocation(), RX, RY, DZ);

		const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
		const FLinearColor DotColor = bIsAlly ? FLinearColor(0.25f, 0.7f, 1.0f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);

		if (DZ > 450.f)       DrawText(TEXT("^"), DotColor, RX - 4.f, RY - 8.f, nullptr, 0.9f);
		else if (DZ < -450.f) DrawText(TEXT("v"), DotColor, RX - 4.f, RY - 8.f, nullptr, 0.9f);
		else                  DrawRect(DotColor, RX - 3.f, RY - 3.f, 6.f, 6.f);
	}

	// 2. Strategic Points ('S')
	for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
	{
		AAceStrategicPoint* Tower = *It;
		if (!IsValid(Tower) || Tower->IsDestroyed()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Tower->GetActorLocation(), RX, RY, DZ);
		const FLinearColor TowerCol = (Tower->GetFaction() == Gear->GetFaction()) ? FLinearColor(0.3f, 0.85f, 1.f, 1.f) : FLinearColor(1.f, 0.65f, 0.15f, 1.f);
		DrawText(TEXT("S"), TowerCol, RX - 4.f, RY - 8.f, nullptr, 0.95f);
	}

	// 3. Motherships ('M')
	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* Ship = *It;
		if (!IsValid(Ship) || Ship->IsDestroyed()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Ship->GetActorLocation(), RX, RY, DZ);
		const FLinearColor ShipColor = (Ship->GetFaction() == Gear->GetFaction()) ? FLinearColor(0.3f, 0.85f, 1.f, 1.f) : FLinearColor(1.f, 0.2f, 0.2f, 1.f);
		DrawText(TEXT("M"), ShipColor, RX - 5.f, RY - 8.f, nullptr, 1.05f);
	}

	// 4. Friendly Base Pad ('H')
	for (TActorIterator<AAceLandingPad> It(World); It; ++It)
	{
		AAceLandingPad* Pad = *It;
		if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Pad->GetActorLocation(), RX, RY, DZ);
		DrawText(TEXT("H"), FLinearColor(0.3f, 1.f, 0.55f, 1.f), RX - 4.f, RY - 8.f, nullptr, 1.0f);
	}

	// 5. Warp Gates ('W')
	for (TActorIterator<AAceWarpGate> It(World); It; ++It)
	{
		AAceWarpGate* Gate = *It;
		if (!IsValid(Gate)) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Gate->GetActorLocation(), RX, RY, DZ);
		DrawText(TEXT("W"), FLinearColor(0.75f, 0.45f, 1.f, 1.f), RX - 5.f, RY - 8.f, nullptr, 0.95f);
	}
}
