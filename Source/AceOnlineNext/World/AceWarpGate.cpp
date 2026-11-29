#include "World/AceWarpGate.h"
#include "Gear/GearPawn.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

AAceWarpGate::AAceWarpGate()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	PortalTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("PortalTrigger"));
	PortalTrigger->InitSphereRadius(620.f);
	PortalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PortalTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);
	PortalTrigger->OnComponentBeginOverlap.AddDynamic(this, &AAceWarpGate::OnGateOverlap);
	RootComponent = PortalTrigger;

	OuterRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OuterRingMesh"));
	OuterRingMesh->SetupAttachment(RootComponent);
	OuterRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PortalCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalCoreMesh"));
	PortalCoreMesh->SetupAttachment(RootComponent);
	PortalCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	if (CylinderMesh.Succeeded())
	{
		OuterRingMesh->SetStaticMesh(CylinderMesh.Object);
		OuterRingMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		OuterRingMesh->SetRelativeScale3D(FVector(12.f, 12.f, 1.4f));
	}
	if (SphereMesh.Succeeded())
	{
		PortalCoreMesh->SetStaticMesh(SphereMesh.Object);
		PortalCoreMesh->SetRelativeScale3D(FVector(2.5f, 8.5f, 8.5f));
	}
}

void AAceWarpGate::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAceWarpGate, GateLabel);
}

void AAceWarpGate::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (UMaterialInstanceDynamic* RingMID = OuterRingMesh->CreateDynamicMaterialInstance(0, BaseMat))
		{
			RingMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 0.9f, 1.2f, 1.f));
		}
		if (UMaterialInstanceDynamic* CoreMID = PortalCoreMesh->CreateDynamicMaterialInstance(0, BaseMat))
		{
			CoreMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.65f, 0.25f, 2.5f, 1.f));
		}
	}
}

void AAceWarpGate::ConfigureWarpGate(const FString& InGateLabel, const FVector& InDestination)
{
	GateLabel = InGateLabel;
	DestinationLocation = InDestination;
}

void AAceWarpGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SpinAngle += DeltaTime * 35.f;
	if (OuterRingMesh)
	{
		OuterRingMesh->SetRelativeRotation(FRotator(90.f, SpinAngle, 0.f));
	}
}

void AAceWarpGate::OnGateOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	AGearPawn* Gear = Cast<AGearPawn>(OtherActor);
	if (IsValid(Gear) && !Gear->IsDead() && Gear->CanUseWarpGate())
	{
		Gear->ExecuteWarpTo(DestinationLocation, GateLabel);
	}
}
