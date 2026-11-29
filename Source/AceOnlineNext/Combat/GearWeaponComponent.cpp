#include "Combat/GearWeaponComponent.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Gear/GearPawn.h"
#include "EngineUtils.h"
#include "Engine/World.h"

UGearWeaponComponent::UGearWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UGearWeaponComponent::SetStandardFireActive(bool bActive)
{
	bStandardFireActive = bActive;
}

void UGearWeaponComponent::FireAdvancedWeapon()
{
	if (AdvancedCooldownRemaining > 0.f)
	{
		return;
	}

	ExecuteFire(EProjectileKind::HomingMissile);
	AdvancedCooldownRemaining = AdvancedCooldown;
}

void UGearWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (StandardCooldownRemaining > 0.f)
	{
		StandardCooldownRemaining = FMath::Max(0.f, StandardCooldownRemaining - DeltaTime);
	}

	if (AdvancedCooldownRemaining > 0.f)
	{
		AdvancedCooldownRemaining = FMath::Max(0.f, AdvancedCooldownRemaining - DeltaTime);
	}

	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	// Scan for lock-on targets at ~10 Hz to avoid per-frame iteration overhead
	LockScanTimer -= DeltaTime;
	if (LockScanTimer <= 0.f)
	{
		UpdateTargetLock(DeltaTime);
		LockScanTimer = 0.1f;
	}

	if (bStandardFireActive && StandardCooldownRemaining <= 0.f)
	{
		ExecuteFire(EProjectileKind::StandardBullet);
		StandardCooldownRemaining = StandardFireInterval;
	}
}

void UGearWeaponComponent::UpdateTargetLock(float DeltaTime)
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerGear || !World)
	{
		LockedTarget.Reset();
		return;
	}

	const FVector Origin = OwnerGear->GetActorLocation();
	const FVector Forward = OwnerGear->GetActorForwardVector();
	const float CosMaxAngle = FMath::Cos(FMath::DegreesToRadians(LockOnHalfAngleDeg));

	AGearPawn* BestTarget = nullptr;
	float BestScore = -1.f;

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == OwnerGear || Candidate->IsDead())
		{
			continue;
		}

		// Skip allies of the same nation
		if (Candidate->GetFaction() != EFactionType::Neutral && Candidate->GetFaction() == OwnerGear->GetFaction())
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - Origin;
		const float DistSq = ToCandidate.SizeSquared();
		if (DistSq > FMath::Square(LockOnMaxRange) || DistSq < 1.f)
		{
			continue;
		}

		const float Dot = FVector::DotProduct(Forward, ToCandidate.GetSafeNormal());
		if (Dot >= CosMaxAngle && Dot > BestScore)
		{
			BestScore = Dot;
			BestTarget = Candidate;
		}
	}

	LockedTarget = BestTarget;
}

void UGearWeaponComponent::ExecuteFire(EProjectileKind Kind)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	const FVector MuzzleLoc = OwnerActor->GetActorLocation() + OwnerActor->GetActorForwardVector() * 180.f;
	const FRotator MuzzleRot = OwnerActor->GetActorRotation();
	AActor* Target = (Kind == EProjectileKind::HomingMissile) ? LockedTarget.Get() : nullptr;

	ServerFireWeapon(Kind, MuzzleLoc, MuzzleRot, Target);
}

void UGearWeaponComponent::ServerFireWeapon_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor)
{
	// Authoritative rate-limit check could be enforced here per weapon slot
	MulticastSpawnProjectile(Kind, SpawnLocation, SpawnRotation, TargetActor);
}

void UGearWeaponComponent::MulticastSpawnProjectile_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UProjectilePoolSubsystem* Pool = World->GetSubsystem<UProjectilePoolSubsystem>())
	{
		const bool bIsMissile = (Kind == EProjectileKind::HomingMissile);
		Pool->SpawnPooledProjectile(
			GetOwner(),
			SpawnLocation,
			SpawnRotation,
			Kind,
			bIsMissile ? MissileSpeed : StandardProjectileSpeed,
			bIsMissile ? MissileDamage : StandardDamage,
			bIsMissile ? 4.5f : 1.8f,
			TargetActor,
			MissileTurnRate
		);
	}
}
