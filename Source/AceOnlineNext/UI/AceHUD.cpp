#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "World/AceMothership.h"
#include "World/AceLandingPad.h"
#include "World/AceStrategicPoint.h"
#include "World/AceWarpGate.h"
#include "World/AcePvEMob.h"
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

	DrawMothershipBossBars(ScreenW);

	APlayerController* PC = GetOwningPlayerController();
	AGearPawn* Gear = PC ? Cast<AGearPawn>(PC->GetPawn()) : nullptr;
	if (!IsValid(Gear))
	{
		return;
	}

	DrawLockOnAndWorldMarkers(Gear);
	DrawFloatingDamages();
	DrawCockpitArcsAndCursor(Gear, ScreenW, ScreenH);
	DrawTopLeftPilotFrame(Gear);
	DrawCircularRadar(Gear, ScreenW, ScreenH);
	DrawBottomQuickbarAndXP(Gear, ScreenW, ScreenH);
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
				TEXT("!! MISSILE INCOMING — DOUBLE-TAP [A/D] OR [Q/E] TO BARREL ROLL !!"),
				FLinearColor(1.f, 0.15f, 0.15f, 0.55f + 0.45f * Pulse),
				CenterX - 245.f,
				CenterY + 150.f,
				nullptr,
				1.12f
			);
		}
	}

	// Safe Base / Docked prompts
	if (Gear->IsLanded())
	{
		DrawText(
			TEXT("DOCKED ON SAFE BASE — RAPID REPAIRING — PRESS [L] TO TAKEOFF"),
			FLinearColor(0.3f, 1.0f, 0.55f, 1.0f),
			CenterX - 215.f,
			CenterY - 165.f,
			nullptr,
			1.1f
		);
	}
	else if (Gear->IsNearFriendlyLandingPad())
	{
		DrawText(
			TEXT("SAFE BASE IN RANGE — PRESS [L] TO LAND & REPAIR"),
			FLinearColor(0.35f, 0.95f, 1.0f, 1.0f),
			CenterX - 175.f,
			CenterY - 165.f,
			nullptr,
			1.05f
		);
	}
}

void AAceHUD::DrawArc(float CX, float CY, float Radius, float StartDeg, float EndDeg, int32 Segments, const FLinearColor& Color, float Thickness)
{
	if (Segments <= 0) return;

	for (int32 i = 0; i < Segments; ++i)
	{
		const float A0 = FMath::DegreesToRadians(FMath::Lerp(StartDeg, EndDeg, static_cast<float>(i) / Segments));
		const float A1 = FMath::DegreesToRadians(FMath::Lerp(StartDeg, EndDeg, static_cast<float>(i + 1) / Segments));
		DrawLine(
			CX + FMath::Cos(A0) * Radius, CY + FMath::Sin(A0) * Radius,
			CX + FMath::Cos(A1) * Radius, CY + FMath::Sin(A1) * Radius,
			Color, Thickness
		);
	}
}

