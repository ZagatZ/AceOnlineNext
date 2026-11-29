#include "Core/AcePlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"

AAcePlayerController::AAcePlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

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

		// Lock hardware mouse so we drive the AceOnline virtual steering cursor smoothly
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		bShowMouseCursor = false;

		PushHudNotice(TEXT("WELCOME TO ACEONLINE NEXT  |  Press [K] for 6-Stat RPG Build  |  Destroy the Enemy Mothership!"), FLinearColor(0.35f, 0.9f, 1.f, 1.f), 6.0f);
	}
}

void AAcePlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	for (int32 i = HudNotices.Num() - 1; i >= 0; --i)
	{
		HudNotices[i].TimeRemaining -= DeltaTime;
		if (HudNotices[i].TimeRemaining <= 0.f)
		{
			HudNotices.RemoveAt(i);
		}
	}
}

void AAcePlayerController::PushHudNotice(const FString& InText, const FLinearColor& InColor, float Duration)
{
	FAceHudNotice Notice;
	Notice.Text = InText;
	Notice.Color = InColor;
	Notice.TimeRemaining = Duration;
	HudNotices.Add(Notice);

	if (HudNotices.Num() > 6)
	{
		HudNotices.RemoveAt(0);
	}
}

void AAcePlayerController::AccumulateVirtualCursor(const FVector2D& MouseDelta)
{
	VirtualCursor.X += MouseDelta.X * CursorSensitivity;
	VirtualCursor.Y += MouseDelta.Y * CursorSensitivity;

	// Clamp inside AceOnline circular control ring (radius = 1.0)
	const float LenSq = VirtualCursor.SizeSquared();
	if (LenSq > 1.f)
	{
		VirtualCursor /= FMath::Sqrt(LenSq);
	}
}

