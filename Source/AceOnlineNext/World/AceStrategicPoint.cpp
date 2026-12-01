#include "World/AceStrategicPoint.h"
#include "Gear/GearPawn.h"
#include "Combat/ExplosionPoolSubsystem.h"
#include "Core/AceGameMode.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAceStrategicPoint::AAceStrategicPoint()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	TowerCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("TowerCollision"));
	TowerCollision->InitBoxExtent(FVector(360.f, 360.f, 750.f));
	TowerCollision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = TowerCollision;

	SpireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpireMesh"));
	SpireMesh->SetupAttachment(RootComponent);
	SpireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CrystalCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrystalCoreMesh"));
	CrystalCoreMesh->SetupAttachment(RootComponent);
	CrystalCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	if (CylinderMesh.Succeeded())
	{
		SpireMesh->SetStaticMesh(CylinderMesh.Object);
		SpireMesh->SetRelativeScale3D(FVector(4.5f, 4.5f, 14.f));
	}
	if (SphereMesh.Succeeded())
	{
		CrystalCoreMesh->SetStaticMesh(SphereMesh.Object);
		CrystalCoreMesh->SetRelativeLocation(FVector(0.f, 0.f, 820.f));
		CrystalCoreMesh->SetRelativeScale3D(FVector(5.2f, 5.2f, 5.2f));
	}
}

void AAceStrategicPoint::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAceStrategicPoint, Faction);
	DOREPLIFETIME(AAceStrategicPoint, PointName);
	DOREPLIFETIME(AAceStrategicPoint, CurrentHealth);
	DOREPLIFETIME(AAceStrategicPoint, bIsDestroyed);
}

void AAceStrategicPoint::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		CurrentHealth = MaxHealth;
	}
	ApplyFactionColors();
}

void AAceStrategicPoint::InitializePoint(EFactionType InFaction, const FString& InPointName)
{
	Faction = InFaction;
	PointName = InPointName;
	ApplyFactionColors();
}

void AAceStrategicPoint::OnRep_Faction()
{
	ApplyFactionColors();
}

void AAceStrategicPoint::ApplyFactionColors()
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMat)
	{
		return;
	}

	const FLinearColor FactionTint = AceGearPresets::GetFactionColor(Faction);
	if (UMaterialInstanceDynamic* SpireMID = SpireMesh->CreateDynamicMaterialInstance(0, BaseMat))
	{
		SpireMID->SetVectorParameterValue(TEXT("Color"), FLinearColor::LerpUsingHSV(FLinearColor(0.16f, 0.18f, 0.22f, 1.f), FactionTint, 0.4f));
	}
	if (UMaterialInstanceDynamic* CoreMID = CrystalCoreMesh->CreateDynamicMaterialInstance(0, BaseMat))
	{
		CoreMID->SetVectorParameterValue(TEXT("Color"), FactionTint * 2.8f);
	}
}

void AAceStrategicPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsDestroyed && CrystalCoreMesh)
	{
		SpinAngle += DeltaTime * 55.f;
		CrystalCoreMesh->SetRelativeRotation(FRotator(0.f, SpinAngle, 0.f));
	}
}

float AAceStrategicPoint::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDestroyed || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	if (AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser))
	{
		if (AttackerGear->GetFaction() == Faction)
		{
			return 0.f;
		}
	}

	CurrentHealth = FMath::Max(0.f, CurrentHealth - DamageAmount);
	if (AGearPawn* AttackerGear = Cast<AGearPawn>(DamageCauser))
	{
		AttackerGear->ClientSpawnFloatingDamage(
			GetActorLocation() + FVector(0.f, 0.f, 650.f),
			FMath::RoundToInt(DamageAmount),
			EAceHitFlag::EnergyHit
		);
	}
	if (CurrentHealth <= 0.f)
	{
		bIsDestroyed = true;
		OnRep_IsDestroyed();

		if (AAceGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAceGameMode>() : nullptr)
		{
			GM->NotifyStrategicPointDestroyed(this, EventInstigator);
		}
	}

	return DamageAmount;
}

void AAceStrategicPoint::OnRep_IsDestroyed()
{
	if (bIsDestroyed)
	{
		if (UWorld* World = GetWorld())
		{
			if (UExplosionPoolSubsystem* ExpPool = World->GetSubsystem<UExplosionPoolSubsystem>())
			{
				ExpPool->SpawnExplosion(GetActorLocation() + FVector(0.f, 0.f, 450.f), 14.f, 1.1f, AceGearPresets::GetFactionColor(Faction) * 2.5f);
			}
		}

		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}
