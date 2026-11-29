#include "Combat/PooledExplosionActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APooledExplosionActor::APooledExplosionActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false; // Client-local pooled visual effect

	FlashSphere = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlashSphere"));
	FlashSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlashSphere->SetCastShadow(false);
	RootComponent = FlashSphere;

	ShockwaveRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShockwaveRing"));
	ShockwaveRing->SetupAttachment(RootComponent);
	ShockwaveRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShockwaveRing->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	if (SphereMesh.Succeeded())
	{
		FlashSphere->SetStaticMesh(SphereMesh.Object);
	}
	if (CylinderMesh.Succeeded())
	{
		ShockwaveRing->SetStaticMesh(CylinderMesh.Object);
		ShockwaveRing->SetRelativeScale3D(FVector(1.8f, 1.8f, 0.05f));
	}

	SetActorHiddenInGame(true);
}

void APooledExplosionActor::ActivateExplosion(const FVector& Location, float InMaxScale, float InDuration, const FLinearColor& InColor)
{
	bActiveInPool = true;
	Elapsed = 0.f;
	Duration = FMath::Max(0.1f, InDuration);
	MaxScale = FMath::Max(0.3f, InMaxScale);
	BaseColor = InColor;

	if (!FlashMID)
	{
		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			FlashMID = FlashSphere->CreateDynamicMaterialInstance(0, BaseMat);
			RingMID = ShockwaveRing->CreateDynamicMaterialInstance(0, BaseMat);
		}
	}

	if (FlashMID) FlashMID->SetVectorParameterValue(TEXT("Color"), BaseColor);
	if (RingMID)  RingMID->SetVectorParameterValue(TEXT("Color"), BaseColor * 1.4f);

	SetActorLocationAndRotation(Location, FRotator(FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(-20.f, 20.f)));
	SetActorScale3D(FVector(0.25f));
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
}

void APooledExplosionActor::DeactivateExplosion()
{
	bActiveInPool = false;
	SetActorTickEnabled(false);
	SetActorHiddenInGame(true);
}

void APooledExplosionActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bActiveInPool)
	{
		return;
	}

	Elapsed += DeltaTime;
	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	if (Alpha >= 1.f)
	{
		DeactivateExplosion();
		return;
	}

	// Rapid initial bloom then cool fade-out
	const float EaseOut = 1.f - FMath::Pow(1.f - Alpha, 3.f);
	const float CurScale = FMath::Lerp(0.25f, MaxScale, EaseOut);
	SetActorScale3D(FVector(CurScale));

	if (FlashMID)
	{
		const float Fade = 1.f - Alpha;
		FlashMID->SetVectorParameterValue(TEXT("Color"), BaseColor * Fade);
	}
}
