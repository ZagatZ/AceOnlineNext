#include "UI/AceHUD.h"
#include "Gear/GearPawn.h"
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
	const FLinearColor ReticleColor(0.2f, 1.0f, 0.45f, 0.85f);
	const float Gap = 8.f;
	const float Len = 14.f;

	DrawLine(CenterX - Gap - Len, CenterY, CenterX - Gap, CenterY, ReticleColor, 1.5f);
	DrawLine(CenterX + Gap, CenterY, CenterX + Gap + Len, CenterY, ReticleColor, 1.5f);
	DrawLine(CenterX, CenterY - Gap - Len, CenterX, CenterY - Gap, ReticleColor, 1.5f);
	DrawLine(CenterX, CenterY + Gap, CenterX, CenterY + Gap + Len, ReticleColor, 1.5f);
}

void AAceHUD::DrawStatusBars(AGearPawn* Gear, float ScreenW, float ScreenH)
{
	const float BarW = 240.f;
	const float BarH = 14.f;
	const float BaseX = 32.f;
	const float BaseY = ScreenH - 120.f;

	const float EnergyRatio = FMath::Clamp(Gear->GetEnergyRatio(), 0.f, 1.f);
	const float ShieldRatio = FMath::Clamp(Gear->GetShieldRatio(), 0.f, 1.f);

	float BoostRatio = 0.f;
	float SpeedKmh = 0.f;
	if (UGearFlightMovementComponent* MoveComp = Gear->FindComponentByClass<UGearFlightMovementComponent>())
	{
		BoostRatio = FMath::Clamp(MoveComp->GetBoostRatio(), 0.f, 1.f);
		SpeedKmh = MoveComp->GetCurrentSpeed() * 0.036f; // cm/s -> km/h
	}

	auto DrawBar = [&](float Y, float Ratio, const FLinearColor& FillColor, const FString& Label)
	{
		DrawRect(FLinearColor(0.05f, 0.07f, 0.1f, 0.75f), BaseX, Y, BarW, BarH);
		DrawRect(FillColor, BaseX + 2.f, Y + 2.f, (BarW - 4.f) * Ratio, BarH - 4.f);
		DrawText(Label, FLinearColor::White, BaseX + BarW + 10.f, Y - 1.f, nullptr, 1.0f);
	};

	DrawBar(BaseY, ShieldRatio, FLinearColor(0.15f, 0.65f, 1.0f, 0.95f), FString::Printf(TEXT("SHIELD %.0f"), Gear->GetCurrentShield()));
	DrawBar(BaseY + 22.f, EnergyRatio, FLinearColor(0.25f, 0.95f, 0.35f, 0.95f), FString::Printf(TEXT("ENERGY %.0f"), Gear->GetCurrentEnergy()));
	DrawBar(BaseY + 44.f, BoostRatio, FLinearColor(1.0f, 0.65f, 0.15f, 0.95f), FString::Printf(TEXT("BOOST  %.0f%%"), BoostRatio * 100.f));

	const FString FactionStr = (Gear->GetFaction() == EFactionType::BCU) ? TEXT("BCU")
		: (Gear->GetFaction() == EFactionType::ANI ? TEXT("ANI") : TEXT("NEUTRAL"));

	DrawText(
		FString::Printf(TEXT("[%s] SPEED: %.0f km/h | WASD/Mouse: Fly | Shift: Boost | Q/E: Roll | LMB: Gun | RMB: Missile"), *FactionStr, SpeedKmh),
		FLinearColor(0.9f, 0.95f, 1.0f, 0.9f),
		BaseX,
		BaseY + 72.f,
		nullptr,
		1.0f
	);

	// Top Nation War scoreboard
	if (AAceGameState* GS = GetWorld() ? GetWorld()->GetGameState<AAceGameState>() : nullptr)
	{
		const FString ScoreStr = FString::Printf(TEXT("BCU: %d   |   ANI: %d"), GS->BCUScore, GS->ANIScore);
		DrawText(ScoreStr, FLinearColor::White, ScreenW * 0.5f - 85.f, 20.f, nullptr, 1.25f);
	}
}

