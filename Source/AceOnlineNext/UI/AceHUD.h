#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AceHUD.generated.h"

/**
 * Lightweight C++ Canvas HUD for immediate playtesting without requiring UMG assets.
 * Renders:
 * - Center flight reticle
 * - Lock-on target box, distance, and lead-aim indicator
 * - Energy (HP), Shield, Boost, and Speed gauges
 * - Relative 2D tactical radar (BCU vs ANI)
 */
UCLASS()
class ACEONLINENEXT_API AAceHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawReticle(float CenterX, float CenterY);
	void DrawStatusBars(class AGearPawn* Gear, float ScreenW, float ScreenH);
	void DrawLockOnAndLead(class AGearPawn* Gear);
	void DrawRadar(class AGearPawn* Gear, float ScreenW, float ScreenH);
};
