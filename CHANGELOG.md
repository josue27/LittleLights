# Changelog

Bitácora del proyecto LittleLights. Registra el estado actual del desarrollo y el historial de cambios por fecha.

## Cómo actualizar

- Al terminar una sesión, actualiza la sección **Estado actual**.
- Agrega una entrada nueva en **Historial** con la fecha, qué se hizo y qué sigue.
- Usa una fecha por entrada, en orden descendente.

## Estado actual

Última actualización: 2026-11-03

### Reciente

- Fix del bug de rejugar: al volver al menú y empezar de nuevo, el nivel siguiente (Tutorial C) reanudaba progreso viejo de otra partida y dejaba al jugador teleportado fuera del mapa. El progreso medio nivel ahora queda ligado al nivel donde se capturó (`FLLGameSaveData::MidLevelProgressLevel`) y `SaveFileLoaded` solo reanuda si coincide con el nivel que se está cargando.
- Migración de `BP_Totem` a C++ completada: componentes, timelines con curvas nuevas (`Content/Curves/Totem`), lógica de descubrimiento/entrega/completado, y `BP_Totem` reducido a `TotemPiecePaths`.
- Fix de visibilidad de piezas entregadas tras cargar partida.
- Fix en la cola de movimiento de piezas: el final del timeline se registra aunque falte la curva, evitando que el tótem se atasque.
- Verificación PIE en `Tottem_B_Map` y revisión de las 12 instancias de `BP_Totem` en mapas.
- Rework del sistema de guardado (`ULLGameManager` → `ULLCustomSaveGame` → `FLLGameSaveData`).
- Menús de opciones y ajustes de usuario (GemUserSettings, fondo negro en `WBP_Options`).

### En progreso

- Fix anti-reanudación validado en copia aislada (`F:\ParallelsGames\LL_Test`). Falta recompilar el proyecto real: el editor abierto mantiene bloqueada `UnrealEditor-LittleLights.dll`.

### Pendiente

- Recompilar `LittleLightsEditor` con el editor cerrado y probar el flujo de rejugar en el proyecto real.
- Opcional: que "Nueva partida" en el menú llame `ULLGameManager::DeleteSaveGame()` para reiniciar también el estado en memoria (hoy solo se reinicia al borrar el save desde el menú dev).
- Cambios sin commitear: `batchBuld.bat`, `.idea/workspace.xml`, `global.json` eliminado (`global.json.bak` como respaldo).

### Próximos pasos

- Save system: cerrar gaps detectados (2026-10-01). Piezas en mano no persistidas, orbe y antorcha nunca guardados, posición solo al entregar pieza. Plan en 5 fases; arrancar por piezas en mano + orbe + antorcha.

## Historial

### 2026-11

- **2026-11-03** — Fix del bug de rejugar niveles: `BP_TutorialManager_Base::BeginPlay` guarda (`LevelChanged` + `SaveGame`) el estado que quedó en memoria del `ULLGameManager` (el subsistema vive todo el proceso) con el `InLevel` del mapa nuevo, antes de que el GameMode haga `LoadGame`. Al volver al menú y empezar otra partida, Tutorial C leía ese guardado como progreso del nivel y `RestoreLevelProgress` teleportaba a Venancio a la posición de otra partida, saltándose la intro. Se agregó `FLLGameSaveData::MidLevelProgressLevel`, se registra en `AddDeliveredPiece`/`CapturePlayerProgress`, y `ALL_GameModeBase::SaveFileLoaded` exige que coincida con `EnteringLevel`. Verificado headless en copia aislada: save viejo con `midLevel=TutorialA` ya no reanuda; save con `midLevel=TutorialC` sigue reanudando.
- **2026-11-01** — Migración de `BP_Totem` a C++ completada (`docs/superpowers/plans/2026-10-29-bp-totem-cpp.md`): componentes nativos, timelines con curvas nuevas en `Content/Curves/Totem`, descubrimiento/entrega/completado en C++, `BP_Totem` reducido a `TotemPiecePaths`. Incluye el fix de visibilidad de piezas entregadas tras cargar partida, la guarda de la cola de movimiento de piezas cuando falta la curva, y la verificación PIE + revisión de las 12 instancias de `BP_Totem` en mapas.

### 2026-10

- **2026-10-29** — Diseño y plan de migración de `BP_Totem` a C++ (`docs/superpowers/specs/2026-10-29-bp-totem-cpp-design.md`, `docs/superpowers/plans/2026-10-29-bp-totem-cpp.md`). Sin cambios de código todavía.

### 2026-09

- **2026-09-23** — Rework del sistema de guardado; cambios en el inicio de la secuencia de completado.

### 2026-08

- **2026-08-05** — `Update DefaultGame.ini`.
- **2026-08-04** — Fondo negro en `WBP_Options`; cambios en menús de GemUserSettings y opciones.

### 2026-06

- **2026-06-15** — Cambio de streaming level en la base del golem.
- **2026-06-05** — Fix Tutorial C: diálogos al inicio.
- **2026-06-03** — Null checks y fix en tarea de behavior tree del AI.
- **2026-06-02** — Update BP pond tutorial; fix `BP_Pond` desapareciendo.

### 2026-05

- **2026-05-26** — Conexión de UserSettings con el menú de opciones.
- **2026-05-18** — Update `BP_PlayerCharacter`; nueva cápsula de colisión para el monstruo y trace channels.
- **2026-05-13** — Cambios en el debug de texto del Beast.
- **2026-05-05** — Fix torch/stamina, delegates, spline e init bugs. Lightmaps de la base del golem.
- **2026-05-04** — Config de `CLAUDE.md`.
