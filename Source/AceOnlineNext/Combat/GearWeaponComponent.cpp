#include "Combat/GearWeaponComponent.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Audio/AceAudioSubsystem.h"
#include "Gear/GearPawn.h"
#include "Core/AcePlayerController.h"
#include "World/AceMothership.h"
#include "World/AceStrategicPoint.h"
#include "World/AcePvEMob.h"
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

void UGearWeaponComponent::SetSkillBuffs(float InFireRateMultiplier, float InDamageMultiplier, float InMissileCooldownMultiplier)
{
	SkillFireRateMult = FMath::Clamp(InFireRateMultiplier, 0.25f, 3.0f);
	SkillDamageMult = FMath::Clamp(InDamageMultiplier, 0.25f, 3.0f);
	SkillMissileCdMult = FMath::Clamp(InMissileCooldownMultiplier, 0.15f, 2.0f);
}

void UGearWeaponComponent::SetLoadoutBonuses(float InStdDmg, float InStdFireRate, float InStdHeat, float InAdvDmg, int32 InBonusSalvo, float InLockRangeMult)
{
	EquipStdDmgMult = FMath::Clamp(InStdDmg, 0.5f, 5.0f);
	EquipStdFireRateMult = FMath::Clamp(InStdFireRate, 0.5f, 3.0f);
	EquipStdHeatMult = FMath::Clamp(InStdHeat, 0.3f, 2.0f);
	EquipAdvDmgMult = FMath::Clamp(InAdvDmg, 0.5f, 5.0f);
	EquipBonusSalvo = FMath::Clamp(InBonusSalvo, 0, 3);
	EquipLockRangeMult = FMath::Clamp(InLockRangeMult, 0.5f, 2.0f);
}

void UGearWeaponComponent::SetStandardFireActive(bool bActive)
{
	bStandardFireActive = bActive;
}

void UGearWeaponComponent::FireAdvancedWeapon()
{
	if (AdvancedCooldownRemaining > 0.f || PendingVolleyPairs > 0)
	{
		return;
	}

	// Queue staggered AceOnline Bawoo / Hawky volley (e.g. 2x2 = 4 missiles, 3x2 = 6 missiles!)
	PendingVolleyPairs = FMath::Clamp(MissileSalvoCount + EquipBonusSalvo, 1, 4);
	VolleyPairTimer = 0.f;
	bPendingVolleyIsAirBomb = false;
	PendingVolleyDamageMult = BaseMissileDamageMult * SkillDamageMult * AttackStatMult * EquipAdvDmgMult * FormationAttackMult;
	PendingVolleyTarget = LockedTarget;

	const float EffCd = FMath::Max(0.22f, AdvancedCooldown * SkillMissileCdMult);
	AdvancedCooldownRemaining = EffCd;
}

void UGearWeaponComponent::FireAirBombingSalvo()
{
	// B-Gear authentic Air Bombing: 4 rapid staggered pairs (8 heavy aerial bombs fanning forward/down!)
	PendingVolleyPairs = 4;
	VolleyPairTimer = 0.f;
	bPendingVolleyIsAirBomb = true;
	PendingVolleyDamageMult = BaseMissileDamageMult * 1.65f * AttackStatMult * EquipAdvDmgMult * FormationAttackMult;
	PendingVolleyTarget.Reset();
}

void UGearWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (StandardCooldownRemaining > 0.f) StandardCooldownRemaining = FMath::Max(0.f, StandardCooldownRemaining - DeltaTime);
	if (AdvancedCooldownRemaining > 0.f) AdvancedCooldownRemaining = FMath::Max(0.f, AdvancedCooldownRemaining - DeltaTime);

	// Standard Weapon cooling & overheat recovery
	if (!bStandardFireActive || bOverheated)
	{
		const float EffectiveCool = bOverheated ? (CoolRatePerSec * 1.18f) : CoolRatePerSec;
		StandardHeat = FMath::Max(0.f, StandardHeat - EffectiveCool * DeltaTime);
		if (bOverheated && StandardHeat <= 20.f)
		{
			bOverheated = false;
		}
	}

	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || OwnerGear->IsDead() || OwnerGear->IsLanded())
	{
		PendingVolleyPairs = 0;
		return;
	}

	const bool bCanControlFire = OwnerGear->IsLocallyControlled() || (OwnerGear->HasAuthority() && !OwnerGear->IsPlayerControlled());
	if (!bCanControlFire)
	{
		return;
	}

	// Process staggered swirling missile / air-bombing volley queue (0.07s between pairs!)
	if (PendingVolleyPairs > 0)
	{
		VolleyPairTimer -= DeltaTime;
		if (VolleyPairTimer <= 0.f)
		{
			FireStaggeredVolleyPair();
			--PendingVolleyPairs;
			VolleyPairTimer = bPendingVolleyIsAirBomb ? 0.085f : 0.068f;
		}
	}

	// Cursor-based soft lock scan at 12 Hz for player-controlled Gears
	if (OwnerGear->IsLocallyControlled())
	{
		LockScanTimer -= DeltaTime;
		if (LockScanTimer <= 0.f)
		{
			UpdateTargetLock(DeltaTime);
			LockScanTimer = 0.085f;
		}
	}

	if (bStandardFireActive && !bOverheated && StandardCooldownRemaining <= 0.f)
	{
		FireStandardTrackedShot();
		StandardCooldownRemaining = StandardFireInterval / (SkillFireRateMult * EquipStdFireRateMult);

		StandardHeat += HeatPerShot * EquipStdHeatMult;
		if (StandardHeat >= 100.f)
		{
			StandardHeat = 100.f;
			bOverheated = true;
		}
	}
}