void AAceHUD::DrawCockpitArcsAndCursor(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	const float CX = ScreenW * 0.5f;
	const float CY = ScreenH * 0.5f;
	const float ArcRadius = 128.f;

	float SpeedRatio = 0.f, BoostRatio = 0.f, SpeedKmh = 0.f;
	bool bBoosting = false;
	if (UGearFlightMovementComponent* MoveComp = Gear->FindComponentByClass<UGearFlightMovementComponent>())
	{
		SpeedRatio = MoveComp->GetSpeedRatio();
		BoostRatio = MoveComp->GetBoostRatio();
		SpeedKmh = MoveComp->GetCurrentSpeed() * 0.036f;
		bBoosting = MoveComp->IsBoosting();
	}

	float HeatRatio = 0.f, MissileReady = 1.f;
	bool bOverheated = false;
	bool bHasLock = false;
	if (UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>())
	{
		HeatRatio = WeaponComp->GetOverheatRatio();
		MissileReady = WeaponComp->GetMissileReadyRatio();
		bOverheated = WeaponComp->IsOverheated();
		bHasLock = IsValid(WeaponComp->GetLockedTarget());
	}

	const FLinearColor TrackBg(0.15f, 0.25f, 0.35f, 0.35f);

	// 1. LEFT ARC: Speed / Throttle (AceOnline left cockpit bracket)
	DrawArc(CX, CY, ArcRadius, 145.f, 215.f, 16, TrackBg, 4.f);
	if (SpeedRatio > 0.01f)
	{
		const FLinearColor SpdCol = bBoosting ? FLinearColor(1.f, 0.55f, 0.12f, 0.95f) : FLinearColor(0.2f, 0.9f, 1.f, 0.9f);
		DrawArc(CX, CY, ArcRadius, 215.f - 70.f * SpeedRatio, 215.f, 14, SpdCol, 4.5f);
	}
	DrawText(FString::Printf(TEXT("%.0f"), SpeedKmh), FLinearColor(0.75f, 0.95f, 1.f, 0.9f), CX - ArcRadius - 46.f, CY - 8.f, nullptr, 0.95f);

	// 2. RIGHT ARC: Standard Weapon Overheat + Outer Missile Ready Arc (AceOnline right cockpit bracket)
	DrawArc(CX, CY, ArcRadius, -35.f, 35.f, 16, TrackBg, 4.f);
	if (HeatRatio > 0.01f)
	{
		const FLinearColor HeatCol = bOverheated ? FLinearColor(1.f, 0.15f, 0.15f, 1.f) : FLinearColor::LerpUsingHSV(FLinearColor(0.25f, 1.f, 0.55f, 0.9f), FLinearColor(1.f, 0.25f, 0.1f, 1.f), HeatRatio);
		DrawArc(CX, CY, ArcRadius, 35.f - 70.f * HeatRatio, 35.f, 14, HeatCol, 4.5f);
	}
	DrawArc(CX, CY, ArcRadius + 9.f, -30.f, 30.f, 12, FLinearColor(0.1f, 0.2f, 0.28f, 0.3f), 3.f);
	if (MissileReady > 0.01f)
	{
		const FLinearColor MslCol = (MissileReady >= 0.99f) ? FLinearColor(1.f, 0.72f, 0.15f, 0.95f) : FLinearColor(0.25f, 0.85f, 0.95f, 0.75f);
		DrawArc(CX, CY, ArcRadius + 9.f, 30.f - 60.f * MissileReady, 30.f, 12, MslCol, 3.2f);
	}
	if (bOverheated)
	{
		DrawText(TEXT("OVERHEAT!"), FLinearColor(1.f, 0.2f, 0.2f, 1.f), CX + ArcRadius + 18.f, CY - 8.f, nullptr, 0.9f);
	}

	// 3. BOTTOM ARC: AceOnline Booster Gauge!
	DrawArc(CX, CY, ArcRadius, 60.f, 120.f, 16, TrackBg, 4.f);
	if (BoostRatio > 0.01f)
	{
		DrawArc(CX, CY, ArcRadius, 120.f - 60.f * BoostRatio, 120.f, 14, FLinearColor(1.f, 0.72f, 0.12f, 0.95f), 4.8f);
	}

	// Center fixed nose reference dot
	DrawRect(FLinearColor(0.3f, 1.f, 0.55f, 0.65f), CX - 2.f, CY - 2.f, 4.f, 4.f);

	// 4. FREE FULL-SCREEN ACEONLINE MOUSE CURSOR + HIT CONFIRM!
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController()))
	{
		const FVector2D CursorNorm = AcePC->GetVirtualCursor();
		const float CurX = CX + CursorNorm.X * (ScreenW * 0.48f);
		const float CurY = CY - CursorNorm.Y * (ScreenH * 0.48f);

		// Subtle vector tether from nose center to free cursor
		DrawLine(CX, CY, CurX, CurY, FLinearColor(0.35f, 0.95f, 0.65f, 0.20f), 1.0f);

		// Iconic AceOnline aim reticle at cursor position (bright red when enemy locked!)
		const FLinearColor CurCol = bHasLock ? FLinearColor(1.f, 0.22f, 0.18f, 0.98f) : FLinearColor(0.25f, 1.f, 0.55f, 0.95f);
		const float R = bHasLock ? 15.f : 12.f;
		DrawLine(CurX - R - 6.f, CurY, CurX - 4.f, CurY, CurCol, 1.8f);
		DrawLine(CurX + 4.f, CurY, CurX + R + 6.f, CurY, CurCol, 1.8f);
		DrawLine(CurX, CurY - R - 6.f, CurX, CurY - 4.f, CurCol, 1.8f);
		DrawLine(CurX, CurY + 4.f, CurX, CurY + R + 6.f, CurCol, 1.8f);
		DrawArc(CurX, CurY, R, 0.f, 360.f, 16, CurCol, 1.2f);

		// Hit confirm diagonal X flash at cursor!
		if (AcePC->IsHitConfirmActive())
		{
			const FLinearColor HitCol(1.f, 0.92f, 0.25f, 1.f);
			DrawLine(CurX - 18.f, CurY - 18.f, CurX - 7.f, CurY - 7.f, HitCol, 2.4f);
			DrawLine(CurX + 7.f,  CurY - 7.f,  CurX + 18.f, CurY - 18.f, HitCol, 2.4f);
			DrawLine(CurX - 18.f, CurY + 18.f, CurX - 7.f, CurY + 7.f, HitCol, 2.4f);
			DrawLine(CurX + 7.f,  CurY + 7.f,  CurX + 18.f, CurY + 18.f, HitCol, 2.4f);
		}
	}
}

