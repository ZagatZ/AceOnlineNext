#include "Combat/GearProjectile.h"
#include "Combat/ExplosionPoolSubsystem.h"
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

AGearProjectile::AGearProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false; // Projectiles are spawned locally via lightweight RPCs + validated on server

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(30.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AGearProjectile::OnProjectileOverlap);
	RootComponent = CollisionSphere;

	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(RootComponent);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultSphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DefaultSphereMesh.Succeeded())
	{
		ProjectileMesh->SetStaticMesh(DefaultSphereMesh.Object);
		ProjectileMesh->SetRelativeScale3D(FVector(0.55f, 0.16f, 0.16f));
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

	// Visual distinction between rapid-fire tracer rounds and homing missiles (zero per-shot allocation)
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
			ProjectileMesh->SetRelativeScale3D(FVector(1.3f, 0.34f, 0.34f));
			if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(2.5f, 0.45f, 0.08f, 1.f));
		}
		else
		{
			ProjectileMesh->SetRelativeScale3D(FVector(0.75f, 0.14f, 0.14f));
			if (ProjectileMID) ProjectileMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 2.2f, 2.5f, 1.f));
		}
	}

	// Alert target Gear if a homing missile locks onto them (AceOnline MISSILE WARNING!)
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
		DeactivateProjectile();
		return;
	}

	// Homing guidance for Advanced Weapons (Lock-On Missiles)
	if (Kind == EProjectileKind::HomingMissile && HomingTarget.IsValid())
	{
		// Authentic AceOnline mechanic: evasive Barrel Roll shakes off incoming homing missiles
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
		}
	}

	const FVector DeltaMove = GetActorForwardVector() * Speed * DeltaTime;
	FHitResult Hit;
	AddActorWorldOffset(DeltaMove, true, &Hit);

	if (Hit.IsValidBlockingHit())
	{
		if (UWorld* World = GetWorld())
		{
			if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
			{
				const bool bMissile = (Kind == EProjectileKind::HomingMissile);
				ExpPool->SpawnExplosion(
					GetActorLocation(),
					bMissile ? 3.2f : 1.0f,
					bMissile ? 0.45f : 0.2f,
					bMissile ? FLinearColor(2.8f, 0.55f, 0.1f, 1.f) : FLinearColor(0.35f, 2.0f, 2.5f, 1.f)
				);
			}

			if (AActor* HitActor = Hit.GetActor())
			{
				if (HitActor != ShooterActor.Get() && World->GetNetMode() != NM_Client)
				{
					AController* InstigatorController = nullptr;
					if (APawn* ShooterPawn = Cast<APawn>(ShooterActor.Get()))
					{
						InstigatorController = ShooterPawn->GetController();
					}
					const float Applied = UGameplayStatics::ApplyDamage(HitActor, Damage, InstigatorController, ShooterActor.Get(), UDamageType::StaticClass());
					if (Applied > 0.f)
					{
						if (AGearPawn* ShooterGear = Cast<AGearPawn>(ShooterActor.Get()))
						{
							ShooterGear->ClientNotifyHitConfirm();
						}
					}
				}
			}
		}
		DeactivateProjectile();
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

	if (UWorld* World = GetWorld())
	{
		if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
		{
			const bool bMissile = (Kind == EProjectileKind::HomingMissile);
			ExpPool->SpawnExplosion(
				GetActorLocation(),
				bMissile ? 3.4f : 1.1f,
				bMissile ? 0.45f : 0.22f,
				bMissile ? FLinearColor(2.8f, 0.55f, 0.1f, 1.f) : FLinearColor(0.35f, 2.0f, 2.5f, 1.f)
			);
		}

		// Apply authoritative damage only on the server
		if (World->GetNetMode() != NM_Client)
		{
			AController* InstigatorController = nullptr;
			if (APawn* ShooterPawn = Cast<APawn>(ShooterActor.Get()))
			{
				InstigatorController = ShooterPawn->GetController();
			}

			const float Applied = UGameplayStatics::ApplyDamage(OtherActor, Damage, InstigatorController, ShooterActor.Get(), UDamageType::StaticClass());
			if (Applied > 0.f)
			{
				if (AGearPawn* ShooterGear = Cast<AGearPawn>(ShooterActor.Get()))
				{
					ShooterGear->ClientNotifyHitConfirm();
				}
			}
		}
	}

	DeactivateProjectile();
}
