# Changelog

Bitácora del proyecto LittleLights. Registra el estado actual del desarrollo y el historial de cambios por fecha.

## Cómo actualizar

- Al terminar una sesión, actualiza la sección **Estado actual**.
- Agrega una entrada nueva en **Historial** con la fecha, qué se hizo y qué sigue.
- Usa una fecha por entrada, en orden descendente.

## Estado actual

Última actualización: 2027-01-02

### Reciente

- Videos nuevos en los paneles de agacharse y saltar del Tutorial A, sin textos de depuración. Sustituyen el contenido de `Content/Movies/CrouchUnderTut_Vid.mp4` y `JumpOverTut_Vid.mp4` con el mismo nombre, así que `WBP_TutorialPanel` no cambia. Los videos deben vivir en `Content/Movies` para entrar en la build empaquetada.
- Ventana de opciones con el aspecto "Runa" del menú principal, la misma desde el menú y desde pausa.
- Pantalla de carga en todos los cambios de mapa (`ULLLoadingScreenSubsystem`): el nivel no arranca hasta que sus subniveles iniciales están cargados y visibles.
- Fix del foco en los menús: con Settings abierto, las flechas y Enter ya no mueven el menú principal ni el de pausa que quedan detrás, y un clic en una zona vacía del menú principal ya no quita la selección.
- Nuevo aspecto del menú principal ("Runa"): opciones solo con texto, la elegida en cian con brillo y una runa a la izquierda. La advertencia de partida nueva aparece en el lugar de la lista, sin fondo oscuro. El botón DEV queda oculto.
- Play en el menú principal empieza una partida limpia. Si hay partida guardada, antes muestra la advertencia `WBP_NewGameWarning`.
- Fix del conteo de piezas del tótem al usar Continuar: el HUD, los fragmentos del nivel y el tótem se restauran con las piezas ya entregadas o en mano. Las puertas `BP_FinalDoor` de la base quedan bloqueadas cuando su zona ya está completada. Probado por script en los tres tótems y en la base; falta una partida a mano.
- Fix del botón de salir en `WBP_PauseMenu`: ahora guarda la partida (`SaveGameAndCapturePlayer`) y cierra el juego al completarse el guardado. Probado en juego por Josue el 2026-12-30.
- `BP_TutorialManager_Base` migrado a C++ (`ALL_TutorialManager`): BeginPlay, carga de DataTable, ShowDialogue/ShowNextDialogue, secuencia, panel, bloqueo de movimiento y cierre viven en C++. El Blueprint queda con dos hooks UI y un stub `Close Dialogue` para la secuencia.
- Fix de cierre de diálogo: `CloseDialogue` cierra siempre la ventana (antes no hacía nada si `DialogueActivated` era true). `KeepDialogueWindow` ahora conserva la ventana; los flags de playback se guardan siempre.
- Optimización de diálogo: caché `TMap` de DataTable, referencias/derivados cacheados, bind único de delegates, creación lazy del contenedor cuando el PlayerController aparece después de BeginPlay.
- Los hijos `BP_Tutorial_A_01` / `BP_Tutorial_B_02` se ajustaron para los `BlueprintNativeEvent` y el director BP de `IntroTutoA_01` se recompiló con los pines nuevos.
- Verificación: build UBT verde y ejecución standalone en `Tutorial_A_03` con `DialogueDisplaying 0` sin errores de runtime.
- Sprint migrado a C++: `ULL_Sprint_Ability` controla velocidad (`SprintSpeed`, `MaxWalkSpeed`) y stamina (drain 1/s, recovery 0.4/s, tope `MaxStamine`), emite `OnStamineChanged` y ya no depende de `Update` en Blueprint. `BP_Sprint_Ability` queda sin lógica de stamina.
- Fix del bug de rejugar: al volver al menú y empezar de nuevo, el nivel siguiente (Tutorial C) reanudaba progreso viejo de otra partida y dejaba al jugador teleportado fuera del mapa. El progreso medio nivel ahora queda ligado al nivel donde se capturó (`FLLGameSaveData::MidLevelProgressLevel`) y `SaveFileLoaded` solo reanuda si coincide con el nivel que se está cargando.
- Migración de `BP_Totem` a C++ completada: componentes, timelines con curvas nuevas (`Content/Curves/Totem`), lógica de descubrimiento/entrega/completado, y `BP_Totem` reducido a `TotemPiecePaths`.
- Fix de visibilidad de piezas entregadas tras cargar partida.
- Fix en la cola de movimiento de piezas: el final del timeline se registra aunque falte la curva, evitando que el tótem se atasque.
- Verificación PIE en `Tottem_B_Map` y revisión de las 12 instancias de `BP_Totem` en mapas.
- Rework del sistema de guardado (`ULLGameManager` → `ULLCustomSaveGame` → `FLLGameSaveData`).
- Menús de opciones y ajustes de usuario (GemUserSettings, fondo negro en `WBP_Options`).

