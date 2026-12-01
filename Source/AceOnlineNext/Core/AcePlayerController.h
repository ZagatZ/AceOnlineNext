#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Data/GearTypes.h"
#include "AcePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

struct FAceHudNotice
{
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float TimeRemaining = 3.5f;
};

struct FAceFloatingDamage
{
	FVector WorldLocation = FVector::ZeroVector;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Scale = 1.0f;
	float TimeRemaining = 0.95f;
	float MaxDuration = 0.95f;
};

/**
 * PlayerController implementing authentic AceOnline full-screen free mouse cursor aiming,
 * runtime Enhanced Input bindings (double-tap A/D barrel roll, Tab targeting, 4 Gears, SP skills,
 * 6-stat RPG panel, Hangar/Enchanting, Kits, Formations, Landing, Telemetry),
 * floating 3D damage popups, and local SFX feedback.
 */
UCLASS()
class ACEONLINENEXT_API AAcePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AAcePlayerController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	/** Lazily constructs default runtime Enhanced Input actions if not yet built. */
	void EnsureDefaultFlightInputs();

	/** Update free on-screen AceOnline cursor in [-0.95, +0.95] x [-0.95, +0.95]. */
	void AccumulateVirtualCursor(const FVector2D& MouseDelta);

	UFUNCTION(BlueprintPure, Category = "AceOnline|Input")
	FVector2D GetVirtualCursor() const { return VirtualCursor; }

	// Overlay toggles
	void ToggleStatPanel()      { bShowStatPanel = !bShowStatPanel; if (bShowStatPanel) bShowHangarPanel = false; }
	void ToggleHangarPanel()    { bShowHangarPanel = !bShowHangarPanel; if (bShowHangarPanel) bShowStatPanel = false; }
	void ToggleTelemetryPanel() { bShowTelemetryPanel = !bShowTelemetryPanel; }

	bool IsStatPanelVisible() const      { return bShowStatPanel; }
	bool IsHangarPanelVisible() const    { return bShowHangarPanel; }
	bool IsTelemetryPanelVisible() const { return bShowTelemetryPanel; }

	// Combat feedback flashes & SFX
	void TriggerHitConfirm();
	void TriggerMissileWarning();
	bool IsHitConfirmActive() const    { return HitConfirmTimer > 0.f; }
	bool IsMissileWarningActive() const{ return MissileWarningTimer > 0.f; }

	/** Push a rising 3D-projected AceOnline floating damage popup (HIT / CRIT! / MISS). */
	void PushFloatingDamage(const FVector& WorldPos, int32 Value, EAceHitFlag Flag);
	const TArray<FAceFloatingDamage>& GetFloatingDamages() const { return FloatingDamages; }

	/** Push a transient combat / progression notice. */
	void PushHudNotice(const FString& InText, const FLinearColor& InColor, float Duration = 3.5f);
	const TArray<FAceHudNotice>& GetHudNotices() const { return HudNotices; }

	UPROPERTY()
	TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimePitchYaw;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeRoll;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeTapLeft;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeTapRight;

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

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeCycleTarget;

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
	TObjectPtr<UInputAction> RuntimeToggleTelemetry;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeEnchantStandard;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeEnchantAdvanced;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeEnchantArmor;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeGambleWeapon;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStressTestWave;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleCamera;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeSpawnAIWave;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleLanding;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleStats;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleHangar;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStartMothershipWar;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeCycleFormation;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeBuySupplyBundle;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeUseShieldKit;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeUseEnergyKit;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeUseSPKit;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatAttack;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatDefense;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatFuel;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatSpirit;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatAgility;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStatShield;

private:
	FVector2D VirtualCursor = FVector2D::ZeroVector;
	float CursorSensitivity = 0.022f;

	bool bShowStatPanel = false;
	bool bShowHangarPanel = false;
	bool bShowTelemetryPanel = false;

	float HitConfirmTimer = 0.f;
	float MissileWarningTimer = 0.f;

	TArray<FAceHudNotice> HudNotices;
	TArray<FAceFloatingDamage> FloatingDamages;
};
