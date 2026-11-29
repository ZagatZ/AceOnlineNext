#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AcePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * PlayerController implementing authentic AceOnline cursor-follow virtual joystick steering,
 * plus runtime Enhanced Input bindings for 4-Gear switching, SP skills, camera toggle, and AI wave spawning.
 */
UCLASS()
class ACEONLINENEXT_API AAcePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** Lazily constructs default runtime Enhanced Input actions if not yet built. */
	void EnsureDefaultFlightInputs();

	/** Update virtual steering cursor from mouse delta (clamped to unit steering circle). */
	void AccumulateVirtualCursor(const FVector2D& MouseDelta);

	/** Normalized cursor position in [-1, 1] x [-1, 1] for AceOnline virtual joystick HUD & flight. */
	UFUNCTION(BlueprintPure, Category = "AceOnline|Input")
	FVector2D GetVirtualCursor() const { return VirtualCursor; }

	UPROPERTY()
	TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimePitchYaw;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeRoll;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeThrottle;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeBoost;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeBarrelRollLeft;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeBarrelRollRight;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeFireStandard;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeFireAdvanced;

	// AceOnline class switching, SP skills, camera toggle & AI test spawner
	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSelectBGear;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSelectIGear;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSelectAGear;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSelectMGear;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSkillF1;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSkillF2;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSkillF3;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleCamera;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSpawnAIWave;

private:
	FVector2D VirtualCursor = FVector2D::ZeroVector;
	float CursorSensitivity = 0.032f;
};
