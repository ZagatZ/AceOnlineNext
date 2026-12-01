#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AceHUD.generated.h"

class AGearPawn;

/**
 * Authentic Classic AceOnline HUD layout in pure zero-asset C++ Canvas:
 * - Top-Left: Pilot Frame (Lv, Class, Energy/Shield/SP bars, SPI, Safe Zone badge)
 * - Top-Right: Circular rotating AceOnline Radar (^/v altitude, PvE mobs, Boss, M/S/H/W)
 * - Center: Curved Cockpit Arcs (Speed left, Overheat/Missile right, Booster bottom) + Free Mouse Aim Cursor
 * - World-Space: Diamond Lock-On brackets, Enemy HP/Shield bars, Rising 3D Floating Damage Numbers (HIT/CRIT/MISS)
 * - Bottom-Center: Classic AceOnline Skill/Kit Quickbar + full-width XP strip
 * - Overlays: [K] 6-Stat RPG Panel, [H] Hangar & +15 Enchant Factory, [F4] Perf/Pool Telemetry
 */
UCLASS()
class ACEONLINENEXT_API AAceHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawArc(float CX, float CY, float Radius, float StartDeg, float EndDeg, int32 Segments, const FLinearColor& Color, float Thickness);
	void DrawCockpitArcsAndCursor(AGearPawn* Gear, float ScreenW, float ScreenH);
	void DrawTopLeftPilotFrame(AGearPawn* Gear);
	void DrawMothershipBossBars(float ScreenW);
	void DrawBottomQuickbarAndXP(AGearPawn* Gear, float ScreenW, float ScreenH);
	void DrawStatPanel(AGearPawn* Gear);
	void DrawHangarPanel(AGearPawn* Gear);
	void DrawTelemetryPanel(float ScreenW);
	void DrawCombatNotices(float ScreenW);
	void DrawFloatingDamages();
	void DrawLockOnAndWorldMarkers(AGearPawn* Gear);
	void DrawCircularRadar(AGearPawn* Gear, float ScreenW, float ScreenH);

	float SmoothedFrameTime = 0.016f;
};
