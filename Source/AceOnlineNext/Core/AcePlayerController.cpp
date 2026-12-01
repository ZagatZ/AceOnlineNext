#include "Core/AcePlayerController.h"
#include "Audio/AceAudioSubsystem.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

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

		// Capture mouse for zero-unfocus firing while rendering the free AceOnline screen cursor!
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		bShowMouseCursor = false;

		PushHudNotice(TEXT("ACEONLINE NEXT  |  Move Mouse to Aim & Steer  |  [Tab] Target  |  Double-Tap [A/D] Barrel Roll  |  [H] Hangar"), FLinearColor(0.35f, 0.95f, 1.f, 1.f), 6.5f);
	}
}

void AAcePlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HitConfirmTimer > 0.f)     HitConfirmTimer = FMath::Max(0.f, HitConfirmTimer - DeltaTime);
	if (MissileWarningTimer > 0.f) MissileWarningTimer = FMath::Max(0.f, MissileWarningTimer - DeltaTime);

	for (int32 i = HudNotices.Num() - 1; i >= 0; --i)
	{
		HudNotices[i].TimeRemaining -= DeltaTime;
		if (HudNotices[i].TimeRemaining <= 0.f)
		{
			HudNotices.RemoveAt(i);
		}
	}

	for (int32 i = FloatingDamages.Num() - 1; i >= 0; --i)
	{
		FloatingDamages[i].TimeRemaining -= DeltaTime;
		FloatingDamages[i].WorldLocation.Z += 260.f * DeltaTime;
		if (FloatingDamages[i].TimeRemaining <= 0.f)
		{
			FloatingDamages.RemoveAt(i);
		}
	}
}

void AAcePlayerController::TriggerHitConfirm()
{
	HitConfirmTimer = 0.22f;
	if (UAceAudioSubsystem* Audio = GetWorld() ? GetWorld()->GetSubsystem<UAceAudioSubsystem>() : nullptr)
	{
		Audio->PlaySfx(EAceSfxType::HitConfirm, 0.22f, FMath::FRandRange(0.95f, 1.1f));
	}
}

void AAcePlayerController::TriggerMissileWarning()
{
	const bool bWasActive = (MissileWarningTimer > 0.3f);
	MissileWarningTimer = 1.65f;
	if (!bWasActive)
	{
		if (UAceAudioSubsystem* Audio = GetWorld() ? GetWorld()->GetSubsystem<UAceAudioSubsystem>() : nullptr)
		{
			Audio->PlaySfx(EAceSfxType::MissileAlarm, 0.35f, 1.0f);
		}
	}
}