void AAceHUD::DrawTopLeftPilotFrame(AGearPawn* Gear)
{
	const float X = 20.f;
	const float Y = 16.f;
	const float PanelW = 315.f;
	const float PanelH = 112.f;

	DrawRect(FLinearColor(0.03f, 0.06f, 0.11f, 0.82f), X, Y, PanelW, PanelH);
	DrawLine(X, Y, X + PanelW, Y, AceGearPresets::GetFactionColor(Gear->GetFaction()), 2.0f);

	const FAceProgressionState& Prog = Gear->GetProgression();
	const FString FactionStr = (Gear->GetFaction() == EFactionType::BCU) ? TEXT("BCU")
		: (Gear->GetFaction() == EFactionType::ANI ? TEXT("ANI") : TEXT("NEUTRAL"));
	const FString GearName = AceGearPresets::GetGearShortName(Gear->GetGearType());
	FString Flags;
	if (Gear->IsInSiegeMode()) Flags += TEXT(" [SIEGE]");
	if (Gear->IsFrenzyActive()) Flags += TEXT(" [FRENZY]");

	DrawText(
		FString::Printf(TEXT("[%s] Lv.%d %s%s"), *FactionStr, Prog.Level, *GearName, *Flags),
		FLinearColor(0.95f, 0.98f, 1.f, 1.f),
		X + 10.f, Y + 6.f, nullptr, 1.0f
	);

	auto DrawVitalBar = [&](float RowY, float Ratio, const FLinearColor& Fill, const FString& Label)
	{
		const float BW = 185.f;
		const float BH = 13.f;
		DrawRect(FLinearColor(0.06f, 0.09f, 0.14f, 0.9f), X + 10.f, RowY, BW, BH);
		DrawRect(Fill, X + 12.f, RowY + 2.f, (BW - 4.f) * FMath::Clamp(Ratio, 0.f, 1.f), BH - 4.f);
		DrawText(Label, FLinearColor::White, X + BW + 18.f, RowY - 1.f, nullptr, 0.85f);
	};

	// Authentic AceOnline Top-Left bars: Energy (Green), Shield (Blue), SP (Purple)
	DrawVitalBar(Y + 28.f, Gear->GetEnergyRatio(), FLinearColor(0.22f, 0.92f, 0.35f, 0.95f), FString::Printf(TEXT("ENG %.0f/%.0f"), Gear->GetCurrentEnergy(), Gear->GetEffectiveMaxEnergy()));
	DrawVitalBar(Y + 46.f, Gear->GetShieldRatio(), FLinearColor(0.18f, 0.68f, 1.0f, 0.95f),  FString::Printf(TEXT("SHD %.0f/%.0f"), Gear->GetCurrentShield(), Gear->GetEffectiveMaxShield()));
	DrawVitalBar(Y + 64.f, Gear->GetSPRatio(),     FLinearColor(0.76f, 0.35f, 1.0f, 0.95f),  FString::Printf(TEXT("SP  %.0f/%.0f"), Gear->GetCurrentSP(), Gear->GetEffectiveMaxSP()));

	DrawText(
		FString::Printf(TEXT("SPI: %d   |   K/D: %d/%d   |   %s"), Prog.SPI, Prog.Kills, Prog.Deaths, *AceEquipmentHelpers::GetFormationName(Gear->GetActiveFormation())),
		FLinearColor(1.f, 0.88f, 0.3f, 0.95f),
		X + 10.f, Y + 86.f, nullptr, 0.86f
	);

	float ExtraY = Y + PanelH + 6.f;
	if (Gear->IsInSafeZone())
	{
		DrawText(TEXT("SAFE ZONE — DAMAGE IMMUNE"), FLinearColor(0.3f, 1.f, 0.65f, 1.f), X + 4.f, ExtraY, nullptr, 0.92f);
		ExtraY += 18.f;
	}
	if (Prog.UnspentStatPoints > 0)
	{
		DrawText(FString::Printf(TEXT("[K] %d UNSPENT STAT POINTS!"), Prog.UnspentStatPoints), FLinearColor(0.4f, 1.f, 0.45f, 1.f), X + 4.f, ExtraY, nullptr, 0.92f);
	}
}

void AAceHUD::DrawMothershipBossBars(float ScreenW)
{
	AAceGameState* GS = GetWorld() ? GetWorld()->GetGameState<AAceGameState>() : nullptr;
	if (!GS) return;

	const float CenterX = ScreenW * 0.5f;
	const FString ScoreStr = FString::Printf(TEXT("NATION WAR   |   BCU: %d   vs   ANI: %d"), GS->BCUScore, GS->ANIScore);
	DrawText(ScoreStr, FLinearColor::White, CenterX - 135.f, 10.f, nullptr, 1.08f);

	auto DrawShipBar = [&](AAceMothership* Ship, float X, const FString& Title, const FLinearColor& Accent)
	{
		const float W = 200.f;
		const float Y = 32.f;
		DrawRect(FLinearColor(0.04f, 0.06f, 0.09f, 0.78f), X, Y, W, 32.f);

		if (IsValid(Ship) && !Ship->IsDestroyed())
		{
			DrawText(Title, Accent, X + 6.f, Y + 2.f, nullptr, 0.82f);
			DrawRect(FLinearColor(0.2f, 0.7f, 1.f, 0.95f), X + 6.f, Y + 16.f, (W - 12.f) * Ship->GetShieldRatio(), 5.f);
			DrawRect(Accent, X + 6.f, Y + 23.f, (W - 12.f) * Ship->GetEnergyRatio(), 5.f);
		}
		else
		{
			DrawText(Title + TEXT(" — DESTROYED"), FLinearColor(0.6f, 0.6f, 0.6f, 0.9f), X + 6.f, Y + 9.f, nullptr, 0.82f);
		}
	};

	DrawShipBar(GS->BCUMothership, CenterX - 215.f, TEXT("BCU MOTHERSHIP"), FLinearColor(0.25f, 0.7f, 1.f, 1.f));
	DrawShipBar(GS->ANIMothership, CenterX + 15.f,  TEXT("ANI MOTHERSHIP"), FLinearColor(1.f, 0.35f, 0.25f, 1.f));

	if (!GS->bMothershipWarActive && GS->LastWinningFaction != EFactionType::Neutral)
	{
		const FString Winner = (GS->LastWinningFaction == EFactionType::BCU) ? TEXT("BCU") : TEXT("ANI");
		DrawText(
			FString::Printf(TEXT("%s NATION WAR VICTORY! Press [M] for New War"), *Winner),
			FLinearColor(1.f, 0.88f, 0.2f, 1.f),
			CenterX - 180.f, 68.f, nullptr, 1.0f
		);
	}
}

