#include "World/AcePvEMob.h"
#include "Gear/GearPawn.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "Combat/GearEquipmentComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAcePvEMob::AAcePvEMob()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	NetUpdateFrequency = 15.f;

	MobCollision = CreateDefaultSubobject<USphereComponent>(TEXT("MobCollision"));
	MobCollision->InitSphereRadius(180.f);
	MobCollision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = MobCollision;

	CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
	CoreMesh->SetupAttachment(RootComponent);
	CoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WingRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WingRingMesh"));
	WingRingMesh->SetupAttachment(RootComponent);
	WingRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (SphereMesh.Succeeded())
	{
		CoreMesh->SetStaticMesh(SphereMesh.Object);
		CoreMesh->SetRelativeScale3D(FVector(2.2f, 2.2f, 1.8f));
	}
	if (CubeMesh.Succeeded())
	{
		WingRingMesh->SetStaticMesh(CubeMesh.Object);
		WingRingMesh->SetRelativeScale3D(FVector(0.9f, 4.4f, 0.35f));
	}
}

void AAcePvEMob::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAcePvEMob, MobName);
	DOREPLIFETIME(AAcePvEMob, MobLevel);
	DOREPLIFETIME(AAcePvEMob, bIsBoss);
	DOREPLIFETIME(AAcePvEMob, MaxHealth);
	DOREPLIFETIME(AAcePvEMob, CurrentHealth);
	DOREPLIFETIME(AAcePvEMob, bIsDead);
}

void AAcePvEMob::BeginPlay()
{
	Super::BeginPlay();
	if (PatrolCenter.IsNearlyZero())
	{
		PatrolCenter = GetActorLocation();
	}
	OrbitAngle = FMath::FRandRange(0.f, 2.f * PI);
	ApplyMobVisuals();
}

void AAcePvEMob::InitializeMob(const FString& InName, int32 InLevel, bool bInIsBoss, const FVector& InPatrolCenter)
{
	MobName = InName;
	MobLevel = InLevel;
	bIsBoss = bInIsBoss;
	PatrolCenter = InPatrolCenter;
	OrbitRadius = bIsBoss ? 3200.f : FMath::FRandRange(1800.f, 3400.f);
	MaxHealth = bIsBoss ? 4800.f : (520.f + InLevel * 95.f);
	CurrentHealth = MaxHealth;
	ApplyMobVisuals();
}

void AAcePvEMob::OnRep_IsBoss()
{
	ApplyMobVisuals();
}

void AAcePvEMob::ApplyMobVisuals()
{
	const float Scale = bIsBoss ? 2.4f : 1.15f;
	SetActorScale3D(FVector(Scale));

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		const FLinearColor CoreCol = bIsBoss ? FLinearColor(2.2f, 0.25f, 1.4f, 1.f) : FLinearColor(1.6f, 0.95f, 0.12f, 1.f);
		const FLinearColor WingCol = bIsBoss ? FLinearColor(0.35f, 0.08f, 0.45f, 1.f) : FLinearColor(0.28f, 0.25f, 0.14f, 1.f);

		if (UMaterialInstanceDynamic* CoreMID = CoreMesh->CreateDynamicMaterialInstance(0, BaseMat))
		{
			CoreMID->SetVectorParameterValue(TEXT("Color"), CoreCol);
		}
		if (UMaterialInstanceDynamic* WingMID = WingRingMesh->CreateDynamicMaterialInstance(0, BaseMat))
		{
			WingMID->SetVectorParameterValue(TEXT("Color"), WingCol);
		}
	}
}

