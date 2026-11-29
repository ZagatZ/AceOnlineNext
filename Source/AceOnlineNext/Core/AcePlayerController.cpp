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

		PushHudNotice(TEXT("ACEONLINE NEXT  |  [K] 6-Stat RPG  |  [H] Hangar & Enchant +15  |  [G] Formation  |  [F4] Perf HUD"), FLinearColor(0.35f, 0.9f, 1.f, 1.f), 6.5f);
	}
}

void AAcePlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HitConfirmTimer > 0.f)
	{
		HitConfirmTimer = FMath::Max(0.f, HitConfirmTimer - DeltaTime);
	}
	if (MissileWarningTimer > 0.f)
	{
		MissileWarningTimer = FMath::Max(0.f, MissileWarningTimer - DeltaTime);
	}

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
	RuntimeToggleTelemetry   = MakeAction(TEXT("IA_RuntimeToggleTelemetry"),   EInputActionValueType::Boolean);

	RuntimeEnchantStandard   = MakeAction(TEXT("IA_RuntimeEnchantStandard"),   EInputActionValueType::Boolean);
	RuntimeEnchantAdvanced   = MakeAction(TEXT("IA_RuntimeEnchantAdvanced"),   EInputActionValueType::Boolean);
	RuntimeEnchantArmor      = MakeAction(TEXT("IA_RuntimeEnchantArmor"),      EInputActionValueType::Boolean);
	RuntimeGambleWeapon      = MakeAction(TEXT("IA_RuntimeGambleWeapon"),      EInputActionValueType::Boolean);
	RuntimeStressTestWave    = MakeAction(TEXT("IA_RuntimeStressTestWave"),    EInputActionValueType::Boolean);

	RuntimeToggleCamera      = MakeAction(TEXT("IA_RuntimeToggleCamera"),      EInputActionValueType::Boolean);
	RuntimeSpawnAIWave       = MakeAction(TEXT("IA_RuntimeSpawnAIWave"),       EInputActionValueType::Boolean);
	RuntimeToggleLanding     = MakeAction(TEXT("IA_RuntimeToggleLanding"),     EInputActionValueType::Boolean);
	RuntimeToggleStats       = MakeAction(TEXT("IA_RuntimeToggleStats"),       EInputActionValueType::Boolean);
	RuntimeToggleHangar      = MakeAction(TEXT("IA_RuntimeToggleHangar"),      EInputActionValueType::Boolean);
	RuntimeStartMothershipWar= MakeAction(TEXT("IA_RuntimeStartMothershipWar"),EInputActionValueType::Boolean);
	RuntimeCycleFormation    = MakeAction(TEXT("IA_RuntimeCycleFormation"),    EInputActionValueType::Boolean);
	RuntimeBuySupplyBundle   = MakeAction(TEXT("IA_RuntimeBuySupplyBundle"),   EInputActionValueType::Boolean);

	RuntimeUseShieldKit      = MakeAction(TEXT("IA_RuntimeUseShieldKit"),      EInputActionValueType::Boolean);
	RuntimeUseEnergyKit      = MakeAction(TEXT("IA_RuntimeUseEnergyKit"),      EInputActionValueType::Boolean);
	RuntimeUseSPKit          = MakeAction(TEXT("IA_RuntimeUseSPKit"),          EInputActionValueType::Boolean);

	RuntimeStatAttack        = MakeAction(TEXT("IA_RuntimeStatAttack"),        EInputActionValueType::Boolean);
	RuntimeStatDefense       = MakeAction(TEXT("IA_RuntimeStatDefense"),       EInputActionValueType::Boolean);
	RuntimeStatFuel          = MakeAction(TEXT("IA_RuntimeStatFuel"),          EInputActionValueType::Boolean);
	RuntimeStatSpirit        = MakeAction(TEXT("IA_RuntimeStatSpirit"),        EInputActionValueType::Boolean);
	RuntimeStatAgility       = MakeAction(TEXT("IA_RuntimeStatAgility"),       EInputActionValueType::Boolean);
	RuntimeStatShield        = MakeAction(TEXT("IA_RuntimeStatShield"),        EInputActionValueType::Boolean);

	// Flight & Combat
	RuntimeMappingContext->MapKey(RuntimePitchYaw, EKeys::Mouse2D);

	RuntimeMappingContext->MapKey(RuntimeThrottle, EKeys::W);
	{
		FEnhancedActionKeyMapping& BrakeMap = RuntimeMappingContext->MapKey(RuntimeThrottle, EKeys::S);
		BrakeMap.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	RuntimeMappingContext->MapKey(RuntimeRoll, EKeys::D);
	{
		FEnhancedActionKeyMapping& RollLeftMap = RuntimeMappingContext->MapKey(RuntimeRoll, EKeys::A);
		RollLeftMap.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::SpaceBar);
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::LeftShift);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollLeft, EKeys::Q);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollRight, EKeys::E);
	RuntimeMappingContext->MapKey(RuntimeFireStandard, EKeys::LeftMouseButton);
	RuntimeMappingContext->MapKey(RuntimeFireAdvanced, EKeys::RightMouseButton);

	// 1-4 -> Switch Gear Class
	RuntimeMappingContext->MapKey(RuntimeSelectBGear, EKeys::One);
	RuntimeMappingContext->MapKey(RuntimeSelectIGear, EKeys::Two);
	RuntimeMappingContext->MapKey(RuntimeSelectAGear, EKeys::Three);
	RuntimeMappingContext->MapKey(RuntimeSelectMGear, EKeys::Four);

	// 5-0 -> Allocate RPG Stats
	RuntimeMappingContext->MapKey(RuntimeStatAttack,  EKeys::Five);
	RuntimeMappingContext->MapKey(RuntimeStatDefense, EKeys::Six);
	RuntimeMappingContext->MapKey(RuntimeStatFuel,    EKeys::Seven);
	RuntimeMappingContext->MapKey(RuntimeStatSpirit,  EKeys::Eight);
	RuntimeMappingContext->MapKey(RuntimeStatAgility, EKeys::Nine);
	RuntimeMappingContext->MapKey(RuntimeStatShield,  EKeys::Zero);

	// F1-F3 -> SP Skills | F4 -> Perf HUD | F5-F8 -> Enchant & Gamble | F9 -> +20 Bots Stress Test
	RuntimeMappingContext->MapKey(RuntimeSkillF1,          EKeys::F1);
	RuntimeMappingContext->MapKey(RuntimeSkillF2,          EKeys::F2);
	RuntimeMappingContext->MapKey(RuntimeSkillF3,          EKeys::F3);
	RuntimeMappingContext->MapKey(RuntimeToggleTelemetry,  EKeys::F4);
	RuntimeMappingContext->MapKey(RuntimeEnchantStandard,  EKeys::F5);
	RuntimeMappingContext->MapKey(RuntimeEnchantAdvanced,  EKeys::F6);
	RuntimeMappingContext->MapKey(RuntimeEnchantArmor,     EKeys::F7);
	RuntimeMappingContext->MapKey(RuntimeGambleWeapon,     EKeys::F8);
	RuntimeMappingContext->MapKey(RuntimeStressTestWave,   EKeys::F9);

	// Classic AceOnline Instant Repair Kits (Z / X / V) & Supply Shop (B)
	RuntimeMappingContext->MapKey(RuntimeUseShieldKit,     EKeys::Z);
	RuntimeMappingContext->MapKey(RuntimeUseEnergyKit,     EKeys::X);
	RuntimeMappingContext->MapKey(RuntimeUseSPKit,         EKeys::V);
	RuntimeMappingContext->MapKey(RuntimeBuySupplyBundle,  EKeys::B);

	// Tactical & MMO systems
	RuntimeMappingContext->MapKey(RuntimeToggleCamera,       EKeys::C);
	RuntimeMappingContext->MapKey(RuntimeCycleFormation,     EKeys::G);
	RuntimeMappingContext->MapKey(RuntimeToggleHangar,       EKeys::H);
	RuntimeMappingContext->MapKey(RuntimeToggleStats,        EKeys::K);
	RuntimeMappingContext->MapKey(RuntimeToggleLanding,      EKeys::L);
	RuntimeMappingContext->MapKey(RuntimeStartMothershipWar, EKeys::M);
	RuntimeMappingContext->MapKey(RuntimeSpawnAIWave,        EKeys::P);
}