void AAceHUD::DrawLockOnAndLead(AGearPawn* Gear)
{
	UGearWeaponComponent* WeaponComp = Gear->FindComponentByClass<UGearWeaponComponent>();
	if (!WeaponComp)
	{
		return;
	}

	AGearPawn* Target = WeaponComp->GetLockedTarget();
	if (!IsValid(Target))
	{
		return;
	}

	const FVector TargetLoc = Target->GetActorLocation();
	const FVector ScreenPos = Project(TargetLoc);
	if (ScreenPos.Z <= 0.f)
	{
		return;
	}

	const float DistMeters = FVector::Dist(Gear->GetActorLocation(), TargetLoc) * 0.01f;
	const FLinearColor LockColor(1.0f, 0.2f, 0.2f, 0.95f);
	const float HalfBox = 24.f;

	// Lock-on target brackets
	DrawLine(ScreenPos.X - HalfBox, ScreenPos.Y - HalfBox, ScreenPos.X + HalfBox, ScreenPos.Y - HalfBox, LockColor, 2.f);
	DrawLine(ScreenPos.X - HalfBox, ScreenPos.Y + HalfBox, ScreenPos.X + HalfBox, ScreenPos.Y + HalfBox, LockColor, 2.f);
	DrawLine(ScreenPos.X - HalfBox, ScreenPos.Y - HalfBox, ScreenPos.X - HalfBox, ScreenPos.Y + HalfBox, LockColor, 2.f);
	DrawLine(ScreenPos.X + HalfBox, ScreenPos.Y - HalfBox, ScreenPos.X + HalfBox, ScreenPos.Y + HalfBox, LockColor, 2.f);

	DrawText(FString::Printf(TEXT("LOCK %.0fm"), DistMeters), LockColor, ScreenPos.X - 28.f, ScreenPos.Y + HalfBox + 4.f, nullptr, 1.0f);

	// Simple velocity lead indicator for standard bullets
	const float BulletSpeed = 18000.f;
	const float TimeToImpact = FVector::Dist(Gear->GetActorLocation(), TargetLoc) / BulletSpeed;
	const FVector PredictedLoc = TargetLoc + Target->GetVelocity() * TimeToImpact;
	const FVector LeadScreen = Project(PredictedLoc);
	if (LeadScreen.Z > 0.f)
	{
		const FLinearColor LeadColor(1.0f, 0.85f, 0.15f, 0.9f);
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

	const float RadarRadius = 75.f;
	const float RadarCenterX = ScreenW - RadarRadius - 28.f;
	const float RadarCenterY = RadarRadius + 28.f;
	const float RadarRangeCm = 35000.f;

	// Background square
	DrawRect(
		FLinearColor(0.03f, 0.06f, 0.1f, 0.7f),
		RadarCenterX - RadarRadius,
		RadarCenterY - RadarRadius,
		RadarRadius * 2.f,
		RadarRadius * 2.f
	);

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

		// X = forward (up on radar), Y = right (right on radar)
		const float NormX = FMath::Clamp(LocalDelta.Y / RadarRangeCm, -1.f, 1.f);
		const float NormY = FMath::Clamp(-LocalDelta.X / RadarRangeCm, -1.f, 1.f);

		const bool bIsAlly = (Other->GetFaction() != EFactionType::Neutral && Other->GetFaction() == Gear->GetFaction());
		const FLinearColor DotColor = bIsAlly ? FLinearColor(0.25f, 0.7f, 1.0f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);

		DrawRect(DotColor, RadarCenterX + NormX * RadarRadius - 3.f, RadarCenterY + NormY * RadarRadius - 3.f, 6.f, 6.f);
	}
}
