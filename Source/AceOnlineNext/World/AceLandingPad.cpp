#include "World/AceLandingPad.h"
#include "Gear/GearPawn.h"
#include "Movement/GearFlightMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAceLandingPad::AAceLandingPad()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	DeckMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeckMesh"));
	DeckMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = DeckMesh;

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(RootComponent);
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		DeckMesh->SetStaticMesh(CylinderMesh.Object);
		DeckMesh->SetRelativeScale3D(FVector(24.f, 24.f, 1.2f));

		BeaconMesh->SetStaticMesh(CylinderMesh.Object);
		BeaconMesh->SetRelativeLocation(FVector(0.f, 0.f, 260.f));
		BeaconMesh->SetRelativeScale3D(FVector(0.08f, 0.08f, 5.f));
	}
}

void AAceLandingPad::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAceLandingPad, Faction);
}

void AAceLandingPad::BeginPlay()
{
	Super::BeginPlay();
	ApplyFactionColors();
}

void AAceLandingPad::InitializeFaction(EFactionType InFaction)
{
	Faction = InFaction;
	ApplyFactionColors();
}

void AAceLandingPad::OnRep_Faction()
{
	ApplyFactionColors();
}

void AAceLandingPad::ApplyFactionColors()
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMat)
	{
		return;
	}

	const FLinearColor FactionTint = AceGearPresets::GetFactionColor(Faction);
	if (UMaterialInstanceDynamic* DeckMID = DeckMesh->CreateDynamicMaterialInstance(0, BaseMat))
	{
		DeckMID->SetVectorParameterValue(TEXT("Color"), FLinearColor::LerpUsingHSV(FLinearColor(0.15f, 0.17f, 0.2f, 1.f), FactionTint, 0.45f));
	}
	if (UMaterialInstanceDynamic* BeaconMID = BeaconMesh->CreateDynamicMaterialInstance(0, BaseMat))
	{
		BeaconMID->SetVectorParameterValue(TEXT("Color"), FactionTint * 2.5f);
	}
}

void AAceLandingPad::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector PadLoc = GetActorLocation();
	const float RadiusSq = FMath::Square(DockRadius);

	for (TActorIterator<AGearPawn> It(World); It; ++It)
	{
		AGearPawn* Gear = *It;
		if (!IsValid(Gear) || Gear->IsDead() || Gear->GetFaction() != Faction)
		{
			continue;
		}

		if (FVector::DistSquared(PadLoc, Gear->GetActorLocation()) <= RadiusSq)
		{
			// Landed Gears repair at 4x speed; fly-by allies get gentle field repair
			const float Mult = Gear->IsLanded() ? 4.0f : 0.75f;
			Gear->ReceiveBaseDockRepair(220.f * Mult * DeltaTime, 180.f * Mult * DeltaTime, 80.f * Mult * DeltaTime, 50.f * Mult * DeltaTime);
		}
	}
}
