#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/GearTypes.h"
#include "AceStrategicPoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * Iconic AceOnline Nation War Strategic Point (SP) Tower.
 * Destroying an enemy SP breaches their Mothership's shields (-3500 Shield)
 * and grants +600 XP & +900 SPI to the victorious Nation!
 */
UCLASS()
class ACEONLINENEXT_API AAceStrategicPoint : public AActor
{
	GENERATED_BODY()

public:
	AAceStrategicPoint();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	void InitializePoint(EFactionType InFaction, const FString& InPointName);

	UFUNCTION(BlueprintPure, Category = "StrategicPoint")
	EFactionType GetFaction() const { return Faction; }

	UFUNCTION(BlueprintPure, Category = "StrategicPoint")
	const FString& GetPointName() const { return PointName; }

	UFUNCTION(BlueprintPure, Category = "StrategicPoint")
	float GetHealthRatio() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "StrategicPoint")
	bool IsDestroyed() const { return bIsDestroyed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TowerCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SpireMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CrystalCoreMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Faction, EditAnywhere, BlueprintReadOnly, Category = "StrategicPoint")
	EFactionType Faction = EFactionType::BCU;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadOnly, Category = "StrategicPoint")
	FString PointName = TEXT("SP-ALPHA");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StrategicPoint")
	float MaxHealth = 5500.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "StrategicPoint")
	float CurrentHealth = 5500.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDestroyed, BlueprintReadOnly, Category = "StrategicPoint")
	bool bIsDestroyed = false;

	UFUNCTION()
	void OnRep_Faction();

	UFUNCTION()
	void OnRep_IsDestroyed();

private:
	void ApplyFactionColors();
	float SpinAngle = 0.f;
};