void AAceHUD::DrawBottomQuickbarAndXP(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	const FAceProgressionState& Prog = Gear->GetProgression();
	const FAceLoadoutState Loadout = Gear->GetEquipmentComponent() ? Gear->GetEquipmentComponent()->GetLoadout() : FAceLoadoutState();

	// Classic AceOnline Bottom-Center Skill & Kit Quickbar
	const float BarW = 790.f;
	const float BarH = 44.f;
	const float StartX = (ScreenW - BarW) * 0.5f;
	const float StartY = ScreenH - BarH - 18.f;

	DrawRect(FLinearColor(0.03f, 0.05f, 0.09f, 0.84f), StartX, StartY, BarW, BarH);
	DrawLine(StartX, StartY, StartX + BarW, StartY, FLinearColor(0.25f, 0.65f, 0.9f, 0.65f), 1.5f);

	FString Skill1Label = TEXT("AIR BOMB");
	switch (Gear->GetGearType())
	{
	case EGearType::IGear: Skill1Label = TEXT("FRENZY"); break;
	case EGearType::AGear: Skill1Label = TEXT("SIEGE"); break;
	case EGearType::MGear: Skill1Label = TEXT("REPAIR+"); break;
	default: break;
	}

	const TArray<FString> Slots = {
		FString::Printf(TEXT("[F1] %s"), *Skill1Label),
		TEXT("[F2] BOOST"),
		TEXT("[F3] SHD+"),
		FString::Printf(TEXT("[Z] SHD:%d"), Loadout.ShieldKits),
		FString::Printf(TEXT("[X] ENG:%d"), Loadout.EnergyKits),
		FString::Printf(TEXT("[V] SP:%d"),  Loadout.SPKits),
		TEXT("[G] FORM"),
		TEXT("[H] HANGAR"),
		TEXT("[K] STATS"),
		TEXT("[Tab] LOCK")
	};

	const float SlotW = BarW / Slots.Num();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const float SX = StartX + i * SlotW;
		if (i > 0) DrawLine(SX, StartY + 4.f, SX, StartY + BarH - 4.f, FLinearColor(0.2f, 0.35f, 0.5f, 0.45f), 1.f);
		DrawText(Slots[i], FLinearColor(0.88f, 0.96f, 1.f, 0.95f), SX + 5.f, StartY + 14.f, nullptr, 0.80f);
	}

	// Quick controls reminder above bottom bar
	DrawText(
		TEXT("[1-4] B/I/A/M-Gear  |  [W/S] Speed  |  [A/D] Bank (x2 Roll)  |  [Space] Boost  |  [LMB] Auto-Track Laser  |  [RMB] Bawoo Missiles  |  [F4] Perf  |  [P/+F9] Bots"),
		FLinearColor(0.75f, 0.88f, 0.98f, 0.82f),
		StartX - 35.f, StartY - 18.f, nullptr, 0.82f
	);

	// Full-width AceOnline gold XP strip along the very bottom edge
	const float XPRatio = Prog.XPToNextLevel > 0 ? FMath::Clamp(static_cast<float>(Prog.CurrentXP) / Prog.XPToNextLevel, 0.f, 1.f) : 0.f;
	DrawRect(FLinearColor(0.05f, 0.06f, 0.09f, 0.92f), 0.f, ScreenH - 12.f, ScreenW, 12.f);
	DrawRect(FLinearColor(0.95f, 0.78f, 0.15f, 0.95f), 0.f, ScreenH - 10.f, ScreenW * XPRatio, 8.f);
	DrawText(
		FString::Printf(TEXT("EXP %.1f%% (%d / %d)"), XPRatio * 100.f, Prog.CurrentXP, Prog.XPToNextLevel),
		FLinearColor::White,
		ScreenW * 0.5f - 65.f, ScreenH - 13.f, nullptr, 0.75f
	);
}

void AAceHUD::DrawFloatingDamages()
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	if (!AcePC) return;

	for (const FAceFloatingDamage& Dmg : AcePC->GetFloatingDamages())
	{
		const FVector ScreenPos = Project(Dmg.WorldLocation);
		if (ScreenPos.Z <= 0.f) continue;

		const float Alpha = FMath::Clamp(Dmg.TimeRemaining / FMath::Max(0.1f, Dmg.MaxDuration), 0.f, 1.f);
		FLinearColor Col = Dmg.Color;
		Col.A = Alpha;

		// Subtle black drop shadow + bright AceOnline combat number
		DrawText(Dmg.Text, FLinearColor(0.f, 0.f, 0.f, Alpha * 0.85f), ScreenPos.X - 18.f + 1.5f, ScreenPos.Y + 1.5f, nullptr, Dmg.Scale);
		DrawText(Dmg.Text, Col, ScreenPos.X - 18.f, ScreenPos.Y, nullptr, Dmg.Scale);
	}
}

