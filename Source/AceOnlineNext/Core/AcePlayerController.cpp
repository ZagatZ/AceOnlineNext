#include "Core/AcePlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"

void AAcePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalController())
	{
		EnsureDefaultFlightInputs();
	}
}

void AAcePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		EnsureDefaultFlightInputs();

		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			if (RuntimeMappingContext)
			{
				Subsystem->AddMappingContext(RuntimeMappingContext, 0);
			}
		}

		// Lock mouse to viewport for smooth arcade flight steering
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		bShowMouseCursor = false;
	}
}

void AAcePlayerController::EnsureDefaultFlightInputs()
{
	if (RuntimeMappingContext)
	{
		return;
	}

	RuntimeMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_RuntimeFlight"));

	RuntimePitchYaw = NewObject<UInputAction>(this, TEXT("IA_RuntimePitchYaw"));
	RuntimePitchYaw->ValueType = EInputActionValueType::Axis2D;

	RuntimeRoll = NewObject<UInputAction>(this, TEXT("IA_RuntimeRoll"));
	RuntimeRoll->ValueType = EInputActionValueType::Axis1D;

	RuntimeThrottle = NewObject<UInputAction>(this, TEXT("IA_RuntimeThrottle"));
	RuntimeThrottle->ValueType = EInputActionValueType::Axis1D;

	RuntimeBoost = NewObject<UInputAction>(this, TEXT("IA_RuntimeBoost"));
	RuntimeBoost->ValueType = EInputActionValueType::Boolean;

	RuntimeBarrelRollLeft = NewObject<UInputAction>(this, TEXT("IA_RuntimeBarrelRollLeft"));
	RuntimeBarrelRollLeft->ValueType = EInputActionValueType::Boolean;

	RuntimeBarrelRollRight = NewObject<UInputAction>(this, TEXT("IA_RuntimeBarrelRollRight"));
	RuntimeBarrelRollRight->ValueType = EInputActionValueType::Boolean;

	RuntimeFireStandard = NewObject<UInputAction>(this, TEXT("IA_RuntimeFireStandard"));
	RuntimeFireStandard->ValueType = EInputActionValueType::Boolean;

	RuntimeFireAdvanced = NewObject<UInputAction>(this, TEXT("IA_RuntimeFireAdvanced"));
	RuntimeFireAdvanced->ValueType = EInputActionValueType::Boolean;

	// Mouse XY -> Pitch & Yaw
	RuntimeMappingContext->MapKey(RuntimePitchYaw, EKeys::Mouse2D);

	// W / S -> Throttle (+1 / -1)
	RuntimeMappingContext->MapKey(RuntimeThrottle, EKeys::W);
	{
		FEnhancedActionKeyMapping& BrakeMap = RuntimeMappingContext->MapKey(RuntimeThrottle, EKeys::S);
		BrakeMap.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	// A / D -> Roll (-1 / +1)
	RuntimeMappingContext->MapKey(RuntimeRoll, EKeys::D);
	{
		FEnhancedActionKeyMapping& RollLeftMap = RuntimeMappingContext->MapKey(RuntimeRoll, EKeys::A);
		RollLeftMap.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	// Left Shift / Space -> Boost
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::LeftShift);
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::SpaceBar);

	// Q / E -> Evasive Barrel Roll
	RuntimeMappingContext->MapKey(RuntimeBarrelRollLeft, EKeys::Q);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollRight, EKeys::E);

	// Left / Right Mouse -> Standard Weapon / Lock-On Missile
	RuntimeMappingContext->MapKey(RuntimeFireStandard, EKeys::LeftMouseButton);
	RuntimeMappingContext->MapKey(RuntimeFireAdvanced, EKeys::RightMouseButton);
}
