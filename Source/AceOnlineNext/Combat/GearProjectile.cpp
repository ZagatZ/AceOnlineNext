#include "Combat/GearProjectile.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "Audio/AceAudioSubsystem.h"
#include "Gear/GearPawn.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/DamageType.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AGearProjectile::AGearProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(48.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AGearProjectile::OnProjectileOverlap);
	RootComponent = CollisionSphere;

	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(RootComponent);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultSphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DefaultSphereMesh.Succeeded())
	{
		ProjectileMesh->SetStaticMesh(DefaultSphereMesh.Object);
	}

	TrailVFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailVFX"));
	TrailVFX->SetupAttachment(RootComponent);
	TrailVFX->bAutoActivate = false;

	SetActorHiddenInGame(true);
}

void AGearProjectile::ActivateProjectile(
	AActor* InInstigator,
	const FVector& SpawnLocation,
	const FRotator& SpawnRotation,
	EProjectileKind InKind,
	float InSpeed,
	float InDamage,
	float InMaxLifeSeconds,
	AActor* InHomingTarget,
	float InTurnRateDegPerSec)
{
	ShooterActor = InInstigator;
	Kind = InKind;
	Speed = InSpeed;
	Damage = InDamage;
	LifeRemaining = InMaxLifeSeconds;
	HomingTarget = InHomingTarget;
	HomingTurnRate = InTurnRateDegPerSec;
	bActiveInPool = true;

	// AceOnline Bawoo swirling launch-out phase (0.20s outward arc before snapping sharply onto target!)
	SwirlDelayRemaining = (Kind == EProjectileKind::HomingMissile) ? 0.20f : 0.f;
	ContrailTimer = 0.02f;

	if (!ProjectileMID && ProjectileMesh)
	{
		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			ProjectileMID = ProjectileMesh->CreateDynamicMaterialInstance(0, BaseMat);
		}
	}

	if (ProjectileMesh)
	{
		if (Kind == EProjectileKind::HomingMissile)
		{
			// Bright fiery glowing Bawoo missile bolt
			ProjectileMesh->SetRelativeScale3D(FVector(2.2f, 0.36f, 0.36f));
			if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.2f, 0.65f, 0.12f, 1.f));
		}
		else if (Kind == EProjectileKind::AirBomb)
		{
			// Heavy glowing B-Gear aerial carpet bomb
			ProjectileMesh->SetRelativeScale3D(FVector(1.8f, 0.85f, 0.85f));
			if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.5f, 0.22f, 0.08f, 1.f));
		}
		else
		{
			// Crisp stretched AceOnline laser-bolt tracer streak!
			bool bHeavyCannon = false;
			if (AGearPawn* ShooterGear = Cast<AGearPawn>(InInstigator))
			{
				bHeavyCannon = (ShooterGear->GetGearType() == EGearType::AGear);
			}

			if (bHeavyCannon)
			{
				ProjectileMesh->SetRelativeScale3D(FVector(8.5f, 0.24f, 0.24f));
				if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.2f, 1.15f, 0.15f, 1.f));
			}
			else
			{
				ProjectileMesh->SetRelativeScale3D(FVector(6.8f, 0.12f, 0.12f));
				if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.25f, 2.8f, 3.0f, 1.f));
			}
		}
	}

	if (Kind == EProjectileKind::HomingMissile && IsValid(InHomingTarget))
	{
		if (AGearPawn* TargetGear = Cast<AGearPawn>(InHomingTarget))
		{
			TargetGear->NotifyLocalMissileWarning();
		}
	}

	SetActorLocationAndRotation(SpawnLocation, SpawnRotation, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetActorTickEnabled(true);

	if (TrailVFX && TrailVFX->GetAsset())
	{
		TrailVFX->Activate(true);
	}
}

void AGearProjectile::DeactivateProjectile()
{
	bActiveInPool = false;
	HomingTarget.Reset();
	ShooterActor.Reset();

	SetActorTickEnabled(false);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorHiddenInGame(true);

	if (TrailVFX)
	{
		TrailVFX->DeactivateImmediate();
	}
}

void AGearProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bActiveInPool)
	{
		return;
	}

	LifeRemaining -= DeltaTime;
	if (LifeRemaining <= 0.f)
	{
		if (Kind == EProjectileKind::AirBomb)
		{
			HandleImpact(nullptr); // Air-burst carpet detonation!
		}
		else
		{
			DeactivateProjectile();
		}
		return;
	}

	// Pooled glowing missile/bomb contrail puffs so players clearly see swirling AceOnline arcs!
	if (Kind == EProjectileKind::HomingMissile || Kind == EProjectileKind::AirBomb)
	{
		ContrailTimer -= DeltaTime;
		if (ContrailTimer <= 0.f)
		{
			ContrailTimer = 0.055f;
			if (UWorld* World = GetWorld())
			{
				if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
				{
					const FLinearColor SmokeCol = (Kind == EProjectileKind::AirBomb)
						? FLinearColor(2.4f, 0.4f, 0.1f, 1.f)
						: FLinearColor(1.8f, 1.4f, 0.95f, 1.f);
					ExpPool->SpawnExplosion(GetActorLocation() - GetActorForwardVector() * 85.f, 0.72f, 0.26f, SmokeCol);
				}
			}
		}
	}

	// Two-phase AceOnline swirling missile homing guidance
	if (Kind == EProjectileKind::HomingMissile && HomingTarget.IsValid())
	{
		if (SwirlDelayRemaining > 0.f)
		{
			SwirlDelayRemaining -= DeltaTime;
		}
		else
		{
			// Evasive Barrel Roll breaks incoming homing missile lock!
			if (UGearFlightMovementComponent* TargetMove = HomingTarget->FindComponentByClass<UGearFlightMovementComponent>())
			{
				if (TargetMove->IsRolling())
				{
					HomingTarget.Reset();
				}
			}

			if (HomingTarget.IsValid())
			{
				const FVector ToTarget = (HomingTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
				const FRotator DesiredRot = ToTarget.Rotation();
				const FRotator NewRot = FMath::RInterpConstantTo(GetActorRotation(), DesiredRot, DeltaTime, HomingTurnRate);
				SetActorRotation(NewRot);

				// Proximity detonation fuse for crisp missile hits during high-speed dogfights
				if (FVector::DistSquared(GetActorLocation(), HomingTarget->GetActorLocation()) <= FMath::Square(240.f))
				{
					HandleImpact(HomingTarget.Get());
					return;
				}
			}
		}
	}

	const FVector DeltaMove = GetActorForwardVector() * Speed * DeltaTime;
	FHitResult Hit;
	AddActorWorldOffset(DeltaMove, true, &Hit);

	if (Hit.IsValidBlockingHit())
	{
		HandleImpact(Hit.GetActor());
	}
}

void AGearProjectile::OnProjectileOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!bActiveInPool || !OtherActor || OtherActor == ShooterActor.Get() || OtherActor == this)
	{
		return;
	}

	HandleImpact(OtherActor);
}

void AGearProjectile::HandleImpact(AActor* DirectHitActor)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		DeactivateProjectile();
		return;
	}

	const bool bIsMissile = (Kind == EProjectileKind::HomingMissile);
	const bool bIsBomb = (Kind == EProjectileKind::AirBomb);

	// Pooled impact explosion visual
	if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
	{
		const float BlastScale = bIsBomb ? 9.5f : (bIsMissile ? 4.2f : 1.15f);
		const float BlastDur   = bIsBomb ? 0.75f : (bIsMissile ? 0.45f : 0.18f);
		const FLinearColor BlastCol = bIsBomb
			? FLinearColor(3.4f, 0.35f, 0.08f, 1.f)
			: (bIsMissile ? FLinearColor(2.9f, 0.65f, 0.12f, 1.f) : FLinearColor(0.35f, 2.2f, 2.8f, 1.f));

		ExpPool->SpawnExplosion(GetActorLocation(), BlastScale, BlastDur, BlastCol);
	}

	// Synthesized explosion sound for missiles/bombs near local player
	if (bIsMissile || bIsBomb)
	{
		if (UAceAudioSubsystem* Audio = World->GetSubsystem<UAceAudioSubsystem>())
		{
			Audio->PlaySfx(EAceSfxType::Explosion, bIsBomb ? 0.52f : 0.32f, FMath::FRandRange(0.85f, 1.15f));
		}
	}

	// Authoritative server damage (Direct Hit + AceOnline Area Splash for Missiles & Air Bombs!)
	if (World->GetNetMode() != NM_Client)
	{
		AController* InstigatorController = nullptr;
		if (APawn* ShooterPawn = Cast<APawn>(ShooterActor.Get()))
		{
			InstigatorController = ShooterPawn->GetController();
		}

		float AppliedTotal = 0.f;
		if (IsValid(DirectHitActor) && DirectHitActor != ShooterActor.Get())
		{
			AppliedTotal += UGameplayStatics::ApplyDamage(DirectHitActor, Damage, InstigatorController, ShooterActor.Get(), UDamageType::StaticClass());
		}

		// Splash damage for Advanced Missiles & B-Gear Air Bombing
		if (bIsMissile || bIsBomb)
		{
			TArray<AActor*> Ignored;
			Ignored.Add(this);
			if (IsValid(ShooterActor.Get())) Ignored.Add(ShooterActor.Get());
			if (IsValid(DirectHitActor)) Ignored.Add(DirectHitActor);

			const float SplashRadius = bIsBomb ? 1100.f : 420.f;
			UGameplayStatics::ApplyRadialDamage(
				World,
				bIsBomb ? Damage : (Damage * 0.65f),
				GetActorLocation(),
				SplashRadius,
				UDamageType::StaticClass(),
				Ignored,
				ShooterActor.Get(),
				InstigatorController,
				false
			);
		}

		if (AppliedTotal > 0.f)
		{
			if (AGearPawn* ShooterGear = Cast<AGearPawn>(ShooterActor.Get()))
			{
				ShooterGear->ClientNotifyHitConfirm();
			}
		}
	}

	DeactivateProjectile();
}
