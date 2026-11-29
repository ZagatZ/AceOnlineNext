#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AcePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

struct FAceHudNotice
{
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float TimeRemaining = 3.5f;
};

/**
 * PlayerController implementing authentic AceOnline cursor-follow virtual joystick steering,
 * runtime Enhanced Input bindings (4 Gears, SP skills, 6-stat RPG panel, Landing, Mothership War),
 * and a lightweight local combat notice feed for AAceHUD.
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

	/** Update virtual steering cursor from mouse delta (clamped to unit steering circle). */
	void AccumulateVirtualCursor(const FVector2D& MouseDelta);

	/** Normalized cursor position in [-1, 1] x [-1, 1] for AceOnline virtual joystick HUD & flight. */
	UFUNCTION(BlueprintPure, Category = "AceOnline|Input")
	FVector2D GetVirtualCursor() const { return VirtualCursor; }

	/** Toggle the AceOnline 6-stat allocation overlay ([K]). */
	void ToggleStatPanel() { bShowStatPanel = !bShowStatPanel; }
	bool IsStatPanelVisible() const { return bShowStatPanel; }

	/** Push a transient combat / progression notice (EVADE, LEVEL UP, KILL, MOTHERSHIP). */
	void PushHudNotice(const FString& InText, const FLinearColor& InColor, float Duration = 3.5f);
	const TArray<FAceHudNotice>& GetHudNotices() const { return HudNotices; }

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

	// AceOnline class switching, SP skills, camera toggle, AI wave, landing & RPG stats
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

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleLanding;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeToggleStats;

	UPROPERTY()
	TObjectPtr<UInputAction> RuntimeStartMothershipWar;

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
	float CursorSensitivity = 0.032f;
	bool bShowStatPanel = false;
	TArray<FAceHudNotice> HudNotices;
};
