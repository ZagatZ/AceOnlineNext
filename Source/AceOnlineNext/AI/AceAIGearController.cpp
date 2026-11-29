#include "AI/AceAIGearController.h"
#include "Gear/GearPawn.h"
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

	TargetScanTimer -= DeltaTime;
	if (TargetScanTimer <= 0.f || !CurrentTarget.IsValid() || CurrentTarget->IsDead())
	{
		AcquireTarget(SelfGear);
		TargetScanTimer = 0.8f;
	}

	// Patrol orbit if no enemy found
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

		DesiredDir = ToTarget.GetSafeNormal();
		bWantBoost = (Dist > 16000.f);
		DesiredThrottle = (Dist < 3500.f) ? -0.3f : 1.0f;

		// Avoid diving into ground (keep minimum altitude Z > 1200)
		if (SelfLoc.Z < 1500.f)
		{
			DesiredDir.Z = FMath::Max(DesiredDir.Z, 0.55f);
			DesiredDir.Normalize();
		}

		const float AimDot = FVector::DotProduct(SelfGear->GetActorForwardVector(), DesiredDir);
		if (AimDot > 0.92f && Dist < 24000.f)
		{
			bWantFireStandard = true;
		}

		// Periodic lock-on missile launch
		MissileTimer -= DeltaTime;
		if (MissileTimer <= 0.f && AimDot > 0.85f && Dist < 28000.f)
		{
			WeaponComp->SetLockedTargetServer(CurrentTarget.Get());
			WeaponComp->FireAdvancedWeapon();
			MissileTimer = FMath::FRandRange(3.2f, 5.5f);
		}
	}
	else
	{
		// Gentle banking circle above arena
		DesiredDir = (SelfGear->GetActorForwardVector() + SelfGear->GetActorRightVector() * 0.25f).GetSafeNormal();
	}

	// Convert world DesiredDir into local pitch / yaw / roll commands
	const FVector LocalDir = SelfGear->GetActorTransform().InverseTransformVectorNoScale(DesiredDir);
	const float YawInput = FMath::Clamp(LocalDir.Y * 2.2f, -1.f, 1.f);
	const float PitchInput = FMath::Clamp(LocalDir.Z * 2.2f, -1.f, 1.f);
	const float RollInput = FMath::Clamp(-LocalDir.Y * 0.8f, -1.f, 1.f);

	MoveComp->SetFlightInput(PitchInput, YawInput, RollInput, DesiredThrottle, bWantBoost);
	WeaponComp->SetStandardFireActive(bWantFireStandard);

	// Occasional evasive barrel roll when damaged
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
	AGearPawn* ClosestEnemy = nullptr;
	float BestDistSq = FLT_MAX;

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
			ClosestEnemy = Candidate;
		}
	}

	CurrentTarget = ClosestEnemy;
}
