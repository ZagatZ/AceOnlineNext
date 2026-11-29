#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "AceAIGearController.generated.h"

class AGearPawn;

/**
 * Lightweight, zero-BehaviorTree AI Controller for AceOnline dogfight bots & 100+ Gear stress tests.
 * Uses pure math steering directly into UGearFlightMovementComponent and UGearWeaponComponent
 * to keep server CPU cost minimal even with 100+ active AI Gears.
 */
UCLASS()
class ACEONLINENEXT_API AAceAIGearController : public AController
{
	GENERATED_BODY()

public:
	AAceAIGearController();

	virtual void Tick(float DeltaTime) override;

protected:
	void AcquireTarget(AGearPawn* SelfGear);

private:
	TWeakObjectPtr<AGearPawn> CurrentTarget;
	float TargetScanTimer = 0.f;
	float FireBurstTimer = 0.f;
	float MissileTimer = 3.f;
	float RollCooldown = 0.f;
};