void UGearWeaponComponent::GetCursorAimRay(FVector& OutOrigin, FVector& OutDir) const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		OutOrigin = FVector::ZeroVector;
		OutDir = FVector::ForwardVector;
		return;
	}

	if (APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (AAcePlayerController* AcePC = Cast<AAcePlayerController>(OwnerPawn->GetController()))
		{
			int32 SizeX = 0, SizeY = 0;
			AcePC->GetViewportSize(SizeX, SizeY);
			if (SizeX > 0 && SizeY > 0)
			{
				const FVector2D CursorNorm = AcePC->GetVirtualCursor();
				const float ScreenX = SizeX * 0.5f + CursorNorm.X * (SizeX * 0.48f);
				const float ScreenY = SizeY * 0.5f - CursorNorm.Y * (SizeY * 0.48f);

				FVector WorldOrigin, WorldDir;
				if (AcePC->DeprojectScreenPositionToWorld(ScreenX, ScreenY, WorldOrigin, WorldDir))
				{
					OutOrigin = WorldOrigin;
					OutDir = WorldDir.GetSafeNormal();
					return;
				}
			}
		}
	}

	OutOrigin = OwnerActor->GetActorLocation();
	OutDir = OwnerActor->GetActorForwardVector();
}

void UGearWeaponComponent::CycleNextTarget()
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerGear || !World)
	{
		return;
	}

	const FVector MyLoc = OwnerGear->GetActorLocation();
	const float MaxRangeSq = FMath::Square(LockOnMaxRange * EquipLockRangeMult);
	TArray<AActor*> Candidates;

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* G = *It;
		if (IsValid(G) && G != OwnerGear && !G->IsDead() && G->GetFaction() != OwnerGear->GetFaction() && FVector::DistSquared(MyLoc, G->GetActorLocation()) <= MaxRangeSq)
		{
			Candidates.Add(G);
		}
	}
	for (TActorIterator<AAcePvEMob> It(World); It; ++It)
	{
		AAcePvEMob* M = *It;
		if (IsValid(M) && !M->IsDead() && FVector::DistSquared(MyLoc, M->GetActorLocation()) <= MaxRangeSq)
		{
			Candidates.Add(M);
		}
	}
	for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
	{
		AAceStrategicPoint* T = *It;
		if (IsValid(T) && !T->IsDestroyed() && T->GetFaction() != OwnerGear->GetFaction() && FVector::DistSquared(MyLoc, T->GetActorLocation()) <= MaxRangeSq * 1.4f)
		{
			Candidates.Add(T);
		}
	}
	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* S = *It;
		if (IsValid(S) && !S->IsDestroyed() && S->GetFaction() != OwnerGear->GetFaction() && FVector::DistSquared(MyLoc, S->GetActorLocation()) <= MaxRangeSq * 1.8f)
		{
			Candidates.Add(S);
		}
	}

	if (Candidates.Num() == 0)
	{
		LockedTarget.Reset();
		return;
	}

	const int32 CurIdx = Candidates.IndexOfByKey(LockedTarget.Get());
	LockedTarget = Candidates[(CurIdx + 1) % Candidates.Num()];

	if (UAceAudioSubsystem* Audio = World->GetSubsystem<UAceAudioSubsystem>())
	{
		Audio->PlaySfx(EAceSfxType::LockOnBeep, 0.35f, 1.05f);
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

	FVector RayOrigin, RayDir;
	GetCursorAimRay(RayOrigin, RayDir);

	const FVector MyLoc = OwnerGear->GetActorLocation();
	const float CosMaxAngle = FMath::Cos(FMath::DegreesToRadians(LockOnHalfAngleDeg));
	const float EffectiveRange = LockOnMaxRange * EquipLockRangeMult;

	AActor* BestTarget = nullptr;
	float BestScore = -1.f;

	auto EvaluateCandidate = [&](AActor* Candidate, float RangeScale)
	{
		const FVector CandLoc = Candidate->GetActorLocation();
		const float DistSq = FVector::DistSquared(MyLoc, CandLoc);
		if (DistSq > FMath::Square(EffectiveRange * RangeScale) || DistSq < 1.f)
		{
			return;
		}

		// Score alignment directly against the player's FREE MOUSE CURSOR ray!
		const FVector ToCandFromCam = (CandLoc - RayOrigin).GetSafeNormal();
		const float Dot = FVector::DotProduct(RayDir, ToCandFromCam);
		if (Dot >= CosMaxAngle && Dot > BestScore)
		{
			BestScore = Dot;
			BestTarget = Candidate;
		}
	};

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* C = *It;
		if (IsValid(C) && C != OwnerGear && !C->IsDead() && (C->GetFaction() == EFactionType::Neutral || C->GetFaction() != OwnerGear->GetFaction()))
		{
			EvaluateCandidate(C, 1.0f);
		}
	}

	for (TActorIterator<AAcePvEMob> It(World); It; ++It)
	{
		AAcePvEMob* M = *It;
		if (IsValid(M) && !M->IsDead())
		{
			EvaluateCandidate(M, 1.0f);
		}
	}

	for (TActorIterator<AAceStrategicPoint> It(World); It; ++It)
	{
		AAceStrategicPoint* T = *It;
		if (IsValid(T) && !T->IsDestroyed() && T->GetFaction() != OwnerGear->GetFaction())
		{
			EvaluateCandidate(T, 1.25f);
		}
	}

	for (TActorIterator<AAceMothership> It(World); It; ++It)
	{
		AAceMothership* S = *It;
		if (IsValid(S) && !S->IsDestroyed() && S->GetFaction() != OwnerGear->GetFaction())
		{
			EvaluateCandidate(S, 1.55f);
		}
	}

	LockedTarget = BestTarget;

	// Classic AceOnline target lock ping when acquiring a new enemy!
	if (LockedTarget.IsValid() && LockedTarget != PreviousLockedTarget)
	{
		if (UAceAudioSubsystem* Audio = World->GetSubsystem<UAceAudioSubsystem>())
		{
			Audio->PlaySfx(EAceSfxType::LockOnBeep, 0.30f, 1.0f);
		}
	}
	PreviousLockedTarget = LockedTarget;
}

