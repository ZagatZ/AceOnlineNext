#include "Combat/GearProjectile.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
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
	CollisionSphere->InitSphereRadius(22.f);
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
		ProjectileMesh->SetRelativeScale3D(FVector(0.35f, 0.15f, 0.15f));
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

	// Apply authoritative damage only on the server
	if (GetWorld() && GetWorld()->GetNetMode() != NM_Client)
	{
		AController* InstigatorController = nullptr;
		if (APawn* ShooterPawn = Cast<APawn>(ShooterActor.Get()))
		{
			InstigatorController = ShooterPawn->GetController();
		}

		UGameplayStatics::ApplyDamage(OtherActor, Damage, InstigatorController, ShooterActor.Get(), UDamageType::StaticClass());
	}

	DeactivateProjectile();
}