void AAcePvEMob::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead || !HasAuthority())
	{
		return;
	}

	// Smooth aerial patrol orbit (easy & fun to lock onto like AceOnline Tylent / Reynard mobs!)
	const float AngularSpeed = bIsBoss ? 0.28f : 0.48f;
	OrbitAngle += AngularSpeed * DeltaTime;

	const FVector DesiredPos = PatrolCenter + FVector(
		FMath::Cos(OrbitAngle) * OrbitRadius,
		FMath::Sin(OrbitAngle) * OrbitRadius,
		FMath::Sin(OrbitAngle * 2.f) * 350.f
	);

	const FVector ToPos = DesiredPos - GetActorLocation();
	const FVector NewLoc = FMath::VInterpConstantTo(GetActorLocation(), DesiredPos, DeltaTime, bIsBoss ? 1400.f : 1900.f);
	const FRotator NewRot = FMath::RInterpTo(GetActorRotation(), ToPos.GetSafeNormal().Rotation(), DeltaTime, 3.5f);
	SetActorLocationAndRotation(NewLoc, NewRot);

	// Return fire at aggro target if alive & outside Safe Zone
	if (AggroTarget.IsValid())
	{
		AGearPawn* TargetGear = Cast<AGearPawn>(AggroTarget.Get());
		if (!IsValid(TargetGear) || TargetGear->IsDead() || TargetGear->IsInSafeZone())
		{
			AggroTarget.Reset();
		}
		else
		{
			FireCooldown -= DeltaTime;
			const float DistSq = FVector::DistSquared(GetActorLocation(), TargetGear->GetActorLocation());
			if (FireCooldown <= 0.f && DistSq < FMath::Square(26000.f))
			{
				if (UProjectilePoolSubsystem* Pool = GetWorld()->GetSubsystem<UProjectilePoolSubsystem>())
				{
					const FRotator AimRot = (TargetGear->GetActorLocation() - GetActorLocation()).Rotation();
					Pool->SpawnPooledProjectile(
						this,
						GetActorLocation() + AimRot.Vector() * 240.f,
						AimRot,
						bIsBoss ? EProjectileKind::HomingMissile : EProjectileKind::StandardBullet,
						bIsBoss ? 10500.f : 13500.f,
						bIsBoss ? 95.f : 42.f,
						3.5f,
						bIsBoss ? TargetGear : nullptr,
						175.f
					);
				}
				FireCooldown = bIsBoss ? 1.8f : 2.6f;
			}
		}
	}
}

float AAcePvEMob::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	if (IsValid(DamageCauser))
	{
		AggroTarget = DamageCauser;
	}

	// AceOnline RPG Critical roll against PvE mobs
	bool bCrit = (FMath::FRand() < 0.18f);
	const float FinalDmg = bCrit ? (DamageAmount * 1.75f) : DamageAmount;
	CurrentHealth = FMath::Max(0.f, CurrentHealth - FinalDmg);

	// Pop crisp floating damage number on attacker's HUD!
	if (AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser))
	{
		AttackerGear->ClientSpawnFloatingDamage(
			GetActorLocation() + FVector(0.f, 0.f, 160.f),
			FMath::RoundToInt(FinalDmg),
			bCrit ? EAceHitFlag::Critical : EAceHitFlag::EnergyHit
		);
	}

	if (CurrentHealth <= 0.f)
	{
		bIsDead = true;
		AggroTarget.Reset();
		OnRep_IsDead();

		// Classic AceOnline PvE Drop: XP + SPI + Boss Protect Card drop!
		if (AGearPawn* KillerGear = Cast<AGearPawn>(DamageCauser))
		{
			const int32 RewardXP  = bIsBoss ? 1200 : (180 + MobLevel * 35);
			const int32 RewardSPI = bIsBoss ? 1600 : (150 + MobLevel * 40);
			KillerGear->AwardCombatRewards(RewardXP, RewardSPI, true);

			if (bIsBoss && KillerGear->GetEquipmentComponent())
			{
				KillerGear->GetEquipmentComponent()->GrantBonusLoot(2, 1); // +2 Kits & +1 Protect Card!
				KillerGear->ClientNotifyCombatEvent(
					FString::Printf(TEXT("BOSS DROP [%s]: +1 Protect Card & +2 Repair Kits!"), *MobName),
					FLinearColor(1.f, 0.45f, 1.f, 1.f)
				);
			}
		}

		// Respawn mob cleanly after 12s (25s for Boss)
		FTimerHandle RespawnHandle;
		GetWorldTimerManager().SetTimer(RespawnHandle, this, &AAcePvEMob::RespawnMob, bIsBoss ? 25.f : 12.f, false);
	}

	return FinalDmg;
}

void AAcePvEMob::RespawnMob()
{
	CurrentHealth = MaxHealth;
	bIsDead = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

void AAcePvEMob::OnRep_IsDead()
{
	if (bIsDead)
	{
		if (UWorld* World = GetWorld())
		{
			if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
			{
				ExpPool->SpawnExplosion(GetActorLocation(), bIsBoss ? 14.f : 6.f, bIsBoss ? 1.1f : 0.65f, FLinearColor(2.8f, 0.75f, 0.15f, 1.f));
			}
		}
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	else
	{
		SetActorHiddenInGame(false);
		SetActorEnableCollision(true);
	}
}