void UGearWeaponComponent::FireStandardTrackedShot()
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear)
	{
		return;
	}

	// Alternating twin-wing / twin-nose laser cannons
	bAlternateWing = !bAlternateWing;
	const float SideSign = bAlternateWing ? 1.f : -1.f;
	const FVector MuzzleLoc = OwnerGear->GetActorLocation()
		+ OwnerGear->GetActorForwardVector() * 190.f
		+ OwnerGear->GetActorRightVector() * (SideSign * 65.f);

	// Authentic AceOnline Standard Weapon Auto-Lead Tracking onto locked enemy under cursor!
	FVector AimDir = OwnerGear->GetActorForwardVector();
	if (LockedTarget.IsValid())
	{
		const FVector TargetLoc = LockedTarget->GetActorLocation();
		const float Dist = FVector::Dist(MuzzleLoc, TargetLoc);
		const float TimeToHit = Dist / FMath::Max(1.f, StandardProjectileSpeed);
		const FVector LeadPos = TargetLoc + LockedTarget->GetVelocity() * (TimeToHit * 0.92f);
		const FVector ToLead = (LeadPos - MuzzleLoc).GetSafeNormal();

		// Auto-track if within generous 42 deg forward combat cone
		if (FVector::DotProduct(OwnerGear->GetActorForwardVector(), ToLead) > 0.74f)
		{
			AimDir = ToLead;
		}
	}
	else if (OwnerGear->IsLocallyControlled())
	{
		// Aim directly toward the free mouse cursor point at 300m when firing unlocked
		FVector RayOrigin, RayDir;
		GetCursorAimRay(RayOrigin, RayDir);
		const FVector CursorFarPoint = RayOrigin + RayDir * 30000.f;
		const FVector ToCursor = (CursorFarPoint - MuzzleLoc).GetSafeNormal();
		if (FVector::DotProduct(OwnerGear->GetActorForwardVector(), ToCursor) > 0.72f)
		{
			AimDir = ToCursor;
		}
	}

	// Tiny authentic Vulcan spread
	FRotator ShotRot = AimDir.Rotation();
	ShotRot.Pitch += FMath::FRandRange(-0.45f, 0.45f);
	ShotRot.Yaw   += FMath::FRandRange(-0.45f, 0.45f);

	const float TotalMult = BaseStandardDamageMult * SkillDamageMult * AttackStatMult * EquipStdDmgMult * FormationAttackMult;

	if (OwnerGear->IsLocallyControlled())
	{
		if (UAceAudioSubsystem* Audio = GetWorld() ? GetWorld()->GetSubsystem<UAceAudioSubsystem>() : nullptr)
		{
			const EAceSfxType Sfx = (OwnerGear->GetGearType() == EGearType::AGear) ? EAceSfxType::HeavyCannon : EAceSfxType::StandardLaser;
			Audio->PlaySfx(Sfx, 0.28f, FMath::FRandRange(0.95f, 1.08f));
		}
	}

	if (OwnerGear->HasAuthority())
	{
		MulticastSpawnSingleShot(EProjectileKind::StandardBullet, MuzzleLoc, ShotRot, nullptr, TotalMult);
	}
	else
	{
		ServerFireSingleShot(EProjectileKind::StandardBullet, MuzzleLoc, ShotRot, nullptr, TotalMult);
	}
}

