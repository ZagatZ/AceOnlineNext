#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AceHUD.generated.h"

class AGearPawn;

/**
 * Lightweight C++ Canvas HUD replicating AceOnline's classic flight/MMO UI:
 * - Virtual steering ring + cursor + boresight reticle
 * - World-space IFF markers (Gears, Motherships, Base Pads) + lock-on & lead indicator
 * - Mothership War top boss bars & victory banner
 * - Shield / Energy / SP / Boost / Heat / Missile / XP gauges
 * - Toggleable 6-stat RPG character build window ([K])
 * - 3D-altitude tactical radar (^ above / v below / M Mothership / H Base)
 * - Live combat & progression feed (EVADE, XP/SPI, LEVEL UP)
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
	void DrawCombatNotices(float ScreenW);
	void DrawLockOnAndLead(AGearPawn* Gear);
	void DrawRadar(AGearPawn* Gear, float ScreenW, float ScreenH);
};