### En progreso

- Limpieza de la UI de stamina: `WBP_HUD` ya usa `NewStamina / MaxStamine` sin `Lerp(0, 0.5, ...)` y pulsa `BroadcastStamina()` tras bindear el delegate.

### Pendiente

- `ALL_GameModeBase::StartBeastTimer` y `SpawnBeast_Debug` llaman a `SpawnBeast_Implementation` (vacía) y se saltan el override de Blueprint. Llamar a `SpawnBeast()` directamente: el Blueprint ya aplica el delay `TimeToBeast`.
- Eliminar `Stamine`/`CurrentStamine` de `APlayerCharacter` cuando se rewireen los consumidores restantes (`LLGame_HUD`, `MainPlayer_DebugHUD`, BPs). Hoy son espejo de solo lectura sincronizado desde la ability.

### Próximos pasos

- Save system: cerrar gaps detectados (2026-10-01). Piezas en mano no persistidas, orbe y antorcha nunca guardados, posición solo al entregar pieza. Plan en 5 fases; arrancar por piezas en mano + orbe + antorcha.

## Historial

### 2027-01

- **2027-01-02** — Videos nuevos de agacharse y saltar en el Tutorial A, grabados por Josue. Falta verlos en los paneles dentro del juego.
- **2027-01-01** — Textos en inglés corregidos en las cuatro imágenes del final (`Story_Final__01_01` a `Story_Final__04_01`, las que muestra `WBP_LevelCredits`). Los dibujos no cambian, y los ajustes de las texturas tampoco. Verificado en un proceso nuevo: los píxeles coinciden con los PNG de origen y las cuatro imágenes se ven bien dentro del widget. Falta ver el final completo jugando.
- **2027-01-01** — Flecha de los paneles de ayuda en el azul del menú. El tinte de la fila `ArrowUp` de `DT_TextImgRows` pasa de turquesa a #A8F1FF, el mismo color del texto resaltado. La textura `ArrowWhite` y el tamaño no cambian.

### 2026-12

