#include "AI/AceAIGearController.h"
#include "Gear/GearPawn.h"
#include "World/AceMothership.h"
#include "World/AceStrategicPoint.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Combat/GearWeaponComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

AAceAIGearController::AAceAIGearController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AAceAIGearController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	AGearPawn* SelfGear = Cast<AGearPawn>(GetPawn());
	if (!IsValid(SelfGear) || SelfGear->IsDead())
	{
		return;
	}

	UGearFlightMovementComponent* MoveComp = SelfGear->FindComponentByClass<UGearFlightMovementComponent>();
	UGearWeaponComponent* WeaponComp = SelfGear->FindComponentByClass<UGearWeaponComponent>();
	if (!MoveComp || !WeaponComp)
	{
		return;
	}

	bool bTargetInvalid = !CurrentTarget.IsValid();
	if (!bTargetInvalid)
	{
		if (AGearPawn* TargetGear = Cast<AGearPawn>(CurrentTarget.Get()))
		{
			bTargetInvalid = TargetGear->IsDead();
		}
		else if (AAceMothership* TargetShip = Cast<AAceMothership>(CurrentTarget.Get()))
		{
			bTargetInvalid = TargetShip->IsDestroyed();
		}
		else if (AAceStrategicPoint* TargetTower = Cast<AAceStrategicPoint>(CurrentTarget.Get()))
		{
			bTargetInvalid = TargetTower->IsDestroyed();
		}
	}

	TargetScanTimer -= DeltaTime;
	if (TargetScanTimer <= 0.f || bTargetInvalid)
	{
		AcquireTarget(SelfGear);
		TargetScanTimer = 0.9f;
	}

	FVector DesiredDir = SelfGear->GetActorForwardVector();
	float DesiredThrottle = 0.65f;
	bool bWantBoost = false;
	bool bWantFireStandard = false;

	if (CurrentTarget.IsValid())
	{
		const FVector SelfLoc = SelfGear->GetActorLocation();
		const FVector TargetLoc = CurrentTarget->GetActorLocation();
		const FVector ToTarget = TargetLoc - SelfLoc;
		const float Dist = ToTarget.Size();

		// Pull away if getting too close to a huge Mothership hull
		const bool bTargetIsShip = CurrentTarget->IsA<AAceMothership>();
		const float PullOffDist = bTargetIsShip ? 5200.f : 3200.f;

		if (Dist < PullOffDist)
		{
			DesiredDir = (SelfGear->GetActorForwardVector() + SelfGear->GetActorRightVector() * 0.7f + FVector(0.f, 0.f, 0.35f)).GetSafeNormal();
			DesiredThrottle = 0.8f;
		}
		else
		{
			DesiredDir = ToTarget.GetSafeNormal();
			bWantBoost = (Dist > 16000.f);
			DesiredThrottle = 1.0f;
		}

		// Keep safe altitude above terrain
		if (SelfLoc.Z < 1600.f)
		{
			DesiredDir.Z = FMath::Max(DesiredDir.Z, 0.55f);
			DesiredDir.Normalize();
		}

		const float AimDot = FVector::DotProduct(SelfGear->GetActorForwardVector(), ToTarget.GetSafeNormal());
		if (AimDot > 0.91f && Dist < 26000.f)
		{
			bWantFireStandard = true;
		}

		MissileTimer -= DeltaTime;
		if (MissileTimer <= 0.f && AimDot > 0.85f && Dist < 30000.f)
		{
			WeaponComp->SetLockedTargetServer(CurrentTarget.Get());
			WeaponComp->FireAdvancedWeapon();
			MissileTimer = FMath::FRandRange(3.0f, 5.2f);
		}
	}
	else
	{
		DesiredDir = (SelfGear->GetActorForwardVector() + SelfGear->GetActorRightVector() * 0.25f).GetSafeNormal();
	}

	const FVector LocalDir = SelfGear->GetActorTransform().InverseTransformVectorNoScale(DesiredDir);
	const float YawInput = FMath::Clamp(LocalDir.Y * 2.2f, -1.f, 1.f);
	const float PitchInput = FMath::Clamp(LocalDir.Z * 2.2f, -1.f, 1.f);
	const float RollInput = FMath::Clamp(-LocalDir.Y * 0.8f, -1.f, 1.f);

	MoveComp->SetFlightInput(PitchInput, YawInput, RollInput, DesiredThrottle, bWantBoost);
	WeaponComp->SetStandardFireActive(bWantFireStandard);

	RollCooldown = FMath::Max(0.f, RollCooldown - DeltaTime);
	if (RollCooldown <= 0.f && SelfGear->GetShieldRatio() < 0.45f)
	{
		MoveComp->RequestBarrelRoll(FMath::RandBool() ? 1 : -1);
		RollCooldown = 4.5f;
	}
}

void AAceAIGearController::AcquireTarget(AGearPawn* SelfGear)
{
	UWorld* World = GetWorld();
	if (!World || !SelfGear)
	{
		return;
	}

	const FVector MyLoc = SelfGear->GetActorLocation();
	AActor* BestTarget = nullptr;
	float BestDistSq = FLT_MAX;

	// Prefer nearby enemy Gears for intense dogfights
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == SelfGear || Candidate->IsDead())
		{
			continue;
		}

		if (Candidate->GetFaction() != EFactionType::Neutral && Candidate->GetFaction() == SelfGear->GetFaction())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestTarget = Candidate;
		}
	}

	// If no close Gear (< 180m) or 35% assault priority, strike enemy Strategic Points or Mothership!
	if (!BestTarget || BestDistSq > FMath::Square(18000.f) || FMath::FRand() < 0.32f)
	{
		for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
		{
			AAceStrategicPoint* Tower = *It;
			if (IsValid(Tower) && !Tower->IsDestroyed() && Tower->GetFaction() != SelfGear->GetFaction())
			{
				BestTarget = Tower;
				break;
			}
		}

		if (!BestTarget || FMath::FRand() < 0.5f)
		{
			for (TActorIterator<AAceMothership> It(World); It; ++It)
			{
				AAceMothership* Ship = *It;
				if (IsValid(Ship) && !Ship->IsDestroyed() && Ship->GetFaction() != SelfGear->GetFaction())
				{
					BestTarget = Ship;
					break;
				}
			}
		}
	}

	CurrentTarget = BestTarget;
}
