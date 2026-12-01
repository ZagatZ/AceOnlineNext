#include "World/AceMothership.h"
#include "Gear/GearPawn.h"
#include "Combat/ProjectilePoolSubsystem.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "Core/AceGameMode.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAceMothership::AAceMothership()
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	bAlwaysRelevant = true; // Motherships are always visible & tracked across the entire war zone
	NetUpdateFrequency = 10.f;

	HullCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("HullCollision"));
	HullCollision->InitBoxExtent(FVector(1800.f, 950.f, 450.f));
	HullCollision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = HullCollision;

	MainHullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainHullMesh"));
	MainHullMesh->SetupAttachment(RootComponent);
	MainHullMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
	BridgeMesh->SetupAttachment(RootComponent);
	BridgeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PortWingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortWingMesh"));
	PortWingMesh->SetupAttachment(RootComponent);
	PortWingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	StarboardWingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StarboardWingMesh"));
	StarboardWingMesh->SetupAttachment(RootComponent);
	StarboardWingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EnergyCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnergyCoreMesh"));
	EnergyCoreMesh->SetupAttachment(RootComponent);
	EnergyCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	if (CubeMesh.Succeeded())
	{
		// Dreadnought fuselage
		MainHullMesh->SetStaticMesh(CubeMesh.Object);
		MainHullMesh->SetRelativeScale3D(FVector(34.f, 10.f, 5.5f));

		// Command bridge tower
		BridgeMesh->SetStaticMesh(CubeMesh.Object);
		BridgeMesh->SetRelativeLocation(FVector(-650.f, 0.f, 480.f));
		BridgeMesh->SetRelativeScale3D(FVector(7.5f, 4.5f, 5.0f));

		// Port & Starboard flight decks / armor wings
		PortWingMesh->SetStaticMesh(CubeMesh.Object);
		PortWingMesh->SetRelativeLocation(FVector(150.f, -1050.f, -40.f));
		PortWingMesh->SetRelativeRotation(FRotator(0.f, 18.f, -6.f));
		PortWingMesh->SetRelativeScale3D(FVector(18.f, 11.f, 1.8f));

		StarboardWingMesh->SetStaticMesh(CubeMesh.Object);
		StarboardWingMesh->SetRelativeLocation(FVector(150.f, 1050.f, -40.f));
		StarboardWingMesh->SetRelativeRotation(FRotator(0.f, -18.f, 6.f));
		StarboardWingMesh->SetRelativeScale3D(FVector(18.f, 11.f, 1.8f));
	}

	if (SphereMesh.Succeeded())
	{
		EnergyCoreMesh->SetStaticMesh(SphereMesh.Object);
		EnergyCoreMesh->SetRelativeLocation(FVector(950.f, 0.f, 180.f));
		EnergyCoreMesh->SetRelativeScale3D(FVector(6.5f, 6.5f, 6.5f));
	}
}

void AAceMothership::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAceMothership, Faction);
	DOREPLIFETIME(AAceMothership, CurrentShield);
	DOREPLIFETIME(AAceMothership, CurrentEnergy);
	DOREPLIFETIME(AAceMothership, bIsDestroyed);
}

void AAceMothership::BeginPlay()
{
	Super::BeginPlay();

	BaseZ = GetActorLocation().Z;
	if (HasAuthority())
	{
		CurrentShield = MaxShield;
		CurrentEnergy = MaxEnergy;
	}

	ApplyFactionColors();
}

void AAceMothership::InitializeFaction(EFactionType InFaction)
{
	Faction = InFaction;
	ApplyFactionColors();
}

void AAceMothership::OnRep_Faction()
{
	ApplyFactionColors();
}

void AAceMothership::ApplyFactionColors()
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMat)
	{
		return;
	}

	const FLinearColor FactionTint = AceGearPresets::GetFactionColor(Faction);
	const FLinearColor HullTint = FLinearColor::LerpUsingHSV(FLinearColor(0.18f, 0.2f, 0.24f, 1.f), FactionTint, 0.35f);
	const FLinearColor CoreTint = FactionTint * 2.5f;

	auto TintMesh = [&](UStaticMeshComponent* Mesh, const FLinearColor& Color)
	{
		if (!Mesh) return;
		UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0, BaseMat);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	};

	TintMesh(MainHullMesh, HullTint);
	TintMesh(BridgeMesh, HullTint * 1.15f);
	TintMesh(PortWingMesh, FactionTint * 0.75f);
	TintMesh(StarboardWingMesh, FactionTint * 0.75f);
	TintMesh(EnergyCoreMesh, CoreTint);
}

