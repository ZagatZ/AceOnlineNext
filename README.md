# AceOnlineNext (Unreal Engine 5.8 C++)

Remake moderno en **Unreal Engine 5.8 (C++)** de **AceOnline / AirRivals**, diseñado desde cero para soportar batallas masivas (**Nation Wars / Mothership Battles**) con 100+ jugadores simultáneos sin cuellos de botella de rendimiento ni GC spikes.

## Sistemas Implementados (hasta Milestone 3)
- **Red de Alta Concurrencia (Iris + Quantized Flight):**
  - `UGearFlightMovementComponent`: vuelo arcade 6-DoF con cursor virtual en anillo (estilo clásico de AceOnline), predicción en cliente, reconciliación autoritativa en servidor y replicación cuantizada (`FVector_NetQuantize10`).
  - `UProjectilePoolSubsystem` + `AGearProjectile`: pool reciclable de hasta 1024 proyectiles simultáneos sin pausas de Garbage Collector.
- **Los 4 Gears Jugables (`1`–`4`) con Silueta 3D Procedural y Livery de Facción (`BCU` Azul / `ANI` Rojo):**
  - **`1` B-Gear:** equilibrado, salva de 3 misiles, **`F1` = Air Bombing** (descarga de 6 misiles).
  - **`2` I-Gear:** interceptor de alta velocidad y giro rápido, **`F1` = Frenzy** (+75% cadencia + boost).
  - **`3` A-Gear:** tanque aéreo blindado con hover, **`F1` = Siege Mode** (anclado en el aire con fuego masivo).
  - **`4` M-Gear:** soporte ágil con vuelo en reversa (`S`), **`F1` = Repair Field** (cura Escudo y Energía en área).
- **Progresión RPG clásica de AceOnline (6 Atributos + Nivel + XP + SPI):**
  - **`[K]` Panel de Stats:** invierte puntos con **`[5]` Attack**, **`[6]` Defense**, **`[7]` Fuel**, **`[8]` Spirit**, **`[9]` Agility** (probabilidad de **`EVADE!`**), **`[0]` Shield**.
  - Derribar enemigos y Motherships otorga **XP** y **SPI**, sube de nivel (+3 puntos de stat) y conserva tu build al respawnear.
- **Mothership War (`BCU` vs `ANI`) + Base Landing Pads:**
  - Dos **Motherships** gigantes (`AAceMothership`) con barras de Escudo/Energía en la parte superior del HUD y torretas antiaéreas automáticas.
  - **Base Landing Pads (`AAceLandingPad`):** acércate a tu base marcada con **`[H]`** en el radar y pulsa **`[L]`** para aterrizar y reparar rápidamente Escudo, Energía, SP y Boost.
  - **Bots IA (`AAceAIGearController`):** pelean entre sí y asaltan la Mothership enemiga; pulsa **`[P]`** para invocar +6 bots extra y **`[M]`** para iniciar una nueva Mothership War.
- **HUD Táctico + Radar 3D de Altura (`AAceHUD`):**
  - Radar con flechas de altitud (`^` arriba / `v` abajo), `M` para Motherships y `H` para tu Base, más indicador de *lead*, caja de *Lock-On* y feed de eventos de combate.

## Cómo Compilar y Abrir en tu PC (Windows + UE 5.8)
```powershell
git pull
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" AceOnlineNextEditor Win64 Development -Project="C:\Users\badan\AceOnlineNext\AceOnlineNext.uproject" -WaitMutex -FromMsBuild
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Users\badan\AceOnlineNext\AceOnlineNext.uproject"
```
