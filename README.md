# AceOnlineNext (Unreal Engine 5 C++)

Base arquitectónica y prototipo en **Unreal Engine 5.4+ (C++)** para un MMO de combate aéreo inspirado en **AceOnline / AirRivals**, diseñado desde cero para soportar batallas masivas (100+ jugadores simultáneos) sin caídas de FPS ni cuellos de botella de red.

## Características incluidas en esta base
- **Iris Replication System** habilitado en `Config/DefaultEngine.ini` y `AceOnlineNextServer.Target.cs` para filtrado espacial y alta concurrencia.
- **Target de Servidor Dedicado** (`AceOnlineNextServer.Target.cs`) configurado a 30 Hz con ancho de banda ajustado.
- **Vuelo Arcade 6-DoF en Red** (`UGearFlightMovementComponent`):
  - Predicción en cliente + reconciliación autoritativa en servidor.
  - Estado replicado compacto con `FVector_NetQuantize10` (`FReplicatedFlightState`).
  - Boost con energía/regeneración, frenado aéreo, vuelo en reversa opcional (M-Gear) y *barrel roll* evasivo con cooldown.
- **Combate Dual + Lock-On** (`UGearWeaponComponent`):
  - Arma Estándar (disparo continuo) y Arma Avanzada (misiles guiados *homing* con detección por cono y rango a 10 Hz).
  - Filtrado de facciones (`BCU` vs `ANI`).
- **Object Pooling de Proyectiles** (`UProjectilePoolSubsystem` + `AGearProjectile`):
  - Pre-aloca proyectiles y los recicla en *round-robin* (hasta 1024 simultáneos) evitando picos de Garbage Collection durante *Mothership Wars*.
- **Gears Data-Driven** (`UGearDataAsset`):
  - Crea Data Assets para **B-Gear**, **I-Gear**, **A-Gear** y **M-Gear** desde el editor sin recompilar C++.
- **Listo para probar al instante (Zero-Asset Playtest)**:
  - **Controles automáticos** (`AAcePlayerController`): `Mouse` (Pitch/Yaw), `W/S` (Acelerar/Frenar), `A/D` (Roll), `Shift/Space` (Boost), `Q/E` (Barrel Roll evasivo), `Click Izquierdo` (Arma Estándar), `Click Derecho` (Misil con Lock-On).
  - **HUD táctico en C++** (`AAceHUD`): retícula central, barras de Escudo/Energía/Boost, velocímetro, caja de Lock-On + indicador de adelanto (*lead*), marcador `BCU vs ANI` y radar 2D relativo.
  - **Mallas temporales integradas** y **respawn automático** en `AAceGameMode` (4 s) para probar dogfights multijugador sin crear ningún asset previo.

## Cómo abrir, compilar y probar en tu PC (Windows / Linux)
1. Instala **Unreal Engine 5.4** (o **5.5** — si usas 5.5, cambia `"EngineAssociation": "5.4"` a `"5.5"` en `AceOnlineNext.uproject`).
2. Clona este repositorio y haz clic derecho en `AceOnlineNext.uproject` → **Generate Visual Studio project files** (o ábrelo directamente con **JetBrains Rider**).
3. Compila el target `AceOnlineNextEditor` (Development Editor) y abre el proyecto.
4. Crea o abre cualquier mapa vacío (por ejemplo *Open World* o *Basic*), coloca un par de `PlayerStart` en el aire (ej. Z = 3000) y pulsa **Play**:
   - Para probar multijugador: en los 3 puntos junto a **Play** selecciona **Net Mode: Play As Client** (o **Play As Listen Server**) y **Number of Players: 2** (o más).
   - El servidor asignará automáticamente facciones `BCU` y `ANI` para que puedas fijar blanco (*Lock-On*) y disparar misiles al otro jugador.