void AAcePlayerController::EnsureDefaultFlightInputs()
{
	if (RuntimeMappingContext)
	{
		return;
	}

	RuntimeMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_RuntimeFlight"));

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = ValueType;
		return Action;
	};

	RuntimePitchYaw          = MakeAction(TEXT("IA_RuntimePitchYaw"),          EInputActionValueType::Axis2D);
	RuntimeRoll              = MakeAction(TEXT("IA_RuntimeRoll"),              EInputActionValueType::Axis1D);
	RuntimeThrottle          = MakeAction(TEXT("IA_RuntimeThrottle"),          EInputActionValueType::Axis1D);
	RuntimeBoost             = MakeAction(TEXT("IA_RuntimeBoost"),             EInputActionValueType::Boolean);
	RuntimeBarrelRollLeft    = MakeAction(TEXT("IA_RuntimeBarrelRollLeft"),    EInputActionValueType::Boolean);
	RuntimeBarrelRollRight   = MakeAction(TEXT("IA_RuntimeBarrelRollRight"),   EInputActionValueType::Boolean);
	RuntimeFireStandard      = MakeAction(TEXT("IA_RuntimeFireStandard"),      EInputActionValueType::Boolean);
	RuntimeFireAdvanced      = MakeAction(TEXT("IA_RuntimeFireAdvanced"),      EInputActionValueType::Boolean);

	RuntimeSelectBGear       = MakeAction(TEXT("IA_RuntimeSelectBGear"),       EInputActionValueType::Boolean);
	RuntimeSelectIGear       = MakeAction(TEXT("IA_RuntimeSelectIGear"),       EInputActionValueType::Boolean);
	RuntimeSelectAGear       = MakeAction(TEXT("IA_RuntimeSelectAGear"),       EInputActionValueType::Boolean);
	RuntimeSelectMGear       = MakeAction(TEXT("IA_RuntimeSelectMGear"),       EInputActionValueType::Boolean);
	RuntimeSkillF1           = MakeAction(TEXT("IA_RuntimeSkillF1"),           EInputActionValueType::Boolean);
	RuntimeSkillF2           = MakeAction(TEXT("IA_RuntimeSkillF2"),           EInputActionValueType::Boolean);
	RuntimeSkillF3           = MakeAction(TEXT("IA_RuntimeSkillF3"),           EInputActionValueType::Boolean);
	RuntimeToggleCamera      = MakeAction(TEXT("IA_RuntimeToggleCamera"),      EInputActionValueType::Boolean);
	RuntimeSpawnAIWave       = MakeAction(TEXT("IA_RuntimeSpawnAIWave"),       EInputActionValueType::Boolean);

	RuntimeToggleLanding     = MakeAction(TEXT("IA_RuntimeToggleLanding"),     EInputActionValueType::Boolean);
	RuntimeToggleStats       = MakeAction(TEXT("IA_RuntimeToggleStats"),       EInputActionValueType::Boolean);
	RuntimeStartMothershipWar= MakeAction(TEXT("IA_RuntimeStartMothershipWar"),EInputActionValueType::Boolean);

	RuntimeStatAttack        = MakeAction(TEXT("IA_RuntimeStatAttack"),        EInputActionValueType::Boolean);
	RuntimeStatDefense       = MakeAction(TEXT("IA_RuntimeStatDefense"),       EInputActionValueType::Boolean);
	RuntimeStatFuel          = MakeAction(TEXT("IA_RuntimeStatFuel"),          EInputActionValueType::Boolean);
	RuntimeStatSpirit        = MakeAction(TEXT("IA_RuntimeStatSpirit"),        EInputActionValueType::Boolean);
	RuntimeStatAgility       = MakeAction(TEXT("IA_RuntimeStatAgility"),       EInputActionValueType::Boolean);
	RuntimeStatShield        = MakeAction(TEXT("IA_RuntimeStatShield"),        EInputActionValueType::Boolean);

	// Mouse XY -> Virtual Steering Cursor (Pitch & Yaw)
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

	// Space / Left Shift -> Boost
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::SpaceBar);
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::LeftShift);

	// Q / E -> Evasive Barrel Roll
	RuntimeMappingContext->MapKey(RuntimeBarrelRollLeft, EKeys::Q);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollRight, EKeys::E);

	// Left / Right Mouse -> Standard Weapon / Lock-On Missile Salvo
	RuntimeMappingContext->MapKey(RuntimeFireStandard, EKeys::LeftMouseButton);
	RuntimeMappingContext->MapKey(RuntimeFireAdvanced, EKeys::RightMouseButton);

	// 1-4 -> Switch Gear Class (B / I / A / M)
	RuntimeMappingContext->MapKey(RuntimeSelectBGear, EKeys::One);
	RuntimeMappingContext->MapKey(RuntimeSelectIGear, EKeys::Two);
	RuntimeMappingContext->MapKey(RuntimeSelectAGear, EKeys::Three);
	RuntimeMappingContext->MapKey(RuntimeSelectMGear, EKeys::Four);

	// 5-0 -> Allocate AceOnline RPG Stat Points (ATK / DEF / FUEL / SPI / AGI / SHD)
	RuntimeMappingContext->MapKey(RuntimeStatAttack,  EKeys::Five);
	RuntimeMappingContext->MapKey(RuntimeStatDefense, EKeys::Six);
	RuntimeMappingContext->MapKey(RuntimeStatFuel,    EKeys::Seven);
	RuntimeMappingContext->MapKey(RuntimeStatSpirit,  EKeys::Eight);
	RuntimeMappingContext->MapKey(RuntimeStatAgility, EKeys::Nine);
	RuntimeMappingContext->MapKey(RuntimeStatShield,  EKeys::Zero);

	// F1 / F2 / F3 -> AceOnline SP Skills
	RuntimeMappingContext->MapKey(RuntimeSkillF1, EKeys::F1);
	RuntimeMappingContext->MapKey(RuntimeSkillF2, EKeys::F2);
	RuntimeMappingContext->MapKey(RuntimeSkillF3, EKeys::F3);

	// C -> Toggle Cockpit / Third-Person Camera
	RuntimeMappingContext->MapKey(RuntimeToggleCamera, EKeys::C);

	// P -> Spawn AI Dogfight Squadron (+6 bots)
	RuntimeMappingContext->MapKey(RuntimeSpawnAIWave, EKeys::P);

	// L -> Land / Takeoff near friendly Nation Base Pad
	RuntimeMappingContext->MapKey(RuntimeToggleLanding, EKeys::L);

	// K -> Toggle 6-Stat Character Panel
	RuntimeMappingContext->MapKey(RuntimeToggleStats, EKeys::K);

	// M -> Restart / Launch Mothership War
	RuntimeMappingContext->MapKey(RuntimeStartMothershipWar, EKeys::M);
}
