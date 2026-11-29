#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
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

	APlayerController* PC = GetOwningPlayerController();
	AGearPawn* Gear = PC ? Cast<AGearPawn>(PC->GetPawn()) : nullptr;
	if (!IsValid(Gear))
	{
		return;
	}

	DrawStatusBars(Gear, ScreenW, ScreenH);
	DrawLockOnAndLead(Gear);
	DrawRadar(Gear, ScreenW, ScreenH);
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
		const float CurY = CenterY - Cursor.Y * RingRadius; // Screen Y is inverted vs pitch up
		const FLinearColor CursorColor(0.95f, 1.0f, 0.35f, 0.95f);

		DrawLine(CenterX, CenterY, CurX, CurY, FLinearColor(0.95f, 1.0f, 0.35f, 0.35f), 1.0f);
		DrawLine(CurX - 6.f, CurY - 6.f, CurX + 6.f, CurY + 6.f, CursorColor, 1.8f);
		DrawLine(CurX - 6.f, CurY + 6.f, CurX + 6.f, CurY - 6.f, CursorColor, 1.8f);
	}
}

void AAceHUD::DrawStatusBars(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	const float BarW = 220.f;
	const float BarH = 13.f;
	const float BaseX = 28.f;
	const float BaseY = ScreenH - 165.f;

	const float EnergyRatio = FMath::Clamp(Gear->GetEnergyRatio(), 0.f, 1.f);
	const float ShieldRatio = FMath::Clamp(Gear->GetShieldRatio(), 0.f, 1.f);
	const float SPRatio = FMath::Clamp(Gear->GetSPRatio(), 0.f, 1.f);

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

	DrawBar(BaseX, BaseY,        BarW, ShieldRatio, FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FString::Printf(TEXT("SHIELD %.0f"), Gear->GetCurrentShield()));
	DrawBar(BaseX, BaseY + 19.f, BarW, EnergyRatio, FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FString::Printf(TEXT("ENERGY %.0f"), Gear->GetCurrentEnergy()));
	DrawBar(BaseX, BaseY + 38.f, BarW, SPRatio,     FLinearColor(0.75f, 0.35f, 1.0f, 0.95f), FString::Printf(TEXT("SP     %.0f"), Gear->GetCurrentSP()));
	DrawBar(BaseX, BaseY + 57.f, BarW, BoostRatio,  FLinearColor(1.0f, 0.65f, 0.15f, 0.95f), FString::Printf(TEXT("BOOST  %.0f%%"), BoostRatio * 100.f));

	// Weapon heat & missile reload gauges on bottom-right
	const float RightX = ScreenW - 310.f;
	const FLinearColor HeatColor = bOverheated ? FLinearColor(1.f, 0.15f, 0.15f, 1.f) : FLinearColor(1.f, 0.85f, 0.2f, 0.95f);
	DrawBar(RightX, BaseY + 38.f, 170.f, HeatRatio, HeatColor, bOverheated ? TEXT("OVERHEAT!") : TEXT("STD HEAT"));
	DrawBar(RightX, BaseY + 57.f, 170.f, MissileReady, FLinearColor(0.2f, 0.9f, 0.9f, 0.95f), TEXT("MISSILE"));

	const FString FactionStr = (Gear->GetFaction() == EFactionType::BCU) ? TEXT("BCU")
		: (Gear->GetFaction() == EFactionType::ANI ? TEXT("ANI") : TEXT("NEUTRAL"));
	const FString GearName = AceGearPresets::GetGearShortName(Gear->GetGearType());
	FString StatusFlags;
	if (Gear->IsInSiegeMode()) StatusFlags += TEXT(" [SIEGE MODE]");
	if (Gear->IsFrenzyActive()) StatusFlags += TEXT(" [FRENZY]");

	DrawText(
		FString::Printf(TEXT("[%s] %s%s  |  SPEED: %.0f km/h"), *FactionStr, *GearName, *StatusFlags, SpeedKmh),
		FLinearColor(0.95f, 0.98f, 1.0f, 0.95f),
		BaseX,
		BaseY + 84.f,
		nullptr,
		1.05f
	);

	// Classic AceOnline skill & controls hotbar along the bottom
	DrawText(
		TEXT("[1]B-Gear [2]I-Gear [3]A-Gear [4]M-Gear  |  [F1]Class Skill [F2]Boost [F3]Shield  |  [Q/E]Roll [C]Cam [P]+6 Bots"),
		FLinearColor(0.8f, 0.9f, 1.0f, 0.88f),
		BaseX,
		ScreenH - 30.f,
		nullptr,
		0.95f
	);

	// Top Nation War scoreboard
	if (AAceGameState* GS = GetWorld() ? GetWorld()->GetGameState<AAceGameState>() : nullptr)
	{
		const FString ScoreStr = FString::Printf(TEXT("NATION WAR  —  BCU: %d   |   ANI: %d"), GS->BCUScore, GS->ANIScore);
		DrawText(ScoreStr, FLinearColor::White, ScreenW * 0.5f - 130.f, 16.f, nullptr, 1.15f);
	}
}