void AAcePlayerController::PushFloatingDamage(const FVector& WorldPos, int32 Value, EAceHitFlag Flag)
{
	FAceFloatingDamage Entry;
	Entry.WorldLocation = WorldPos + FVector(FMath::FRandRange(-65.f, 65.f), FMath::FRandRange(-65.f, 65.f), FMath::FRandRange(20.f, 80.f));
	Entry.MaxDuration = (Flag == EAceHitFlag::Critical) ? 1.15f : 0.85f;
	Entry.TimeRemaining = Entry.MaxDuration;

	switch (Flag)
	{
	case EAceHitFlag::ShieldHit:
		Entry.Text = FString::Printf(TEXT("%d"), Value);
		Entry.Color = FLinearColor(0.3f, 0.85f, 1.f, 1.f);
		Entry.Scale = 1.05f;
		break;

	case EAceHitFlag::EnergyHit:
		Entry.Text = FString::Printf(TEXT("%d"), Value);
		Entry.Color = FLinearColor(1.f, 0.96f, 0.85f, 1.f);
		Entry.Scale = 1.08f;
		break;

	case EAceHitFlag::Critical:
		Entry.Text = FString::Printf(TEXT("%d CRIT!"), Value);
		Entry.Color = FLinearColor(1.f, 0.25f, 0.15f, 1.f);
		Entry.Scale = 1.42f;
		break;

	case EAceHitFlag::Evaded:
		Entry.Text = TEXT("MISS");
		Entry.Color = FLinearColor(0.65f, 0.85f, 1.f, 0.95f);
		Entry.Scale = 0.95f;
		break;
	}

	FloatingDamages.Add(Entry);
	if (FloatingDamages.Num() > 36)
	{
		FloatingDamages.RemoveAt(0);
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

	// Synthesized chime for Level-Ups & Enchant successes
	if (InText.Contains(TEXT("LEVEL UP")) || InText.Contains(TEXT("ENCHANT SUCCESS")) || InText.Contains(TEXT("VICTORY")))
	{
		if (UAceAudioSubsystem* Audio = GetWorld() ? GetWorld()->GetSubsystem<UAceAudioSubsystem>() : nullptr)
		{
			Audio->PlaySfx(EAceSfxType::LevelUp, 0.42f, 1.0f);
		}
	}
}

void AAcePlayerController::AccumulateVirtualCursor(const FVector2D& MouseDelta)
{
	// Full-screen free AceOnline cursor movement!
	VirtualCursor.X = FMath::Clamp(VirtualCursor.X + MouseDelta.X * CursorSensitivity, -0.95f, 0.95f);
	VirtualCursor.Y = FMath::Clamp(VirtualCursor.Y + MouseDelta.Y * CursorSensitivity, -0.95f, 0.95f);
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
	RuntimeTapLeft           = MakeAction(TEXT("IA_RuntimeTapLeft"),           EInputActionValueType::Boolean);
	RuntimeTapRight          = MakeAction(TEXT("IA_RuntimeTapRight"),          EInputActionValueType::Boolean);
	RuntimeThrottle          = MakeAction(TEXT("IA_RuntimeThrottle"),          EInputActionValueType::Axis1D);
	RuntimeBoost             = MakeAction(TEXT("IA_RuntimeBoost"),             EInputActionValueType::Boolean);
	RuntimeBarrelRollLeft    = MakeAction(TEXT("IA_RuntimeBarrelRollLeft"),    EInputActionValueType::Boolean);
	RuntimeBarrelRollRight   = MakeAction(TEXT("IA_RuntimeBarrelRollRight"),   EInputActionValueType::Boolean);
	RuntimeFireStandard      = MakeAction(TEXT("IA_RuntimeFireStandard"),      EInputActionValueType::Boolean);
	RuntimeFireAdvanced      = MakeAction(TEXT("IA_RuntimeFireAdvanced"),      EInputActionValueType::Boolean);
	RuntimeCycleTarget       = MakeAction(TEXT("IA_RuntimeCycleTarget"),       EInputActionValueType::Boolean);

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

	// Double-Tap A/D for authentic AceOnline Barrel Roll!
	RuntimeMappingContext->MapKey(RuntimeTapLeft,  EKeys::A);
	RuntimeMappingContext->MapKey(RuntimeTapRight, EKeys::D);

	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::SpaceBar);
	RuntimeMappingContext->MapKey(RuntimeBoost, EKeys::LeftShift);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollLeft, EKeys::Q);
	RuntimeMappingContext->MapKey(RuntimeBarrelRollRight, EKeys::E);
	RuntimeMappingContext->MapKey(RuntimeFireStandard, EKeys::LeftMouseButton);
	RuntimeMappingContext->MapKey(RuntimeFireAdvanced, EKeys::RightMouseButton);
	RuntimeMappingContext->MapKey(RuntimeCycleTarget, EKeys::Tab);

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

	// F1-F3 -> SP Skills | F4 -> Perf HUD | F5-F8 -> Enchant & Gamble | F9 -> +20 Bots
	RuntimeMappingContext->MapKey(RuntimeSkillF1,          EKeys::F1);
	RuntimeMappingContext->MapKey(RuntimeSkillF2,          EKeys::F2);
	RuntimeMappingContext->MapKey(RuntimeSkillF3,          EKeys::F3);
	RuntimeMappingContext->MapKey(RuntimeToggleTelemetry,  EKeys::F4);
	RuntimeMappingContext->MapKey(RuntimeEnchantStandard,  EKeys::F5);
	RuntimeMappingContext->MapKey(RuntimeEnchantAdvanced,  EKeys::F6);
	RuntimeMappingContext->MapKey(RuntimeEnchantArmor,     EKeys::F7);
	RuntimeMappingContext->MapKey(RuntimeGambleWeapon,     EKeys::F8);
	RuntimeMappingContext->MapKey(RuntimeStressTestWave,   EKeys::F9);

	// Instant Repair Kits (Z / X / V) & Supply Shop (B)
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