void UGearWeaponComponent::FireStaggeredVolleyPair()
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear)
	{
		return;
	}

	const FVector Forward = OwnerGear->GetActorForwardVector();
	const FVector Right = OwnerGear->GetActorRightVector();
	const FVector Up = OwnerGear->GetActorUpVector();
	const FRotator BaseRot = OwnerGear->GetActorRotation();

	const EProjectileKind Kind = bPendingVolleyIsAirBomb ? EProjectileKind::AirBomb : EProjectileKind::HomingMissile;
	AActor* Target = bPendingVolleyIsAirBomb ? nullptr : PendingVolleyTarget.Get();

	if (OwnerGear->IsLocallyControlled())
	{
		if (UAceAudioSubsystem* Audio = GetWorld() ? GetWorld()->GetSubsystem<UAceAudioSubsystem>() : nullptr)
		{
			Audio->PlaySfx(EAceSfxType::MissileLaunch, 0.36f, FMath::FRandRange(0.92f, 1.12f));
		}
	}

	// Launch a symmetric Left + Right wing pair with dramatic AceOnline swirling outward launch angle!
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const FVector MuzzleLoc = OwnerGear->GetActorLocation() + Forward * 130.f + Right * (Side * 105.f) - Up * 25.f;
		FRotator LaunchRot = BaseRot;

		if (bPendingVolleyIsAirBomb)
		{
			// Fan downward/outward in an explosive bombing carpet
			LaunchRot.Yaw   += Side * FMath::FRandRange(8.f, 22.f);
			LaunchRot.Pitch += FMath::FRandRange(-24.f, -6.f);
		}
		else
		{
			// Iconic AceOnline Bawoo outward swirl arc before homing snaps onto target!
			LaunchRot.Yaw   += Side * FMath::FRandRange(22.f, 34.f);
			LaunchRot.Pitch += FMath::FRandRange(-12.f, 16.f);
		}

		if (OwnerGear->HasAuthority())
		{
			MulticastSpawnSingleShot(Kind, MuzzleLoc, LaunchRot, Target, PendingVolleyDamageMult);
		}
		else
		{
			ServerFireSingleShot(Kind, MuzzleLoc, LaunchRot, Target, PendingVolleyDamageMult);
		}
	}
}

void UGearWeaponComponent::ServerFireSingleShot_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor,
	float DamageMultiplier)
{
	const float ClampedMult = FMath::Clamp(DamageMultiplier, 0.25f, 8.0f);
	MulticastSpawnSingleShot(Kind, SpawnLocation, SpawnRotation, TargetActor, ClampedMult);
}

void UGearWeaponComponent::MulticastSpawnSingleShot_Implementation(
	EProjectileKind Kind,
	FVector_NetQuantize SpawnLocation,
	FRotator SpawnRotation,
	AActor* TargetActor,
	float DamageMultiplier)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UProjectilePoolSubsystem* Pool = World->GetSubsystem<UProjectilePoolSubsystem>())
	{
		const bool bMissile = (Kind == EProjectileKind::HomingMissile);
		const bool bBomb    = (Kind == EProjectileKind::AirBomb);
		const float ProjSpeed = bBomb ? 9200.f : (bMissile ? MissileSpeed : StandardProjectileSpeed);
		const float BaseDmg   = bBomb ? (MissileDamage * 1.45f) : (bMissile ? MissileDamage : StandardDamage);
		const float LifeSec   = bBomb ? 2.4f : (bMissile ? 4.8f : 1.5f);

		Pool->SpawnPooledProjectile(
			GetOwner(),
			SpawnLocation,
			SpawnRotation,
			Kind,
			ProjSpeed,
			BaseDmg * DamageMultiplier,
			LifeSec,
			TargetActor,
			MissileTurnRate
		);
	}
}