void AAceMothership::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDestroyed)
	{
		return;
	}

	// Subtle majestic hover bob
	HoverPhase += DeltaTime * 0.55f;
	FVector Loc = GetActorLocation();
	Loc.Z = BaseZ + FMath::Sin(HoverPhase) * 90.f;
	SetActorLocation(Loc);

	if (HasAuthority())
	{
		TimeSinceLastHit += DeltaTime;
		if (TimeSinceLastHit >= 8.0f && CurrentShield < MaxShield)
		{
			CurrentShield = FMath::Min(MaxShield, CurrentShield + 140.f * DeltaTime);
		}

		TurretFireTimer -= DeltaTime;
		if (TurretFireTimer <= 0.f)
		{
			FireDefenseTurrets();
			TurretFireTimer = 1.85f;
		}
	}
}

void AAceMothership::FireDefenseTurrets()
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

	const FVector Origin = GetActorLocation();
	const float DefenseRangeSq = FMath::Square(32000.f);
	int32 FiredCount = 0;

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Candidate = *It;
		if (!IsValid(Candidate) || Candidate->IsDead())
		{
			continue;
		}

		if (Candidate->GetFaction() == Faction || Candidate->GetFaction() == EFactionType::Neutral)
		{
			continue;
		}

		if (FVector::DistSquared(Origin, Candidate->GetActorLocation()) <= DefenseRangeSq)
		{
			const FVector Muzzle = Origin + FVector(0.f, (FiredCount % 2 == 0 ? -750.f : 750.f), 320.f);
			const FRotator AimRot = (Candidate->GetActorLocation() - Muzzle).Rotation();

			Pool->SpawnPooledProjectile(
				this,
				Muzzle,
				AimRot,
				EProjectileKind::HomingMissile,
				10500.f,
				85.f,
				4.2f,
				Candidate,
				170.f
			);

			if (++FiredCount >= 2)
			{
				break;
			}
		}
	}
}

float AAceMothership::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDestroyed || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	// Ignore friendly fire from same-faction Gears
	if (AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser))
	{
		if (AttackerGear->GetFaction() == Faction)
		{
			return 0.f;
		}
	}

	TimeSinceLastHit = 0.f;
	const bool bHitShield = (CurrentShield > 0.f);
	float Remaining = DamageAmount;

	if (CurrentShield > 0.f)
	{
		const float Absorbed = FMath::Min(CurrentShield, Remaining);
		CurrentShield -= Absorbed;
		Remaining -= Absorbed;
	}

	if (AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser))
	{
		AttackerGear->ClientSpawnFloatingDamage(
			GetActorLocation() + FVector(FMath::FRandRange(-450.f, 450.f), FMath::FRandRange(-450.f, 450.f), 550.f),
			FMath::RoundToInt(DamageAmount),
			bHitShield ? EAceHitFlag::ShieldHit : EAceHitFlag::EnergyHit
		);
	}

	if (Remaining > 0.f)
	{
		CurrentEnergy = FMath::Max(0.f, CurrentEnergy - Remaining);
		if (CurrentEnergy <= 0.f)
		{
			bIsDestroyed = true;
			OnRep_IsDestroyed();

			if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
			{
				GM->NotifyMothershipDestroyed(this, EventInstigator);
			}
		}
	}

	return DamageAmount;
}

void AAceMothership::ApplyStrategicPointBreach(float ShieldDamage)
{
	if (!HasAuthority() || bIsDestroyed)
	{
		return;
	}

	TimeSinceLastHit = 0.f;
	if (CurrentShield > 0.f)
	{
		const float Absorbed = FMath::Min(CurrentShield, ShieldDamage);
		CurrentShield -= Absorbed;
		ShieldDamage -= Absorbed;
	}
	if (ShieldDamage > 0.f)
	{
		CurrentEnergy = FMath::Max(1.f, CurrentEnergy - ShieldDamage);
	}
}

void AAceMothership::OnRep_IsDestroyed()
{
	if (bIsDestroyed)
	{
		if (UWorld* World = GetWorld())
		{
			if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
			{
				ExpPool->SpawnExplosion(GetActorLocation(), 28.f, 1.8f, FLinearColor(3.0f, 0.65f, 0.15f, 1.f));
			}
		}

		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}