void AAceHUD::DrawStatPanel(AGearPawn* Gear)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	if (!AcePC || !AcePC->IsStatPanelVisible()) return;

	const FAceProgressionState& Prog = Gear->GetProgression();
	const float X = 20.f;
	const float Y = 165.f;
	const float W = 325.f;
	const float H = 215.f;

	DrawRect(FLinearColor(0.03f, 0.06f, 0.1f, 0.88f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(0.25f, 0.8f, 1.f, 0.85f), 1.5f);

	DrawText(FString::Printf(TEXT("GEAR STATS (Lv.%d)  —  Free Pts: %d"), Prog.Level, Prog.UnspentStatPoints), FLinearColor(0.35f, 0.95f, 1.f, 1.f), X + 10.f, Y + 8.f, nullptr, 1.0f);

	const float RowY = Y + 34.f;
	const float Step = 24.f;
	const FLinearColor StatColor(0.92f, 0.96f, 1.f, 0.95f);

	DrawText(FString::Printf(TEXT("[5] ATTACK : %3d  (+%.0f%% Weapon Dmg)"),  Prog.Attack,  (Prog.GetAttackMultiplier() - 1.f) * 100.f), StatColor, X + 12.f, RowY + Step * 0, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[6] DEFENSE: %3d  (-%.0f%% Dmg Taken)"),   Prog.Defense, Prog.GetDefenseMitigation() * 100.f),          StatColor, X + 12.f, RowY + Step * 1, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[7] FUEL   : %3d  (+%.0f Max Boost)"),     Prog.Fuel,    Prog.GetBoostBonus()),                         StatColor, X + 12.f, RowY + Step * 2, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[8] SPIRIT : %3d  (+%.0f Max SP)"),        Prog.Spirit,  Prog.GetSPBonus()),                            StatColor, X + 12.f, RowY + Step * 3, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[9] AGILITY: %3d  (%.0f%% Evade Chance)"), Prog.Agility, Prog.GetEvasionChance() * 100.f),              StatColor, X + 12.f, RowY + Step * 4, nullptr, 0.92f);
	DrawText(FString::Printf(TEXT("[0] SHIELD : %3d  (+%.0f Max Shield)"),    Prog.Shield,  Prog.GetShieldBonus()),                        StatColor, X + 12.f, RowY + Step * 5, nullptr, 0.92f);
	DrawText(TEXT("Press [5]-[0] to invest points  |  [K] Close"), FLinearColor(0.75f, 0.85f, 0.95f, 0.85f), X + 12.f, Y + H - 24.f, nullptr, 0.85f);
}

void AAceHUD::DrawHangarPanel(AGearPawn* Gear)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	UGearEquipmentComponent* Equip = Gear->GetEquipmentComponent();
	if (!AcePC || !AcePC->IsHangarPanelVisible() || !Equip) return;

	const FAceLoadoutState& L = Equip->GetLoadout();
	const FAceProgressionState& Prog = Gear->GetProgression();

	const float X = 20.f;
	const float Y = 165.f;
	const float W = 460.f;
	const float H = 248.f;

	DrawRect(FLinearColor(0.04f, 0.05f, 0.1f, 0.90f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(1.f, 0.72f, 0.2f, 0.9f), 1.5f);

	DrawText(FString::Printf(TEXT("HANGAR FACTORY & ENCHANT (+15)  |  SPI: %d  |  Protect Cards: %d"), Prog.SPI, L.ProtectCards), FLinearColor(1.f, 0.82f, 0.25f, 1.f), X + 10.f, Y + 8.f, nullptr, 0.95f);

	const FString StdTitle = AceEquipmentHelpers::FormatWeaponTitle(TEXT("Vulcan"), L.StandardEnchant, L.StandardPrefix, L.StandardSuffix);
	const FString AdvTitle = AceEquipmentHelpers::FormatWeaponTitle(TEXT("Bawoo"),  L.AdvancedEnchant, L.AdvancedPrefix, L.AdvancedSuffix);
	const FString ArmTitle = FString::Printf(TEXT("Binder Armor +%d (+%.0f SHD / +%.0f ENG)"), L.ArmorEnchant, L.GetArmorBonusShield(), L.GetArmorBonusEnergy());

	const float RowY = Y + 36.f;
	const float Step = 32.f;

	DrawText(FString::Printf(TEXT("[F5] STD: %s  (Next: %d SPI | %.0f%%)"), *StdTitle, AceEquipmentHelpers::GetEnchantSPICost(L.StandardEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.StandardEnchant) * 100.f), FLinearColor(0.55f, 0.95f, 1.f, 1.f), X + 12.f, RowY + Step * 0, nullptr, 0.88f);
	DrawText(FString::Printf(TEXT("[F6] ADV: %s  (Next: %d SPI | %.0f%%)"), *AdvTitle, AceEquipmentHelpers::GetEnchantSPICost(L.AdvancedEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.AdvancedEnchant) * 100.f), FLinearColor(1.f, 0.65f, 0.35f, 1.f), X + 12.f, RowY + Step * 1, nullptr, 0.88f);
	DrawText(FString::Printf(TEXT("[F7] ARM: %s  (Next: %d SPI | %.0f%%)"), *ArmTitle, AceEquipmentHelpers::GetEnchantSPICost(L.ArmorEnchant), AceEquipmentHelpers::GetEnchantSuccessChance(L.ArmorEnchant) * 100.f), FLinearColor(0.45f, 1.f, 0.65f, 1.f), X + 12.f, RowY + Step * 2, nullptr, 0.88f);
	DrawText(TEXT("[F8] GAMBLE CARD (300 SPI): Reroll Prefix & Suffix (Hyper / Vanguard / of Salvo / of Cooling)"), FLinearColor(0.88f, 0.55f, 1.f, 1.f), X + 12.f, RowY + Step * 3, nullptr, 0.86f);
	DrawText(TEXT("[B]  SUPPLY BUNDLE (600 SPI): +5 Shield/Energy/SP Kits & +1 Enchant Protect Card"), FLinearColor(0.35f, 0.95f, 0.95f, 1.f), X + 12.f, RowY + Step * 4, nullptr, 0.86f);
	DrawText(TEXT("Safe up to +5. Above +5 failure drops to +5 unless a Protect Card is held!  |  [H] Close"), FLinearColor(0.85f, 0.85f, 0.85f, 0.85f), X + 12.f, Y + H - 26.f, nullptr, 0.82f);
}