- **2026-12-31** — Azul del menú en los textos resaltados. El estilo `Highlight` de `DT_RichTextStyleSettings` pasa de turquesa a cian claro (#A8F1FF) con borde azul, como la opción elegida en `WBP_ButtonMenu`. Se aplica a los diálogos y a los paneles de ayuda. La fuente, el tamaño y el estilo `Default` no cambian. El icono de flecha de los paneles sigue turquesa porque es una imagen.
- **2026-12-31** — Diálogo saltado en Tutorial B. Antes de la cueva de los golems, el índice 1 de `GolemBase` se reemplazaba por el 2 en menos de medio segundo. `BP_TutorialDialogueTrigger_Base` seguía activo durante el segundo que espera antes de destruirse, y la malla de Lucas podía tocar la zona dos veces: cada toque avanzaba un diálogo. Ahora el trigger pone `bEnabled` en falso al activarse, salvo que `bDestroyAfterActivation` sea falso. También evita que un panel de ayuda se abra dos veces. Verificado por script: los 14 diálogos de Tutorial B salen una vez y en orden, y los de Tutorial A y C siguen funcionando. Falta probarlo a mano.
- **2026-12-31** — Dos fallos de Apply & Save en `WBP_Options`. Fuera del editor, con el sistema en inglés, la lista mostraba "1,920 x 1,080" y se guardaba una resolución de 1x1; ahora los números van sin separador de miles. La casilla Full Screen abría siempre desmarcada y guardar pasaba el juego a ventana; ahora abre según el modo actual (el modo sin bordes cuenta como pantalla completa). Probado por script en `-game`: pantalla completa, ventana y sin bordes, y guardar, volver a abrir el menú y ver los mismos valores. Falta probarlo a mano.
- **2026-12-31** — `WBP_Options` y `WBP_AudioPanel` con el aspecto "Runa": fondo oscuro a pantalla completa, título en Spartan Bold, etiquetas en mayúsculas gris azulado, y lista, casillas y barra de audio con los colores del menú. Apply & Save y Close van en vertical, con runa. La fila con el foco o el ratón se pone en cian (`HighlightRow`) y el límite de FPS activo queda en cian (`HighlightFrameRate`), ambos llamados desde `Event Tick`. Navegación explícita entre filas para recorrerlas todas con flechas o mando. `WBP_ButtonMenu` no cambia, ni tampoco lo que hace cada ajuste.
  - Probado por script: menú principal y pausa, teclado y mando simulados, 1920x1080 y 1280x720. Falta probarlo a mano.
- **2026-12-31** — Ajuste de historia en `DT_Dialogues`. La bestia atacó a todo el campamento, no solo a un amigo de Lucas: el guía y los demás niños desaparecieron. La línea de Lucas sobre el ataque (`GolemBase`, bloque 6, línea 4) ahora lo dice así. Verificado comparando la tabla en un proceso nuevo; falta leerla en el juego.
- **2026-12-30** — Mejora de los diálogos. `DT_Dialogues`: 24 líneas reescritas con las propuestas aprobadas por Josue, para dar más personalidad a los golems y acortar las explicaciones. Las dos líneas del chiste de los dibujos y el presupuesto (`GolemBase`, bloque 7) se quedan como estaban. Hablantes, IDs, orden y claves de localización no cambian. Verificado comparando la tabla en un proceso nuevo; falta leerlos en el juego.
- **2026-12-30** — Corrección de textos en inglés en tres Blueprints. `BP_LL_TotemA_GameMode`: nombre de la zona ("THE QUIET TREES"), título y ayuda de la bestia. `BP_Tutorial_A_01`: ayuda para cruzar el árbol. `BP_Tutorial_B_02`: ayudas de cruzar, agacharse y saltar. Solo cambian los textos; la lógica y los demás valores por defecto siguen igual. Verificado cargando los Blueprints en un proceso nuevo; falta verlos en el juego.
- **2026-12-30** — Corrección de los diálogos en inglés. `DT_Dialogues`: 68 líneas con gramática, ortografía y puntuación corregidas, sin cambiar el sentido. En `GolemBase` también se corrigen dos hablantes: la segunda línea del bloque 8 pasa a Speaker B y el bloque 5 muestra a Old Golem en lugar de Golem2. IDs, orden, visibilidad, etiquetas `<Highlight>` y claves de localización no cambian. Verificado cargando la tabla en un proceso nuevo y comparándola con la original; falta leerlos en el juego.
- **2026-12-30** — Pantalla de carga entre niveles. Al pasar de Tutorial C a Tutorial B, el juego arrancaba y el jugador ya caminaba unos 4 segundos antes de que apareciera el escenario. Unreal solo espera a los subniveles "Always Loaded" y `Tutorial_B_03_Environment` usa el método "Blueprint". `ULLLoadingScreenSubsystem` (C++) muestra "LOADING" con el estilo del menú Runa antes de cada carga de mapa, espera a los subniveles iniciales antes de `BeginPlay` y no se quita hasta que también estén listos los que pide el nivel al arrancar, por ejemplo al continuar una partida dentro de la zona del golem. No cambia mapas ni Blueprints.
  - Verificado con build UBT y por script: Tutorial C a B (también dentro del editor), los botones Play y Continue, la base, los tres tótems, el mapa final y el menú.
  - La pantalla queda fija, sin animación, mientras el mapa carga. Falta probarla a mano y en un build empaquetado.
  - Pendiente: dentro de Tutorial B, al entrar caminando a la zona del golem, su escenario (`Tutorial_B_03_Enviro_GolemBase`) aparece cerca de 1 segundo después. Es un cambio dentro del mismo nivel y no pasa por esta pantalla.
- **2026-12-30** — Foco en los menús. El botón Settings solo hacía visible `WBP_Options`: el foco seguía en el menú de atrás y Enter podía activar Exit Game o, en pausa, Quit Game. Ahora `WBP_MenuPrincipal` y `WBP_PauseMenu` escuchan `OnVisibilityChanged` del panel: al abrirse, la lista de atrás deja de recibir entrada y el foco pasa a Close; al cerrarse, vuelve a la opción que lo abrió. En el menú principal, un clic en una zona vacía daba el foco a la ventana del juego. Ahora el menú recibe ese clic y `OnFocusReceived` devuelve el foco a la última opción elegida (`LastFocus`, que se actualiza con el nuevo evento `OnSelected` de `WBP_ButtonMenu`)
  - Probado con teclado, mando y ratón simulados en el editor. Desde pausa, Quit Game y Main Menu siguen guardando antes de salir. Falta probar con un mando físico y la tecla Escape.
  - Pendiente: al pasar del teclado al mando, la primera pulsación de A no hace nada. En el menú de pausa, el clic en una zona vacía no se revisó.
- **2026-12-30** — Nuevo aspecto del menú principal, estilo "Runa". `WBP_ButtonMenu` pierde la barra blanca: texto Spartan Medium en mayúsculas, gris azulado en reposo y cian con brillo al elegirlo, con una runa a la izquierda que aparece en 0.18 s (`SelectAnim`). La selección sigue al foco y el ratón mueve el foco, así que solo hay una opción resaltada. La runa se elige por botón con `RuneTexture` (vacía = sin runa); las texturas están en `Content/UIX/MainMenu/Runes`. El orden pasa a Continue, Play, Settings, Exit Game; Continue no ocupa espacio sin partida guardada y el foco inicial va a la primera opción visible. `WBP_NewGameWarning` ocupa el lugar de la lista, sin fondo, con Go back elegido por defecto. El borrado y el guardado no cambian
  - `WBP_ButtonMenu` también se usa en Pausa, Opciones, Game Over y el menú de desarrollo: ahí cambian el texto y el brillo, sin runa.
  - El botón DEV está oculto, no eliminado: para recuperarlo, poner `Devmenu_btn` en `Visible` dentro de `WBP_MenuPrincipal`.
  - Probado por script: con y sin partida, ratón, teclado y mando simulados, 1920x1080 y 1280x720, y junto con el borrado de progreso, el conteo del tótem y las puertas. Falta probar con un mando físico.
  - Los dos fallos de foco que quedaron pendientes aquí se corrigen en la entrada de arriba.
- **2026-12-30** — Play borra el progreso anterior. `WBP_MenuPrincipal` revisa si existe el slot `LLSaveGame`: si existe, abre `WBP_NewGameWarning` (Cancel seleccionado por defecto); si no, empieza directo. Al confirmar llama a `ULLGameManager::DeleteSaveGame()`, que borra el archivo y el estado en memoria (incluido `CompletedTotems`), y abre `Tutorial_A_03`. Cancelar no modifica el save. Los ajustes no se tocan. `WBP_NewGameWarning` expone `Title_Text`, `Body_Text`, `Cancel_btn` y `Confirm_btn`, el evento `OpenWarning` y los dispatchers `OnConfirmed` / `OnCancelled`. Verificado por script en standalone: sin save, cancelar y luego Continuar, y confirmar. Falta probarlo a mano con teclado y mando.
- **2026-12-30** — Conteo de piezas del tótem y puertas de zonas completadas. Al continuar una partida, `RestoreLevelProgress` marcaba las piezas como entregadas en el tótem, pero no avisaba a `WBP_TotemPieces`, que cuenta por eventos: el HUD empezaba vacío y terminaba con una pieza faltante aunque el tótem las tuviera todas. Ahora `ALL_Tottem::RestoreDeliveredPieces` repite esos avisos, oculta cada fragmento por su propio `PieceType` (en Totem B y C las ranuras A y B apuntan al fragmento de la otra, y se ocultaba el equivocado) y completa el tótem si ya estaban las tres. Los fragmentos en mano ya no reaparecen en el nivel. Entregar varias piezas a la vez ya no llena ranuras de más, porque `ALL_PlayerState::ClearTotemPieces` avisa una sola vez. Además, `ADoorBase::LockIfLevelCompleted` bloquea en el Lobby las puertas cuyo `LevelID` ya está en `CompletedTotems`; las puertas de salida de los niveles no cambian. Verificado con build UBT y por script (`-game -nullrhi`): continuar con piezas entregadas o en mano, entregar tres a la vez, los tres tótems, las puertas de la base y las tres salidas. Falta una partida completa a mano.
- **2026-12-27** — El portal final ahora exige los tótems A, B y C, en cualquier orden. `LevelsCompleted` solo guarda el último tótem terminado, así que terminar solo C abría el final y terminar A después de C lo volvía a cerrar. `FLLGameSaveData::CompletedTotems` guarda cada tótem y `BP_Portal` usa `ULLGameManager::IsTotemCompleted` / `AreAllTotemsCompleted`. Los saves anteriores solo recuperan el último tótem terminado. Probado por script en el hub; falta una partida completa a mano.
- **2026-12-27** — Nuevo grito de la bestia. `MonsterScream_Cue` usa ahora `Content/Audio/SFX/Monster_Roar_02` en lugar de `Angel_Pilgrim_Scream_-_Dark_Souls_3_Scary_Sound_Effect`, que se eliminó por quedar sin referencias. El cue conserva nombre, ruta, volumen 0.75 y pitch 1.0, así que `BP_AIBeast` y `BP_LL_GameModeBase` no cambian. Fuente: "Monster Roar 02" de zerokingfull (Freesound), https://pixabay.com/es/sound-effects/horror-monster-roar-02-102957/, Pixabay Content License. El MP3 se convirtió a WAV de 16 bits para importarlo. Verificado headless en UE 5.4: el cue carga con el wave nuevo y ambos Blueprints siguen referenciándolo. El sonido nuevo es unos 5 LU más fuerte que el anterior; falta escucharlo en el juego.
- **2026-12-27** — Continuar en Tutorial C: `DT_MapsData` no tenía fila para `TutorialC`, así que `WBP_MenuPrincipal` dejaba `LevelToLoad` en su valor por defecto (`Tutorial_A_03`). Se agregó la fila `NewRow_5` (`TutorialC` → `Tutorial_C_01_PreGolemBase`). Verificado en standalone (`-game -nullrhi`) en copia aislada: un save con `InLevel=TutorialC` abre Tutorial C y uno con `TutorialB` sigue abriendo `Tutorial_B_03`. Además, `BP_Tutorial_C_01` tenía `InLevel=TutorialA`, así que al entrar a Tutorial C el save en disco quedaba en `TutorialA`; ahora es `TutorialC` (sin overrides en los mapas). Verificado: entrar desde Tutorial A, cerrar sin guardar y Continuar reabre Tutorial C; un save con progreso en Tutorial C restaura la posición del jugador; un progreso con `MidLevelProgressLevel=TutorialA` no se reanuda en Tutorial C. `BP_Tutorial_B_02` tenía el mismo `InLevel=TutorialA`; ahora es `TutorialB` (sin overrides en los mapas). Verificado: entrar a Tutorial B desde Tutorial C, cerrar sin guardar y Continuar reabre `Tutorial_B_03`; un progreso con `MidLevelProgressLevel=TutorialC` no se reanuda en Tutorial B. Con progreso propio de Tutorial B, `IntroTutorial` caminaba al jugador de vuelta a la entrada después de restaurar la posición; ahora `BP_Tutorial_B_02` omite solo esa caminata cuando el save tiene `bHasMidLevelProgress` y tanto `InLevel` como `MidLevelProgressLevel` son `TutorialB` (misma condición que `bResume` en `ALL_GameModeBase::SaveFileLoaded`). El golem y su primer diálogo se siguen ejecutando al reanudar, porque el avance de los diálogos no se guarda. Verificado: al reanudar cerca y lejos de la entrada la posición se mantiene 36 s, y después del primer diálogo responden el movimiento, los diálogos siguientes y la salida del nivel, igual que en una entrada normal.
- **2026-12-26** — `WBP_PauseMenu`: el botón de salir solo se suscribía a `OnSaveGameCompleted` y nada iniciaba el guardado. Ahora llama a `SaveGameAndCapturePlayer` tras el bind y el callback solo ejecuta `Quit Game`. Compila sin errores; probado en juego por Josue el 2026-12-30. Verificación de la auditoría del 2026-12-16: el mismatch `TargetActor`/`TargetPlayer` es un falso positivo (`BP_AIBeastController` usa `BT_AIBeast_3` con `BB_AIBeast_2`, que sí tiene `TargetActor`). Sigue: corregir el timer de `SpawnBeast`.
- **2026-12-07** — Migración de `BP_TutorialManager_Base` a `ALL_TutorialManager` (C++). Se movieron BeginPlay, caché de DataTable, `ShowDialogue`/`ShowNextDialogue`, `DialogueEnded`, `CloseDialogue`, panel tutorial, secuencia, movimiento y Tick. Las funciones que los hijos/secuencias sobreescriben (`ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `PauseSequence`, `PlaySequence`) pasaron a `BlueprintNativeEvent`; `ShowTutorialWidget` se publica al Blueprint por reflexión y los hooks UI quedan en BP. Fixes: cierre de diálogo con `DialogueActivated` true, `KeepDialogueWindow` real, flags de playback siempre asignados, creación lazy del widget cuando el controller aún no existe, y recompilación del director BP de `IntroTutoA_01`. Verificado con build UBT y standalone en `Tutorial_A_03` (`DialogueDisplaying 0`, sin errores).
- **2026-12-05** — Sprint y stamina migrados de `BP_Sprint_Ability` a C++. `ULL_Sprint_Ability` ahora aplica `MaxWalkSpeed` (`SprintSpeed` 700 al correr, `WalkSpeed` 400 al soltar/agotar) y maneja stamina (drain 1/s, recovery 0.4/s, clamp 0..`MaxStamine` 8, respeta `bInfiniteSprint`), emitiendo `OnStamineChanged` desde C++. `APlayerCharacter` expone `WalkSpeed` y `ResetWalkSpeed()`; `SprintAction`/`SprintCancelled` solo arrancan/paran la ability por nombre y los tags (`GrantsTags`/`BlockedTags` en `CanStart`) siguen siendo la compuerta configurable en BP.
  - Lecciones: `AddMovementInput` clampa la escala a 1, la velocidad real es `UCharacterMovementComponent::MaxWalkSpeed`. `Update` es `BlueprintNativeEvent`, así que un evento en BP reemplaza el `Update_Implementation` nativo; se agregaron hooks virtuales planos `OnAbilityStarted`/`OnAbilityStopped`/`NativeTick` (llamados por `ULL_AbilityComponent`) que Blueprint no puede saltarse. `IsNativeActive()` respalda el stop cuando BP no corrió el start nativo.
  - UI: `OnStamineChanged` se emite al inicializar la ability, cada tick nativo y bajo demanda con `ULL_AbilityComponent::BroadcastStamina()` para refrescar tras bindear. En `WBP_HUD` el `SetPercent` inicial leía un pin de salida del `CustomEvent` fuera de su ejecución (siempre 0) y el `Lerp(0, 0.5, ...)` capaba la barra al 50%; ahora usa `NewStamina / MaxStamine` y pulsa `BroadcastStamina()` tras `AssignDelegate`.
  - `APlayerCharacter::Stamine`/`CurrentStamine` quedan como espejo legacy sincronizado desde la ability; pendiente eliminarlos tras rewirear `LLGame_HUD`, `MainPlayer_DebugHUD` y los BPs que aún los leen.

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
