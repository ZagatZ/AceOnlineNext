#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AceHUD.generated.h"

class AGearPawn;

/**
 * Full AceOnline C++ Canvas HUD:
 * - Virtual steering ring + cursor + boresight reticle + Hit-Confirm X + Missile Incoming warning
 * - World-space IFF markers (Gears, Strategic Points, Motherships, Base Pads, Warp Gates)
 * - Mothership War top boss bars & victory banner
 * - Shield / Energy / SP / Boost / Heat / Missile / XP / Kit / Formation gauges
 * - Toggleable 6-stat RPG build panel ([K]), Hangar & +15 Enchanting panel ([H]), and Perf Telemetry HUD ([F4])
 * - 3D-altitude tactical radar (^ above / v below / M Mothership / S Strategic Point / H Base / W Warp)
 */
UCLASS()
class ACEONLINENEXT_API AAceHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawReticle(float CenterX, float CenterY);
	void DrawMothershipBossBars(float ScreenW);
	void DrawStatusBars(AGearPawn* Gear, float ScreenW, float ScreenH);
	void DrawStatPanel(AGearPawn* Gear);
	void DrawHangarPanel(AGearPawn* Gear);
	void DrawTelemetryPanel(float ScreenW);
	void DrawCombatNotices(float ScreenW);
	void DrawLockOnAndLead(AGearPawn* Gear);
	void DrawRadar(AGearPawn* Gear, float ScreenW, float ScreenH);

	float SmoothedFrameTime = 0.016f;
};