void AAceHUD::DrawTelemetryPanel(float ScreenW)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	UWorld* World = GetWorld();
	if (!AcePC || !AcePC->IsTelemetryPanelVisible() || !World) return;

	int32 TotalGears = 0, AliveGears = 0;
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

	const float W = 285.f, H = 148.f;
	const float X = ScreenW - W - 20.f;
	const float Y = 225.f;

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
	if (!AcePC) return;

	const TArray<FAceHudNotice>& Notices = AcePC->GetHudNotices();
	float Y = AcePC->IsTelemetryPanelVisible() ? 390.f : 230.f;
	for (const FAceHudNotice& Notice : Notices)
	{
		const float Alpha = FMath::Clamp(Notice.TimeRemaining, 0.f, 1.f);
		FLinearColor Col = Notice.Color;
		Col.A = Alpha;
		DrawText(Notice.Text, Col, ScreenW - 460.f, Y, nullptr, 0.90f);
		Y += 20.f;
	}
}

void AAceHUD::DrawLockOnAndWorldMarkers(AGearPawn* Gear)
{
	UWorld* World = GetWorld();
	UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>();
	AActor* LockedTarget = WeaponComp ? WeaponComp->GetLockedTarget() : nullptr;

	auto DrawDiamondBracket = [&](float SX, float SY, float R, const FLinearColor& Col, float Thick)
	{
		DrawLine(SX, SY - R, SX + R, SY, Col, Thick);
		DrawLine(SX + R, SY, SX, SY + R, Col, Thick);
		DrawLine(SX, SY + R, SX - R, SY, Col, Thick);
		DrawLine(SX - R, SY, SX, SY - R, Col, Thick);
	};

	if (World)
	{
		// 1. Gears (Allies & Enemies)
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Other = *It;
			if (!IsValid(Other) || Other == Gear || Other->IsDead()) continue;

			const FVector ScreenPos = Project(Other->GetActorLocation());
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
			const bool bIsLocked = (Other == LockedTarget);
			const FLinearColor Color = bIsAlly ? FLinearColor(0.2f, 0.78f, 1.0f, 0.78f) : FLinearColor(1.0f, 0.25f, 0.2f, 0.92f);

			if (bIsLocked) DrawDiamondBracket(ScreenPos.X, ScreenPos.Y, 26.f, Color, 2.4f);
			else           DrawDiamondBracket(ScreenPos.X, ScreenPos.Y, 12.f, Color, 1.2f);

			const float DistM = FVector::Dist(Gear->GetActorLocation(), Other->GetActorLocation()) * 0.01f;
			if (bIsLocked || DistM < 340.f)
			{
				// Mini AceOnline HP/Shield bar right over enemy Gear
				if (!bIsAlly)
				{
					DrawRect(FLinearColor(0.05f, 0.05f, 0.08f, 0.75f), ScreenPos.X - 24.f, ScreenPos.Y - 34.f, 48.f, 9.f);
					DrawRect(FLinearColor(0.2f, 0.7f, 1.f, 0.95f), ScreenPos.X - 23.f, ScreenPos.Y - 33.f, 46.f * Other->GetShieldRatio(), 3.f);
					DrawRect(FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), ScreenPos.X - 23.f, ScreenPos.Y - 29.f, 46.f * Other->GetEnergyRatio(), 3.f);
				}
				DrawText(FString::Printf(TEXT("%s %.0fm"), *AceGearPresets::GetGearShortName(Other->GetGearType()), DistM), Color, ScreenPos.X - 28.f, ScreenPos.Y + (bIsLocked ? 28.f : 14.f), nullptr, 0.84f);
			}
		}

		// 2. PvE Grind Mobs & Sector Mini-Boss
		for (TActorIterator<AAcePvEMob> It(World); It; ++It)
		{
			AAcePvEMob* Mob = *It;
			if (!IsValid(Mob) || Mob->IsDead()) continue;

			const FVector ScreenPos = Project(Mob->GetActorLocation());
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsLocked = (Mob == LockedTarget);
			const FLinearColor Col = Mob->IsBoss() ? FLinearColor(1.f, 0.32f, 0.95f, 0.98f) : FLinearColor(1.f, 0.85f, 0.18f, 0.92f);
			DrawDiamondBracket(ScreenPos.X, ScreenPos.Y, bIsLocked ? 26.f : (Mob->IsBoss() ? 20.f : 13.f), Col, bIsLocked ? 2.4f : 1.4f);

			const float DistM = FVector::Dist(Gear->GetActorLocation(), Mob->GetActorLocation()) * 0.01f;
			if (bIsLocked || Mob->IsBoss() || DistM < 320.f)
			{
				DrawRect(FLinearColor(0.05f, 0.05f, 0.08f, 0.78f), ScreenPos.X - 28.f, ScreenPos.Y - 34.f, 56.f, 6.f);
				DrawRect(Col, ScreenPos.X - 27.f, ScreenPos.Y - 33.f, 54.f * Mob->GetHealthRatio(), 4.f);
				DrawText(FString::Printf(TEXT("Lv.%d %s %.0fm"), Mob->GetMobLevel(), *Mob->GetMobName(), DistM), Col, ScreenPos.X - 48.f, ScreenPos.Y + 20.f, nullptr, 0.84f);
			}
		}

		// 3. Strategic Point Towers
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

		// 4. Motherships
		for (TActorIterator<AAceMothership> It(World); It; ++It)
		{
			AAceMothership* Ship = *It;
			if (!IsValid(Ship) || Ship->IsDestroyed()) continue;

			const FVector ScreenPos = Project(Ship->GetActorLocation());
			if (ScreenPos.Z <= 0.f) continue;

			const bool bIsAlly = (Ship->GetFaction() == Gear->GetFaction());
			const FLinearColor Color = bIsAlly ? FLinearColor(0.25f, 0.8f, 1.f, 0.9f) : FLinearColor(1.f, 0.25f, 0.2f, 0.95f);
			DrawDiamondBracket(ScreenPos.X, ScreenPos.Y, (Ship == LockedTarget) ? 36.f : 22.f, Color, 2.2f);
			const float DistM = FVector::Dist(Gear->GetActorLocation(), Ship->GetActorLocation()) * 0.01f;
			DrawText(FString::Printf(TEXT("[MOTHERSHIP] %.0fm"), DistM), Color, ScreenPos.X - 48.f, ScreenPos.Y + 26.f, nullptr, 0.9f);
		}

		// 5. Friendly Safe Base Pad
		for (TActorIterator<AAceLandingPad> It(World); It; ++It)
		{
			AAceLandingPad* Pad = *It;
			if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction()) continue;

			const FVector ScreenPos = Project(Pad->GetActorLocation() + FVector(0.f, 0.f, 300.f));
			if (ScreenPos.Z > 0.f)
			{
				const float DistM = FVector::Dist(Gear->GetActorLocation(), Pad->GetActorLocation()) * 0.01f;
				DrawText(FString::Printf(TEXT("[SAFE BASE] %.0fm"), DistM), FLinearColor(0.3f, 1.f, 0.6f, 0.92f), ScreenPos.X - 45.f, ScreenPos.Y, nullptr, 0.88f);
			}
		}

		// 6. Warp Gates
		for (TActorIterator<AAceWarpGate> It(World); It; ++It)
		{
			AAceWarpGate* Gate = *It;
			if (!IsValid(Gate)) continue;

			const FVector ScreenPos = Project(Gate->GetActorLocation() + FVector(0.f, 0.f, 450.f));
			if (ScreenPos.Z > 0.f)
			{
				const float DistM = FVector::Dist(Gear->GetActorLocation(), Gate->GetActorLocation()) * 0.01f;
				DrawText(FString::Printf(TEXT("[%s] %.0fm"), *Gate->GetGateLabel(), DistM), FLinearColor(0.75f, 0.45f, 1.f, 0.95f), ScreenPos.X - 58.f, ScreenPos.Y, nullptr, 0.88f);
			}
		}
	}

	if (!IsValid(LockedTarget)) return;

	// Top-center Target Info Frame
	const float FrameX = Canvas->ClipX * 0.5f - 125.f;
	const float FrameY = 74.f;
	FString TargetTitle = TEXT("LOCK");
	float TargetShieldRatio = 0.f, TargetEnergyRatio = 0.f;

	if (AGearPawn* LockedGear = Cast<AGearPawn>(LockedTarget))
	{
		TargetTitle = FString::Printf(TEXT("TARGET: %s (Lv.%d)"), *AceGearPresets::GetGearShortName(LockedGear->GetGearType()), LockedGear->GetProgression().Level);
		TargetShieldRatio = LockedGear->GetShieldRatio();
		TargetEnergyRatio = LockedGear->GetEnergyRatio();
	}
	else if (AAcePvEMob* LockedMob = Cast<AAcePvEMob>(LockedTarget))
	{
		TargetTitle = FString::Printf(TEXT("TARGET: Lv.%d %s"), LockedMob->GetMobLevel(), *LockedMob->GetMobName());
		TargetShieldRatio = 0.f;
		TargetEnergyRatio = LockedMob->GetHealthRatio();
	}
	else if (AAceMothership* LockedShip = Cast<AAceMothership>(LockedTarget))
	{
		TargetTitle = TEXT("TARGET: ENEMY MOTHERSHIP");
		TargetShieldRatio = LockedShip->GetShieldRatio();
		TargetEnergyRatio = LockedShip->GetEnergyRatio();
	}
	else if (AAceStrategicPoint* LockedTower = Cast<AAceStrategicPoint>(LockedTarget))
	{
		TargetTitle = FString::Printf(TEXT("TARGET: %s"), *LockedTower->GetPointName());
		TargetShieldRatio = 0.f;
		TargetEnergyRatio = LockedTower->GetHealthRatio();
	}

	DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.84f), FrameX, FrameY, 250.f, 42.f);
	DrawText(TargetTitle, FLinearColor(1.f, 0.35f, 0.3f, 1.f), FrameX + 8.f, FrameY + 4.f, nullptr, 0.90f);
	DrawRect(FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FrameX + 8.f, FrameY + 21.f, 234.f * TargetShieldRatio, 5.f);
	DrawRect(FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FrameX + 8.f, FrameY + 29.f, 234.f * TargetEnergyRatio, 6.f);
}