void AAceHUD::DrawLockOnAndLead(AGearPawn* Gear)
{
	UWorld* World = GetWorld();
	UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>();
	AGearPawn* LockedTarget = WeaponComp ? WeaponComp->GetLockedTarget() : nullptr;

	// Draw world-space IFF markers on all visible Gears (allies = cyan, enemies = red)
	if (World)
	{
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
			if (Other == LockedTarget || DistM < 300.f)
			{
				const FString Tag = FString::Printf(TEXT("%s %.0fm"), *AceGearPresets::GetGearShortName(Other->GetGearType()), DistM);
				DrawText(Tag, Color, ScreenPos.X - 28.f, ScreenPos.Y + Half + 3.f, nullptr, 0.85f);
			}
		}
	}

	if (!IsValid(LockedTarget))
	{
		return;
	}

	// Top-center Target Info Frame (AceOnline style)
	const float FrameX = Canvas->ClipX * 0.5f - 110.f;
	const float FrameY = 48.f;
	DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.8f), FrameX, FrameY, 220.f, 44.f);
	DrawText(
		FString::Printf(TEXT("TARGET: %s"), *AceGearPresets::GetGearShortName(LockedTarget->GetGearType())),
		FLinearColor(1.f, 0.35f, 0.3f, 1.f),
		FrameX + 8.f,
		FrameY + 4.f,
		nullptr,
		0.95f
	);
	DrawRect(FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FrameX + 8.f, FrameY + 22.f, 204.f * LockedTarget->GetShieldRatio(), 6.f);
	DrawRect(FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FrameX + 8.f, FrameY + 31.f, 204.f * LockedTarget->GetEnergyRatio(), 6.f);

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

	const float RadarRadius = 78.f;
	const float RadarCenterX = ScreenW - RadarRadius - 26.f;
	const float RadarCenterY = RadarRadius + 26.f;
	const float RadarRangeCm = 40000.f;

	// Background square + crosshair lines
	DrawRect(
		FLinearColor(0.03f, 0.06f, 0.1f, 0.72f),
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

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Other = *It;
		if (!IsValid(Other) || Other == Gear || Other->IsDead())
		{
			continue;
		}

		const FVector DeltaWorld = Other->GetActorLocation() - MyLoc;
		const FVector LocalDelta = MyYawRot.UnrotateVector(DeltaWorld);

		const float NormX = FMath::Clamp(LocalDelta.Y / RadarRangeCm, -1.f, 1.f);
		const float NormY = FMath::Clamp(-LocalDelta.X / RadarRangeCm, -1.f, 1.f);

		const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
		const FLinearColor DotColor = bIsAlly ? FLinearColor(0.25f, 0.7f, 1.0f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);

		DrawRect(DotColor, RadarCenterX + NormX * RadarRadius - 3.f, RadarCenterY + NormY * RadarRadius - 3.f, 6.f, 6.f);
	}
}
