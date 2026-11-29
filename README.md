# AceOnlineNext (Unreal Engine 5.8 C++)

Remake completo de arquitectura y vertical slice jugable en **Unreal Engine 5.8 (C++)** inspirado en **AceOnline / AirRivals**, diseñado desde cero para **Nation Wars / Mothership Battles** con **100+ jugadores simultáneos** sin lag ni picos de Garbage Collector.

---

## Todos los Sistemas Implementados (Milestones 1 → 6)

### 1. Red de Alta Concurrencia & Motor Anti-Lag
- **Iris Replication System** configurado en [`DefaultEngine.ini`](Config/DefaultEngine.ini) con filtrado espacial y servidor dedicado a 30 Hz.
- **Vuelo Arcade 6-DoF en Red** ([`UGearFlightMovementComponent`](Source/AceOnlineNext/Movement/GearFlightMovementComponent.cpp)): control clásico con **anillo y cursor virtual**, predicción en cliente, reconciliación autoritativa y replicación cuantizada (`FVector_NetQuantize10`).
- **Zero-GC Object Pooling:** [`UProjectilePoolSubsystem`](Source/AceOnlineNext/Combat/ProjectilePoolSubsystem.cpp) (hasta 1024 proyectiles) y [`UExplosionPoolSubsystem`](Source/AceOnlineNext/Combat/ExplosionPoolSubsystem.cpp) (hasta 256 explosiones con ondas expansivas) eliminan por completo las pausas de Garbage Collection durante guerras masivas.

### 2. Los 4 Gears Clásicos (`[1]`–`[4]`) + Habilidades SP (`[F1]`–`[F3]`)
- **Modelos 3D procedurales diferenciados** con colores de facción (**Azul BCU** / **Rojo ANI**) y postquemadores que brillan al activar **Boost**.
- **`1` B-Gear:** equilibrado, salva de 3 misiles, **`F1` = Air Bombing** (6 misiles).
- **`2` I-Gear:** máxima velocidad/giro, **`F1` = Frenzy** (+75% cadencia + boost).
- **`3` A-Gear:** tanque blindado con hover, **`F1` = Siege Mode** (torreta aérea anclada).
- **`4` M-Gear:** soporte con **vuelo en reversa (`S`)**, **`F1` = Repair Field** (cura Escudo y Energía en área).
- **Barrel Roll evasivo (`Q`/`E`)** que rompe el Lock-On de misiles enemigos entrantes (con alerta **`!! MISSILE INCOMING !!`**).

### 3. Progresión RPG de 6 Stats (`[K]`) + Persistencia en Disco (`UAceSaveGame`)
- **`[5]` Attack**, **`[6]` Defense**, **`[7]` Fuel**, **`[8]` Spirit**, **`[9]` Agility** (activa **`EVADE!`**), **`[0]` Shield**.
- Nivel, XP, SPI, K/D, stats y equipamiento se guardan automáticamente en disco (`UAceSaveGame`) y se recargan al iniciar.

### 4. Hangar Factory, Encantamiento `+0` a `+15`, Gamble Cards & Repair Kits (`[H]`)
- **`[F5]` Encantar Arma Estándar**, **`[F6]` Encantar Misiles**, **`[F7]` Encantar Armadura**: seguro hasta `+5`, riesgo progresivo de `+6` a `+15` con **Protect Cards** automáticas.
- **`[F8]` Gamble Card (300 SPI):** rerollea prefijos/sufijos clásicos (*Hyper*, *Vanguard*, *Hawkeye*, *Sonic*, *of Destruction*, *of Reattack*, *of Salvo*, *of Cooling*).
- **`[B]` Supply Bundle (600 SPI):** compra +5 Kits de Escudo/Energía/SP y +1 Protect Card.
- **Kits instantáneos en combate:** **`[Z]` Shield Kit**, **`[X]` Energy Kit**, **`[V]` SP Kit**.

### 5. Nation War Completa: Motherships, Strategic Points, Base Pads, Warp Gates & Formaciones
- **Motherships (`M`)** con barras de jefe arriba en pantalla y torretas antiaéreas automáticas (`[M]` reinicia la guerra).
- **Strategic Points (`S`)**: destruir una torre SP enemiga abre brecha en el escudo de la Mothership rival (`-3500`) y otorga `+600 XP / +900 SPI`.
- **Base Landing Pads (`H`)**: acércate a tu plataforma aliada y pulsa **`[L]`** para aterrizar y reparar al instante.
- **Warp Gates (`W`)**: atraviesa los portales brillantes para saltar entre la **Zona Frontline** y **High Orbit**.
- **Formaciones (`[G]`)**: alterna y comparte con aliados cercanos *Triangle (+15% ATK)*, *Arrow (+15% Speed)*, *Diamond (+18% DEF)* y *Star (+10% Evade & Shield Regen)*.

### 6. Prueba de Estrés (100+ Gears) & Telemetría (`[F4]`, `[P]`, `[F9]`)
- **`[F4]`:** abre el panel de **Telemetría en vivo** (FPS, ms/frame, Gears activos, uso de pools con 0 GC, modo de red).
- **`[P]`:** spawnea +6 bots IA | **`[F9]`:** spawnea **+20 bots IA** de golpe para probar 100+ naves peleando a la vez.

---

## Scripts de 1 Clic (Windows + UE 5.8)

**Actualizar desde GitHub, compilar y abrir Unreal Editor:**
```powershell
.\Scripts\UpdateAndLaunch.ps1
```

**Lanzar un Servidor Dedicado local + 2 Clientes conectados por red (`127.0.0.1:7777`):**
```powershell
.\Scripts\LaunchMultiplayerTest.ps1 -MapName MapaTest -ClientCount 2
```