void AAceHUD::DrawCircularRadar(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	UWorld* World = GetWorld();
	if (!World) return;

	const float RadarRadius = 84.f;
	const float CX = ScreenW - RadarRadius - 22.f;
	const float CY = RadarRadius + 20.f;
	const float RadarRangeCm = 48000.f;

	// True Circular AceOnline Radar rings + FOV cone
	DrawArc(CX, CY, RadarRadius,       0.f, 360.f, 36, FLinearColor(0.25f, 0.78f, 1.f, 0.75f), 2.0f);
	DrawArc(CX, CY, RadarRadius * 0.5f, 0.f, 360.f, 24, FLinearColor(0.2f, 0.55f, 0.75f, 0.35f), 1.0f);
	DrawLine(CX - RadarRadius, CY, CX + RadarRadius, CY, FLinearColor(0.2f, 0.48f, 0.65f, 0.3f), 1.f);
	DrawLine(CX, CY - RadarRadius, CX, CY + RadarRadius, FLinearColor(0.2f, 0.48f, 0.65f, 0.3f), 1.f);
	DrawLine(CX, CY, CX - RadarRadius * 0.45f, CY - RadarRadius * 0.88f, FLinearColor(0.3f, 0.95f, 0.6f, 0.35f), 1.f);
	DrawLine(CX, CY, CX + RadarRadius * 0.45f, CY - RadarRadius * 0.88f, FLinearColor(0.3f, 0.95f, 0.6f, 0.35f), 1.f);

	// Self center chevron
	DrawRect(FLinearColor::White, CX - 3.f, CY - 3.f, 6.f, 6.f);

	const FVector MyLoc = Gear->GetActorLocation();
	const FRotator MyYawRot(0.f, Gear->GetActorRotation().Yaw, 0.f);

	auto ProjectCircle = [&](const FVector& WorldPos, float& OutX, float& OutY, float& OutDZ)
	{
		const FVector DeltaWorld = WorldPos - MyLoc;
		const FVector LocalDelta = MyYawRot.UnrotateVector(DeltaWorld);
		FVector2D Norm(LocalDelta.Y / RadarRangeCm, -LocalDelta.X / RadarRangeCm);
		const float Len = Norm.Size();
		if (Len > 0.94f) Norm = (Norm / Len) * 0.94f;
		OutX = CX + Norm.X * RadarRadius;
		OutY = CY + Norm.Y * RadarRadius;
		OutDZ = DeltaWorld.Z;
	};

	// 1. Gears
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Other = *It;
		if (!IsValid(Other) || Other == Gear || Other->IsDead()) continue;
		float RX, RY, DZ;
		ProjectCircle(Other->GetActorLocation(), RX, RY, DZ);
		const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
		const FLinearColor Col = bIsAlly ? FLinearColor(0.25f, 0.72f, 1.f, 1.f) : FLinearColor(1.f, 0.25f, 0.22f, 1.f);
		if (DZ > 450.f)       DrawText(TEXT("^"), Col, RX - 4.f, RY - 8.f, nullptr, 0.85f);
		else if (DZ < -450.f) DrawText(TEXT("v"), Col, RX - 4.f, RY - 8.f, nullptr, 0.85f);
		else                  DrawRect(Col, RX - 2.5f, RY - 2.5f, 5.f, 5.f);
	}

	// 2. PvE Mobs (Yellow) & Mini-Boss (Magenta 'B')
	for (TActorIterator<AAcePvEMob> It(World); It; ++It)
	{
		AAcePvEMob* Mob = *It;
		if (!IsValid(Mob) || Mob->IsDead()) continue;
		float RX, RY, DZ;
		ProjectCircle(Mob->GetActorLocation(), RX, RY, DZ);
		if (Mob->IsBoss()) DrawText(TEXT("B"), FLinearColor(1.f, 0.35f, 0.95f, 1.f), RX - 4.f, RY - 8.f, nullptr, 0.95f);
		else               DrawRect(FLinearColor(1.f, 0.88f, 0.15f, 1.f), RX - 2.5f, RY - 2.5f, 5.f, 5.f);
	}

	// 3. Strategic Points ('S')
	for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
	{
		AAceStrategicPoint* Tower = *It;
		if (!IsValid(Tower) || Tower->IsDestroyed()) continue;
		float RX, RY, DZ;
		ProjectCircle(Tower->GetActorLocation(), RX, RY, DZ);
		const FLinearColor Col = (Tower->GetFaction() == Gear->GetFaction()) ? FLinearColor(0.3f, 0.85f, 1.f, 1.f) : FLinearColor(1.f, 0.65f, 0.15f, 1.f);
		DrawText(TEXT("S"), Col, RX - 4.f, RY - 8.f, nullptr, 0.92f);
	}

	// 4. Motherships ('M')
	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* Ship = *It;
		if (!IsValid(Ship) || Ship->IsDestroyed()) continue;
		float RX, RY, DZ;
		ProjectCircle(Ship->GetActorLocation(), RX, RY, DZ);
		const FLinearColor Col = (Ship->GetFaction() == Gear->GetFaction()) ? FLinearColor(0.3f, 0.85f, 1.f, 1.f) : FLinearColor(1.f, 0.2f, 0.2f, 1.f);
		DrawText(TEXT("M"), Col, RX - 5.f, RY - 8.f, nullptr, 1.0f);
	}

	// 5. Safe Base ('H') & Warp Gates ('W')
	for (TActorIterator<AAceLandingPad> It(World); It; ++It)
	{
		AAceLandingPad* Pad = *It;
		if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction()) continue;
		float RX, RY, DZ;
		ProjectCircle(Pad->GetActorLocation(), RX, RY, DZ);
		DrawText(TEXT("H"), FLinearColor(0.3f, 1.f, 0.55f, 1.f), RX - 4.f, RY - 8.f, nullptr, 0.95f);
	}
	for (TActorIterator<AAceWarpGate> It(World); It; ++It)
	{
		AAceWarpGate* Gate = *It;
		if (!IsValid(Gate)) continue;
		float RX, RY, DZ;
		ProjectCircle(Gate->GetActorLocation(), RX, RY, DZ);
		DrawText(TEXT("W"), FLinearColor(0.75f, 0.45f, 1.f, 1.f), RX - 5.f, RY - 8.f, nullptr, 0.92f);
	}

	// Zone Header below Circular Radar
	const FString ZoneLabel = Gear->IsInSafeZone() ? TEXT("SAFE BASE: BARK CITY") : TEXT("COMBAT SECTOR: TYLENT / WAR");
	DrawText(ZoneLabel, FLinearColor(0.65f, 0.92f, 1.f, 0.95f), CX - RadarRadius, CY + RadarRadius + 8.f, nullptr, 0.85f);
}
