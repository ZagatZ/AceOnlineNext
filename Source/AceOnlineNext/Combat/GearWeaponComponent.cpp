#include "Combat/GearWeaponComponent.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Gear/GearPawn.h"
#include "World/AceMothership.h"
#include "EngineUtils.h"
#include "Engine/World.h"

UGearWeaponComponent::UGearWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UGearWeaponComponent::ApplyCombatStats(const FGearCombatStats& Stats)
{
	MissileSalvoCount = FMath::Max(1, Stats.MissileSalvoCount);
	BaseStandardDamageMult = FMath::Max(0.1f, Stats.StandardDamageMultiplier);
	BaseMissileDamageMult = FMath::Max(0.1f, Stats.MissileDamageMultiplier);
}

void UGearWeaponComponent::SetSkillBuffs(float InFireRateMultiplier, float InDamageMultiplier)
{
	SkillFireRateMult = FMath::Clamp(InFireRateMultiplier, 0.25f, 3.0f);
	SkillDamageMult = FMath::Clamp(InDamageMultiplier, 0.25f, 3.0f);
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

	ExecuteFire(EProjectileKind::HomingMissile, MissileSalvoCount, BaseMissileDamageMult * SkillDamageMult * AttackStatMult);
	AdvancedCooldownRemaining = AdvancedCooldown / SkillFireRateMult;
}

void UGearWeaponComponent::FireAirBombingSalvo()
{
	ExecuteFire(EProjectileKind::HomingMissile, 6, BaseMissileDamageMult * 1.35f * AttackStatMult);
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

	// Standard Weapon cooling & overheat recovery
	if (!bStandardFireActive || bOverheated)
	{
		const float EffectiveCool = bOverheated ? (CoolRatePerSec * 1.15f) : CoolRatePerSec;
		StandardHeat = FMath::Max(0.f, StandardHeat - EffectiveCool * DeltaTime);
		if (bOverheated && StandardHeat <= 20.f)
		{
			bOverheated = false;
		}
	}

	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || OwnerGear->IsDead() || OwnerGear->IsLanded())
	{
		return;
	}

	const bool bCanControlFire = OwnerGear->IsLocallyControlled() || (OwnerGear->HasAuthority() && !OwnerGear->IsPlayerControlled());
	if (!bCanControlFire)
	{
		return;
	}

	// Scan for lock-on targets at 10 Hz for player-controlled Gears
	if (OwnerGear->IsLocallyControlled())
	{
		LockScanTimer -= DeltaTime;
		if (LockScanTimer <= 0.f)
		{
			UpdateTargetLock(DeltaTime);
			LockScanTimer = 0.1f;
		}
	}

	if (bStandardFireActive && !bOverheated && StandardCooldownRemaining <= 0.f)
	{
		ExecuteFire(EProjectileKind::StandardBullet, 1, BaseStandardDamageMult * SkillDamageMult * AttackStatMult);
		StandardCooldownRemaining = StandardFireInterval / SkillFireRateMult;

		StandardHeat += HeatPerShot;
		if (StandardHeat >= 100.f)
		{
			StandardHeat = 100.f;
			bOverheated = true;
		}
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

	AActor* BestTarget = nullptr;
	float BestScore = -1.f;

	// 1. Scan enemy Gears
	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == OwnerGear || Candidate->IsDead())
		{
			continue;
		}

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

	// 2. Scan enemy Motherships (extended lock-on range for capital ships)
	const float MothershipRangeSq = FMath::Square(LockOnMaxRange * 1.45f);
	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* Ship = *It;
		if (!IsValid(Ship) || Ship->IsDestroyed())
		{
			continue;
		}

		if (Ship->GetFaction() == OwnerGear->GetFaction())
		{
			continue;
		}

		const FVector ToShip = Ship->GetActorLocation() - Origin;
		const float DistSq = ToShip.SizeSquared();
		if (DistSq > MothershipRangeSq || DistSq < 1.f)
		{
			continue;
		}

		const float Dot = FVector::DotProduct(Forward, ToShip.GetSafeNormal());
		if (Dot >= CosMaxAngle && Dot > BestScore)
		{
			BestScore = Dot;
			BestTarget = Ship;
		}
	}

	LockedTarget = BestTarget;
}

void UGearWeaponComponent::ExecuteFire(EProjectileKind Kind, int32 SalvoCount, float ExtraDamageMult)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	const FVector MuzzleLoc = OwnerActor->GetActorLocation() + OwnerActor->GetActorForwardVector() * 190.f;
	const FRotator MuzzleRot = OwnerActor->GetActorRotation();
	AActor* Target = (Kind == EProjectileKind::HomingMissile) ? LockedTarget.Get() : nullptr;

	if (OwnerActor->HasAuthority())
	{
		MulticastSpawnProjectile(Kind, MuzzleLoc, MuzzleRot, Target, SalvoCount, ExtraDamageMult);
	}
	else
	{
		ServerFireWeapon(Kind, MuzzleLoc, MuzzleRot, Target, SalvoCount, ExtraDamageMult);
	}
}

void UGearWeaponComponent::ServerFireWeapon_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor,
	int32 SalvoCount,
	float DamageMultiplier)
{
	const int32 ClampedSalvo = FMath::Clamp(SalvoCount, 1, 6);
	const float ClampedMult = FMath::Clamp(DamageMultiplier, 0.25f, 4.0f);
	MulticastSpawnProjectile(Kind, SpawnLocation, SpawnRotation, TargetActor, ClampedSalvo, ClampedMult);
}

void UGearWeaponComponent::MulticastSpawnProjectile_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor,
	int32 SalvoCount,
	float DamageMultiplier)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UProjectilePoolSubsystem* Pool = World->GetSubsystem<UProjectilePoolSubsystem>();
	if (!Pool)
	{
		return;
	}

	const bool bIsMissile = (Kind == EProjectileKind::HomingMissile);
	const FVector RightVec = SpawnRotation.RotateVector(FVector::RightVector);
	const FVector UpVec = SpawnRotation.RotateVector(FVector::UpVector);

	for (int32 i = 0; i < SalvoCount; ++i)
	{
		const float CenteredIndex = static_cast<float>(i) - (static_cast<float>(SalvoCount - 1) * 0.5f);
		const FVector WingOffset = bIsMissile
			? (RightVec * (CenteredIndex * 75.f) - UpVec * 25.f)
			: FVector::ZeroVector;

		FRotator LaunchRot = SpawnRotation;
		if (bIsMissile && SalvoCount > 1)
		{
			LaunchRot.Yaw += CenteredIndex * 3.5f;
		}

		Pool->SpawnPooledProjectile(
			GetOwner(),
			FVector(SpawnLocation) + WingOffset,
			LaunchRot,
			Kind,
			bIsMissile ? MissileSpeed : StandardProjectileSpeed,
			(bIsMissile ? MissileDamage : StandardDamage) * DamageMultiplier,
			bIsMissile ? 4.8f : 1.7f,
			TargetActor,
			MissileTurnRate
		);
	}
}
