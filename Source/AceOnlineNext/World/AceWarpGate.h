#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AceWarpGate.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Iconic AceOnline Warp Gate connecting aerial zones (e.g., Frontline <-> High Orbit / Base Sector).
 * Flying through the glowing energy portal warps the Gear smoothly to DestinationLocation.
 */
UCLASS()
class ACEONLINENEXT_API AAceWarpGate : public AActor
{
	GENERATED_BODY()

public:
	AAceWarpGate();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void ConfigureWarpGate(const FString& InGateLabel, const FVector& InDestination);

	UFUNCTION(BlueprintPure, Category = "WarpGate")
	const FString& GetGateLabel() const { return GateLabel; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> PortalTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> OuterRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PortalCoreMesh;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadOnly, Category = "WarpGate")
	FString GateLabel = TEXT("WARP -> HIGH ORBIT");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WarpGate")
	FVector DestinationLocation = FVector(0.f, 0.f, 11000.f);

	UFUNCTION()
	void OnGateOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	float SpinAngle = 0.f;
};
