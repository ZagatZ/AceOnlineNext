#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AcePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * PlayerController that builds a default Enhanced Input Mapping Context at runtime
 * if no editor assets are assigned, allowing immediate keyboard + mouse flight testing.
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
};
