#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
#include "World/AceMothership.h"
#include "World/AceLandingPad.h"
#include "Core/AcePlayerController.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Combat/GearWeaponComponent.h"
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

	// Virtual AceOnline steering cursor inside the ring
	if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController()))
	{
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

	// BCU & ANI Mothership Boss Bars side-by-side at top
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
	const float BaseY = ScreenH - 196.f;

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
	DrawBar(BaseX, BaseY + 19.f, BarW, EnergyRatio, FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FString::Printf(TEXT("ENERGY %.0f"), Gear->GetCurrentEnergy()));
	DrawBar(BaseX, BaseY + 38.f, BarW, SPRatio,     FLinearColor(0.75f, 0.35f, 1.0f, 0.95f), FString::Printf(TEXT("SP     %.0f/%.0f"), Gear->GetCurrentSP(), Gear->GetEffectiveMaxSP()));
	DrawBar(BaseX, BaseY + 57.f, BarW, BoostRatio,  FLinearColor(1.0f, 0.65f, 0.15f, 0.95f), FString::Printf(TEXT("BOOST  %.0f%%"), BoostRatio * 100.f));
	DrawBar(BaseX, BaseY + 76.f, BarW, XPRatio,     FLinearColor(0.95f, 0.85f, 0.2f, 0.95f), FString::Printf(TEXT("LV.%d  XP %d/%d"), Prog.Level, Prog.CurrentXP, Prog.XPToNextLevel));

	// Weapon heat, missile reload, and SPI currency on bottom-right
	const float RightX = ScreenW - 315.f;
	const FLinearColor HeatColor = bOverheated ? FLinearColor(1.f, 0.15f, 0.15f, 1.f) : FLinearColor(1.f, 0.85f, 0.2f, 0.95f);
	DrawBar(RightX, BaseY + 38.f, 175.f, HeatRatio, HeatColor, bOverheated ? TEXT("OVERHEAT!") : TEXT("STD HEAT"));
	DrawBar(RightX, BaseY + 57.f, 175.f, MissileReady, FLinearColor(0.2f, 0.9f, 0.9f, 0.95f), TEXT("MISSILE"));

	DrawText(
		FString::Printf(TEXT("SPI: %d   |   K/D: %d/%d"), Prog.SPI, Prog.Kills, Prog.Deaths),
		FLinearColor(1.f, 0.9f, 0.35f, 0.95f),
		RightX,
		BaseY + 78.f,
		nullptr,
		1.0f
	);

	if (Prog.UnspentStatPoints > 0)
	{
		DrawText(
			FString::Printf(TEXT("[K] %d UNSPENT STAT POINTS!"), Prog.UnspentStatPoints),
			FLinearColor(0.35f, 1.f, 0.5f, 1.f),
			RightX,
			BaseY + 98.f,
			nullptr,
			1.0f
		);
	}

	const FString FactionStr = (Gear->GetFaction() == EFactionType::BCU) ? TEXT("BCU")
		: (Gear->GetFaction() == EFactionType::ANI ? TEXT("ANI") : TEXT("NEUTRAL"));
	const FString GearName = AceGearPresets::GetGearShortName(Gear->GetGearType());
	FString StatusFlags;
	if (Gear->IsInSiegeMode()) StatusFlags += TEXT(" [SIEGE]");
	if (Gear->IsFrenzyActive()) StatusFlags += TEXT(" [FRENZY]");
	if (Gear->IsLanded()) StatusFlags += TEXT(" [LANDED]");

	DrawText(
		FString::Printf(TEXT("[%s] %s%s  |  SPEED: %.0f km/h"), *FactionStr, *GearName, *StatusFlags, SpeedKmh),
		FLinearColor(0.95f, 0.98f, 1.0f, 0.95f),
		BaseX,
		BaseY + 104.f,
		nullptr,
		1.05f
	);

	// Classic AceOnline skill & controls hotbar along the bottom
	DrawText(
		TEXT("[1-4]B/I/A/M-Gear  |  [F1]Class Skill [F2]Boost [F3]Shield  |  [K]RPG Stats [L]Land [C]Cam [P]+6 Bots [M]New War"),
		FLinearColor(0.8f, 0.9f, 1.0f, 0.88f),
		BaseX,
		ScreenH - 28.f,
		nullptr,
		0.92f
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
	const float W = 310.f;
	const float H = 215.f;

	DrawRect(FLinearColor(0.03f, 0.06f, 0.1f, 0.86f), X, Y, W, H);
	DrawLine(X, Y, X + W, Y, FLinearColor(0.25f, 0.8f, 1.f, 0.8f), 1.5f);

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

void AAceHUD::DrawCombatNotices(float ScreenW)
{
	AAcePlayerController* AcePC = Cast<AAcePlayerController>(GetOwningPlayerController());
	if (!AcePC)
	{
		return;
	}

	const TArray<FAceHudNotice>& Notices = AcePC->GetHudNotices();
	float Y = 210.f;
	for (const FAceHudNotice& Notice : Notices)
	{
		const float Alpha = FMath::Clamp(Notice.TimeRemaining, 0.f, 1.f);
		FLinearColor Col = Notice.Color;
		Col.A = Alpha;
		DrawText(Notice.Text, Col, ScreenW - 430.f, Y, nullptr, 0.95f);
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
		// 1. World-space IFF markers on Gears
		for (TActorIterator<AGearPawn> It(World); It; ++It)
		{
			AGearPawn* Other = *It;
			if (!IsValid(Other) || Other == Gear || Other->IsDead())
			{
				continue;
			}

			const FVector ScreenPos = Project(Other->GetActorLocation());
			if (ScreenPos.Z <= 0.f)
			{
				continue;
			}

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
				const FString Tag = FString::Printf(TEXT("%s %.0fm"), *AceGearPresets::GetGearShortName(Other->GetGearType()), DistM);
				DrawText(Tag, Color, ScreenPos.X - 28.f, ScreenPos.Y + Half + 3.f, nullptr, 0.85f);
			}
		}

		// 2. World-space markers on Motherships
		for (TActorIterator<AAceMothership> It(World); It; ++It)
		{
			AAceMothership* Ship = *It;
			if (!IsValid(Ship) || Ship->IsDestroyed())
			{
				continue;
			}

			const FVector ScreenPos = Project(Ship->GetActorLocation());
			if (ScreenPos.Z <= 0.f)
			{
				continue;
			}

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

		// 3. Friendly Base Landing Pad beacon
		for (TActorIterator<AAceLandingPad> It(World); It; ++It)
		{
			AAceLandingPad* Pad = *It;
			if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction())
			{
				continue;
			}

			const FVector ScreenPos = Project(Pad->GetActorLocation() + FVector(0.f, 0.f, 300.f));
			if (ScreenPos.Z > 0.f)
			{
				const float DistM = FVector::Dist(Gear->GetActorLocation(), Pad->GetActorLocation()) * 0.01f;
				DrawText(FString::Printf(TEXT("[BASE PAD] %.0fm"), DistM), FLinearColor(0.3f, 1.f, 0.6f, 0.9f), ScreenPos.X - 42.f, ScreenPos.Y, nullptr, 0.88f);
			}
		}
	}

	if (!IsValid(LockedTarget))
	{
		return;
	}

	// Top-center Target Info Frame (works for both enemy Gears and Motherships!)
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

	DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.82f), FrameX, FrameY, 230.f, 44.f);
	DrawText(TargetTitle, FLinearColor(1.f, 0.35f, 0.3f, 1.f), FrameX + 8.f, FrameY + 4.f, nullptr, 0.95f);
	DrawRect(FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FrameX + 8.f, FrameY + 22.f, 214.f * TargetShieldRatio, 6.f);
	DrawRect(FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FrameX + 8.f, FrameY + 31.f, 214.f * TargetEnergyRatio, 6.f);

	// Velocity lead-aim indicator for standard bullets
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
	const float RadarRangeCm = 45000.f;

	// Background + crosshair
	DrawRect(
		FLinearColor(0.03f, 0.06f, 0.1f, 0.74f),
		RadarCenterX - RadarRadius,
		RadarCenterY - RadarRadius,
		RadarRadius * 2.f,
		RadarRadius * 2.f
	);
	DrawLine(RadarCenterX - RadarRadius, RadarCenterY, RadarCenterX + RadarRadius, RadarCenterY, FLinearColor(0.2f, 0.45f, 0.6f, 0.35f), 1.f);
	DrawLine(RadarCenterX, RadarCenterY - RadarRadius, RadarCenterX, RadarCenterY + RadarRadius, FLinearColor(0.2f, 0.45f, 0.6f, 0.35f), 1.f);

	// Self center dot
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

	// 1. Gears with classic AceOnline 3D height indicators (^ above / v below)
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Other = *It;
		if (!IsValid(Other) || Other == Gear || Other->IsDead())
		{
			continue;
		}

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Other->GetActorLocation(), RX, RY, DZ);

		const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
		const FLinearColor DotColor = bIsAlly ? FLinearColor(0.25f, 0.7f, 1.0f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);

		if (DZ > 450.f)
		{
			DrawText(TEXT("^"), DotColor, RX - 4.f, RY - 8.f, nullptr, 0.9f);
		}
		else if (DZ < -450.f)
		{
			DrawText(TEXT("v"), DotColor, RX - 4.f, RY - 8.f, nullptr, 0.9f);
		}
		else
		{
			DrawRect(DotColor, RX - 3.f, RY - 3.f, 6.f, 6.f);
		}
	}

	// 2. Motherships ('M')
	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* Ship = *It;
		if (!IsValid(Ship) || Ship->IsDestroyed()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Ship->GetActorLocation(), RX, RY, DZ);
		const FLinearColor ShipColor = (Ship->GetFaction() == Gear->GetFaction())
			? FLinearColor(0.3f, 0.85f, 1.f, 1.f)
			: FLinearColor(1.f, 0.2f, 0.2f, 1.f);
		DrawText(TEXT("M"), ShipColor, RX - 5.f, RY - 8.f, nullptr, 1.05f);
	}

	// 3. Friendly Base Landing Pad ('H')
	for (TActorIterator<AAceLandingPad> It(World); It; ++It)
	{
		AAceLandingPad* Pad = *It;
		if (!IsValid(Pad) || Pad->GetFaction() != Gear->GetFaction()) continue;

		float RX = 0.f, RY = 0.f, DZ = 0.f;
		ProjectToRadar(Pad->GetActorLocation(), RX, RY, DZ);
		DrawText(TEXT("H"), FLinearColor(0.3f, 1.f, 0.55f, 1.f), RX - 4.f, RY - 8.f, nullptr, 1.0f);
	}
}
