# Migración de `BP_TutorialManager_Base` a `ALL_TutorialManager` (C++)

- **Fecha:** 2026-12-07
- **Estado:** propuesto. Pendiente de aprobación del usuario.
- **Clase destino:** `ALL_TutorialManager` (`Source/LittleLights/Public/Tutorial/LL_TutorialManager.h`, `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`)
- **Blueprint origen:** `/Game/Blueprints/LevelManagers/BP_TutorialManager_Base`
- **Objetivo:** mover a C++ la lógica de diálogo, secuencia, panel tutorial y bloqueo de movimiento del manager; dejar los Blueprints como subclases delgadas de datos/configuración.

---

## 1. Intención y porqué

`BP_TutorialManager_Base` contiene la orquestación de diálogos de los tutoriales: carga una fila de DataTable por `ID`, arranca el diálogo en un índice, pausa/reanuda una LevelSequence, bloquea el movimiento, muestra el panel de instrucciones y cierra el diálogo. Hoy vive en EventGraph con:

- casts repetidos por línea,
- búsqueda lineal de la DataTable en cada inicio,
- bind/unbind de delegates en cada diálogo,
- un cierre de ventana que depende de un struct vacío,
- nodos de debug (`PrintString`) y una condición que impide cerrar el diálogo si está activo.

La migración centraliza el comportamiento, elimina trabajo repetido y deja el flujo testeable y versionable en C++.

## 2. Decisiones fijas del usuario

1. **Enfoque C (híbrido):** clase C++ nueva, firmas de eventos y nombres de variables compatibles con los Blueprints hijos.
2. **Corregir bugs:** el cierre de diálogo debe funcionar aunque `DialogueActivated` sea verdadero. Los casts nulos se manejan con guardas.
3. **No cambiar el flujo de guardado:** `LevelChanged(InLevel)` + `SaveGame()` se conservan en `BeginPlay`.

### 2.1 Corrección de diagnóstico

El segundo “bug” reportado (fallback de `LevelChanged` al fallar el cast) no es un fallback: en el Blueprint, las ramas de éxito y de fallo de `DynamicCast<BP_PlayerCharacter>` se unen y **siempre** ejecutan:

```
LevelChanged(InLevel) -> SaveGame()
```

Por lo tanto el C++ debe ejecutar esas dos llamadas una vez en `BeginPlay`, independientemente de si el pawn/controller existe. No se eliminan.

## 3. Objetivos, no-objetivos y anti-objetivos

### Objetivos

- Portar a C++ todo el comportamiento del manager salvo el puente mínimo al widget de tutorial.
- Mantener los nombres de propiedades y eventos que usan `BP_Tutorial_A_01`, `BP_Tutorial_B_02`, `BP_Tutorial_C_01`, `BP_Tutorial01`, `BP_Tutorial02`, `BP_Tutorial03`, `BP_LevelManagerBase`, `BP_Maze_01` y `BP_TestLevel_01`.
- Mantener las secuencias `IntroTutoA_01`, `IntroTutorialC` y `Tutorial_B_MainSequence`, que llaman funciones del manager por nombre.
- Optimizar `ShowDialogue` / `ShowNextDialogue`: un solo pipeline, caché de DataTable y referencias, bind único de delegates.
- Corregir el cierre de diálogo cuando `DialogueActivated == true`.
- Mantener el guardado de nivel al entrar.

### No-objetivos

- No reescribir `WBP_TutorialContainer` ni su stack de CommonUI.
- No modificar `LL_PlayerControllerBase::ShowDialogue`, `ShowNextDialogue` ni `ULL_PlayerOverlay`.
- No cambiar el formato de guardado ni `ULLGameManager`.
- No rediseñar el arte ni el contenido de los diálogos.
- No convertir otros Blueprints.
- No renombrar clases legacy.
- **Excepción de visibilidad:** `ALL_PlayerControllerBase::ChangeToGameInput` pasa de `protected` a `public`. Sin cambio de lógica.

### Anti-objetivos

- Que la lógica corra dos veces (C++ y Blueprint) al terminar la migración.
- Perder los valores de `DialoguesDT`, `DialoguesID`, `InLevel` u otros overrides de los Blueprints hijos.
- Romper los event tracks de las secuencias que llaman `Close Dialogue`, `ShowDialogue`, `ShowNextDialogue`, `PauseSequence` o `InstructionHighlight`.
- Introducir dependencias duras de C++ a clases Blueprint concretas.
- Cambiar el orden observable de pausa/cierre/reanudación.

## 4. Estado actual relevante

### 4.1 Jerarquía

```
BP_TutorialManager_Base (Actor)
├── BP_Tutorial_A_01
├── BP_Tutorial_B_02
├── BP_Tutorial_C_01
└── BP_LevelManagerBase
    ├── BP_Maze_01
    ├── BP_TestLevel_01
    ├── BP_Tutorial01
    ├── BP_Tutorial01_B
    ├── BP_Tutorial02
    └── BP_Tutorial03
```

Todos heredan las variables y eventos del manager. Cualquier renombrado debe hacerse en el padre y verificarse en los hijos.

### 4.2 Referencias externas detectadas

- `Content/Sequence/IntroTutoA_01.uasset`: llama `Close Dialogue`, `ShowDialogue`, `ShowNextDialogue`, `PauseSequence`.
- `Content/Sequence/IntroTutorialC.uasset`: llama `ShowDialogue`, `ShowNextDialogue`, `PauseSequence`.
- `Content/Sequence/Tutorial_B_MainSequence.uasset`: llama `InstructionHighlight`, `ShowNextDialogue`, `PauseSequence`.
- Los managers hijos llaman `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `PauseSequence`, `PlaySequence`.

`Close Dialogue` contiene espacio y no puede ser un identificador C++. Se conserva un stub Blueprint que reenvía a `ALL_TutorialManager::CloseDialogue`.

### 4.3 Variables del Blueprint

| Variable BP | Tipo | Uso | Destino |
|---|---|---|---|
| `In Level` | `ELLMapsIndexEntry` | Nivel actual para guardado | C++ `InLevel` |
| `DialoguesDT` | `UDataTable*` | Tabla de diálogos | C++ |
| `DialoguesID` | `FString` | ID de fila a cargar | C++ |
| `Dialogue Lines` | `TArray<FLL_DialogueLineStruct>` | Líneas cargadas de la fila | C++ `DialogueLines` |
| `LevelSequence` | `ALevelSequenceActor*` | Secuencia del tutorial | C++ |
| `TutorialWBP` | `WBP_TutorialContainer_C*` | Contenedor UI creado en BeginPlay | C++ como `UUserWidget*` |
| `BP Player Controller` | `BP_PlayerController_C*` | Controller cacheado | C++ como `ALL_PlayerControllerBase*` |
| `BP LLGame HUD` | `BP_LLGame_HUD_C*` | HUD cacheado | C++ como `ALLGame_HUD*` |
| `InDialogue` | `int32` | Índice de línea a mostrar | C++ |
| `DialogueActivated` | `bool` | Hay diálogo activo | C++ |
| `KeepDialogueWindow` | `bool` | No cerrar ventana al terminar | C++ |
| `Player Can Move` | `bool` | Restaurar movimiento al cerrar | C++ `PlayerCanMove` |
| `ShouldPlayAfterClose` | `bool` | Reanudar secuencia al cerrar | C++ |
| `TutorialPanelActive` | `bool` | Panel de instrucciones abierto | C++ |
| `EmtpyDialogue Struct` | `FLL_DialogueLineStruct` | Struct vacío para cerrar | eliminar; usar `FLL_DialogueLineStruct()` |

### 4.4 Eventos / funciones del Blueprint

| Evento BP | Firma actual | Destino |
|---|---|---|
| `ShowDialogue` | `(Num:int, Pause:bool=true, ShoulPlayAfterClose:bool=true, KeepDialogue:bool=false)` | `UFUNCTION` con los mismos nombres de pin |
| `ShowNextDialogue` | `(PauseTimeLine:bool=true, ShouldPlayAfterClose:bool=true, KeepDialoguePanel:bool=false, Player Can Move:bool=true)` | `UFUNCTION`; el último pin usa `UPARAM(DisplayName="Player Can Move")` |
| `ShowPanel` | `(Num:int)` | `UFUNCTION` |
| `DialogueEnded` | `()` | `UFUNCTION` |
| `Close Dialogue` | `(CanMove:bool, CloseDialogue:bool)` | C++ `CloseDialogue`; stub BP por secuencias |
| `Close Tutorial Panel` | `()` | C++ `CloseTutorialPanel` |
| `PauseSequence` | `()` | C++ |
| `PlaySequence` | `(Time:float, Seconds:bool, ShouldPlay:bool)` | C++ |
| `InstructionHighlight` | `(TextToShow:FText, RemoveByTimer:bool=true)` | C++ |
| `StopMovement` | `(Stop:bool)` | C++ |
| `OnInterationPressed_Event` | `()` | C++ (typo conservado) |

### 4.5 `BeginPlay` actual

Orden de ejecución:

1. Cast a `BP_PlayerController`; si es válido, guardarlo en `BP Player Controller`.
2. Cast al pawn a `BP_PlayerCharacter`.
3. Si el pawn es válido: `StopCharacter()`.
4. Bindear `APlayerCharacter::OnDialogueAdvance` → `OnInterationPressed_Event`.
5. `ULLGameManager::LevelChanged(In Level)`.
6. `ULLGameManager::SaveGame()`.
7. Obtener nombres de filas de `DialoguesDT`; por cada fila, leer `FLL_Dialogue`; si `ID == DialoguesID`, copiar `DialogueLines` y salir del loop.
8. Crear `WBP_TutorialContainer_C` con el PlayerController, guardarlo en `TutorialWBP` y `AddToViewport`.
9. `GetAllActorsOfClass(ALevelSequenceActor)`; tomar el primero, guardarlo en `LevelSequence`.
10. `SequencePlayer->SetPlaybackPosition(Time=0, Jump)`.
11. Cast a `BP_LLGame_HUD` desde el HUD del controller y guardarlo en `BP LLGame HUD`.

Los pasos 1–6 ocurren aunque fallen los casts. Los pasos 7–11 continúan igual; cada uno tiene guardas de nulos.

### 4.6 `ShowDialogue`

```
InDialogue = Num
ShowNextDialogue(Pause, ShoulPlayAfterClose, KeepDialogue)
```

No hace nada más. `Num` es el índice de la línea a mostrar.

### 4.7 `ShowNextDialogue`

Comportamiento exacto:

1. Si `PauseTimeLine` es verdadero y `LevelSequence` es válido:
   - `ShouldPlayAfterClose = ShouldPlayAfterClose` (parámetro; solo aquí se asigna la variable).
   - `SequencePlayer->Pause()`.
2. Cast al pawn; si es válido: `StopCharacter()`.
3. `KeepDialogueWindow = KeepDialoguePanel`.
4. `PlayerCanMove = Player Can Move`.
5. Si `BP Player Controller` es válido y `DialogueLines.IsValidIndex(InDialogue)`:
   - `PC->ShowDialogue(DialogueLines[InDialogue], bShow=true)`.
   - `DialogueActivated = true`.
   - Bind `PC->OnDialogueLinesOver` → `DialogueEnded` (con guard `IsAlreadyBound`).
   - `PlayerCanMove(false)` en el pawn (bloquea movimiento ahora).
   - Print de debug con el índice; el `IncrementInt` solo alimenta el print, **no** modifica `InDialogue`.
6. Si no hay controller o el índice es inválido: print `"NO DIALOGUE FOUND"`.

Bugs/ineficiencias:

- `ShouldPlayAfterClose` solo se actualiza en la rama de pausa; si `PauseTimeLine == false`, conserva el valor anterior.
- Casts y búsquedas repetidas.
- Prints de desarrollo.
- `InDialogue` no avanza; el avance real lo hace el overlay a través del controller. Se conserva así para no cambiar comportamiento.

### 4.8 `DialogueEnded`

1. `DialogueActivated = false`.
2. Si `TutorialPanelActive`: `Close Tutorial Panel`.
3. Si `ShouldPlayAfterClose`: `SequencePlayer->Play()`.
4. `Close Dialogue(CanMove = PlayerCanMove, CloseDialogue = !KeepDialogueWindow)`.
5. El `Close Dialogue` quita el delegate `OnDialogueLinesOver` del controller.

### 4.9 `Close Dialogue`

1. Cast al pawn; si es válido y `CanMove`: `ContinueMovement()`.
2. Si `BP Player Controller` es válido y `DialogueActivated == false`: `PC->ShowDialogue(empty struct, bShow=false)`.
3. Si `CloseDialogue`: `ChangeToGameInput()` y `DialogueActivated = false`.
4. Quitar el delegate del manager del controller.

Bug confirmado: si `DialogueActivated == true`, el paso 2 no cierra la ventana. Llamar `Close Dialogue` directamente mientras hay diálogo activo no hace nada. Se corrige: la ventana se cierra siempre.

### 4.10 `ShowPanel`, `Close Tutorial Panel`, `InstructionHighlight`, `StopMovement`

- `ShowPanel(Num)`: `TutorialPanelActive = true`, `PlayerCanMove(false)`, `DisableInteractionComponent(true)`. `Num` no se usa.
- `Close Tutorial Panel`: `TutorialWBP->RemoveWidgetFromStack(...)`, `TutorialPanelActive = false`, `PlayerCanMove(true)`, `DisableInteractionComponent(false)`.
- `InstructionHighlight(TextToShow, RemoveByTimer)`: `TutorialWBP->PushWidgetToStack(WBP_TutorialController_C, TextToShow, RemoveByTimer)`.
- `StopMovement(Stop)`: `PlayerCanMove(!Stop)`.

`PlayerCanMove` y `DisableInteractionComponent` hoy son funciones de `BPF_GlobalFunctions`. En C++ se reemplazan por:

- `APlayerCharacter::StopCharacter()` / `ContinueMovement()`.
- `APlayerCharacter::DisableInteraction(bool)`.
- `ALL_PlayerControllerBase::ChangeToGameInput()`.

### 4.11 `PauseSequence`, `PlaySequence`

- `PauseSequence`: si `LevelSequence` es válido → `SequencePlayer->Pause()`.
- `PlaySequence(Time, Seconds, ShouldPlay)`:
  - Si `Seconds`: `SetPlaybackPosition(Time, Jump)`.
  - Si `ShouldPlay`: `SequencePlayer->Play()`.

### 4.12 Tick

Cada frame:

1. Lee `BP LLGame HUD`.
2. Si es válido: `PlayerOverlay->SetSequenceTimer(SequencePlayer->GetCurrentTime().AsSeconds())`.

Se conserva el comportamiento, con referencias cacheadas y early-out.

## 5. Diseño C++

### 5.1 Archivos y módulo

- Nuevo `Source/LittleLights/Public/Tutorial/LL_TutorialManager.h`.
- Nuevo `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`.
- Añadir `"MovieScene"` y `"CommonUI"` a `PublicDependencyModuleNames` en `LittleLights.Build.cs`.
  - `MovieScene`: `UMovieSceneSequencePlayer` y `FMovieSceneSequencePlaybackParams`.
  - `CommonUI`: `TSubclassOf<UCommonActivatableWidget>` para conectar el pin de clase de `PushWidgetToStack` sin casts en Blueprint.
- No se necesita `TimeManagement`: `FQualifiedFrameTime::AsSeconds()` cubre el tick.

### 5.2 Clase

```cpp
UCLASS()
class LITTLELIGHTS_API ALL_TutorialManager : public AActor
{
    GENERATED_BODY()
public:
    ALL_TutorialManager();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // ... propiedades y funciones
};
```

Constructor:

- `PrimaryActorTick.bCanEverTick = true`.
- `PrimaryActorTick.TickGroup = TG_PrePhysics`.
- Sin componentes propios.

### 5.3 Propiedades migradas

```cpp
UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Tutorial")
ELLMapsIndexEntry InLevel = ELLMapsIndexEntry::TutorialA;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
TObjectPtr<UDataTable> DialoguesDT;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
FString DialoguesID;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
TArray<FLL_DialogueLineStruct> DialogueLines;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Tutorial|Sequence")
TObjectPtr<ALevelSequenceActor> LevelSequence;

UPROPERTY(BlueprintReadOnly, Category = "LL Tutorial|UI")
TObjectPtr<UUserWidget> TutorialWBP;

UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "LL Tutorial|UI")
TSubclassOf<UUserWidget> TutorialWidgetClass;

UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "LL Tutorial|UI")
TSubclassOf<UCommonActivatableWidget> TutorialPanelClass;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial")
TObjectPtr<ALL_PlayerControllerBase> BPPlayerController;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|UI")
TObjectPtr<ALLGame_HUD> BPLLGameHUD;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
int32 InDialogue = 0;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
bool DialogueActivated = false;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
bool KeepDialogueWindow = false;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
bool PlayerCanMove = true;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|Dialogue")
bool ShouldPlayAfterClose = true;

UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|UI")
bool TutorialPanelActive = false;
```

Propiedades internas:

```cpp
UPROPERTY(Transient)
TObjectPtr<APlayerCharacter> CachedPlayer;

UPROPERTY(Transient)
TObjectPtr<UMovieSceneSequencePlayer> CachedSequencePlayer;

UPROPERTY(Transient)
TObjectPtr<ULL_PlayerOverlay> CachedOverlay;

// UHT no permite TArray como valor de TMap en un UPROPERTY.
// FLL_DialogueLineStruct no contiene UObject refs, no requiere GC tracking.
TMap<FString, TArray<FLL_DialogueLineStruct>> DialogueCache;

TWeakObjectPtr<ALevelSequenceActor> LastSequenceActor;

bool bDialogueEndDelegateBound = false;
bool bAdvanceDelegateBound = false;
```

`TutorialWidgetClass` se asigna en los defaults de `BP_TutorialManager_Base` a `WBP_TutorialContainer_C`.
`TutorialPanelClass` se asigna en los defaults a `WBP_TutorialController_C`.

`CachedSequencePlayer` y `CachedOverlay` se resuelven una vez y se revalidan con `IsValid`; si el objeto se destruye, se vuelven a resolver.

### 5.4 Funciones públicas

```cpp
UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
void ShowDialogue(int32 Num = 0, bool Pause = true, bool ShoulPlayAfterClose = true, bool KeepDialogue = false);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
void ShowNextDialogue(bool PauseTimeLine = true,
                      UPARAM(DisplayName = "ShouldPlayAfterClose") bool bShouldPlayAfterClose = true,
                      bool KeepDialoguePanel = false,
                      UPARAM(DisplayName = "Player Can Move") bool PlayerCanMove = true);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
void CloseDialogue(bool CanMove = true, bool CloseDialogueWindow = true);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|UI")
void ShowPanel(int32 Num = 0);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|UI")
void CloseTutorialPanel();

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|UI")
void InstructionHighlight(const FText& TextToShow, bool RemoveByTimer = true);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial")
void StopMovement(bool Stop);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Sequence")
void PauseSequence();

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Sequence")
void PlaySequence(float Time = 0.0f, bool Seconds = false, bool ShouldPlay = false);

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
void OnInterationPressed_Event();

UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
void DialogueEnded();
```

Nota: `CloseDialogue` recibe `CloseDialogueWindow` en C++ y `UPARAM(DisplayName="CloseDialogue")` para que el pin se llame como hoy. El stub BP `Close Dialogue` llama a esta función.

### 5.5 Hooks Blueprint mínimos

El stack de `WBP_TutorialContainer` es un Blueprint con funciones propias (`PushWidgetToStack`, `RemoveWidgetFromStack`) y tipos CommonUI. Para no reescribir ese widget ni depender de su firma exacta, el C++ expone dos hooks:

```cpp
UFUNCTION(BlueprintImplementableEvent, Category = "LL Tutorial|UI")
void PushTutorialPanelToStack(const FText& TextToShow, bool RemoveByTimer);

UFUNCTION(BlueprintImplementableEvent, Category = "LL Tutorial|UI")
void RemoveTutorialPanelFromStack();
```

Implementación que queda en `BP_TutorialManager_Base`:

- `PushTutorialPanelToStack`: `TutorialWBP->PushWidgetToStack(TutorialPanelClass, TextToShow, RemoveByTimer)`.
- `RemoveTutorialPanelFromStack`: `TutorialWBP->RemoveWidgetFromStack(...)` con el mismo comportamiento actual.

Todo lo demás (estado, movimiento, interacción, secuencia) pasa a C++. Esta es la única excepción deliberada.

### 5.6 `BeginPlay`

El manager inicializa **antes** de `Super::BeginPlay()`. Razón: `AActor::BeginPlay()` despacha `ReceiveBeginPlay`, y los hijos (`BP_Tutorial_A_01`, `BP_Tutorial_B_02`, `BP_Tutorial_C_01`) sobreescriben `ReceiveBeginPlay` y llaman `Parent: BeginPlay`. Si el C++ inicializa después de `Super::BeginPlay()`, los hijos corren con `DialogueLines`, `TutorialWBP`, controller y secuencia vacíos.

1. `InitializeReferences()`.
2. `ULLGameManager`: `LevelChanged(InLevel)` + `SaveGame()`.
3. `LoadDialogue()`.
4. Crear `TutorialWBP` con `CreateWidget<UUserWidget>(BPPlayerController, TutorialWidgetClass)` y `AddToViewport()`.
5. `ResolveSequence()`.
6. `RefreshHUDBindings()`.
7. `Super::BeginPlay()` al final, para que los hijos vean todo listo.

### 5.7 `ShowDialogue`

```cpp
InDialogue = Num;
ShowNextDialogue(Pause, ShoulPlayAfterClose, KeepDialogue, true);
```

Sin más lógica. Mantiene el contrato actual.

### 5.8 `ShowNextDialogue`

Pipeline único:

1. `RefreshReferences()` (solo si algún cached es null).
2. Guardar flags **siempre**:
   - `ShouldPlayAfterClose = ShouldPlayAfterClose;`
   - `KeepDialogueWindow = KeepDialoguePanel;`
   - `this->PlayerCanMove = PlayerCanMove;`
   (corrige el bug de que solo se guardaba en la rama de pausa).
3. Si `PauseTimeLine`:
   - `PauseSequence()`.
4. Si `CachedPlayer`: `StopCharacter()`.
5. Si `BPPlayerController == nullptr`: warning y return.
6. Si `!DialogueLines.IsValidIndex(InDialogue)`:
   - `UE_LOG(LogTutorialManager, Warning, TEXT("NO DIALOGUE FOUND"))`; return.
7. `BPPlayerController->ShowDialogue(DialogueLines[InDialogue], true)`.
8. `DialogueActivated = true`.
9. `BindDialogueEndDelegate()`:
   - Si no está bindeado: `BPPlayerController->OnDialogueLinesOver.AddDynamic(this, &ALL_TutorialManager::DialogueEnded)`.
10. `PlayerCanMove(false)` sobre el pawn (bloquea movimiento ahora; el flag `PlayerCanMove` ya guardado es el valor de restauración).
11. `UE_LOG(LogTutorialManager, Log, TEXT("DialogueDisplaying %d"), InDialogue)`.

No se modifica `InDialogue` (igual que el Blueprint).

### 5.9 `DialogueEnded`

1. `DialogueActivated = false`.
2. Si `TutorialPanelActive`: `CloseTutorialPanel()`.
3. Si `ShouldPlayAfterClose`: `CachedSequencePlayer->Play()`.
4. Si `!KeepDialogueWindow`:
   - `CloseDialogue(PlayerCanMove, true)`.
5. Si `KeepDialogueWindow`:
   - No cerrar la ventana ni cambiar a input de juego.
   - Si `PlayerCanMove` y `CachedPlayer`: `ContinueMovement()`.
6. `UnbindDialogueEndDelegate()`.

Con esto `KeepDialogueWindow` conserva la ventana. Este es un cambio deliberado: el Blueprint cerraba la ventana siempre y usaba el flag solo para evitar `ChangeToGameInput`.

### 5.10 `CloseDialogue`

Corregido:

1. Si `CachedPlayer`:
   - Si `CanMove`: `ContinueMovement()`.
2. Si `BPPlayerController`: `BPPlayerController->ShowDialogue(FLL_DialogueLineStruct(), false)` **siempre** (ya no depende de `DialogueActivated`).
3. `DialogueActivated = false`.
4. Si `CloseDialogueWindow`:
   - `BPPlayerController->ChangeToGameInput()`.
   - Requiere mover `ChangeToGameInput` de `protected` a `public` en `LL_PlayerControllerBase.h`; es un cambio de visibilidad, sin cambio de comportamiento.
5. `UnbindDialogueEndDelegate()` (idempotente).

El stub BP `Close Dialogue` reenvía a esta función con sus dos parámetros, para que `IntroTutoA_01` siga funcionando.

### 5.11 `ShowPanel`

1. `TutorialPanelActive = true`.
2. Si `CachedPlayer`: `ContinueMovement` no; `StopCharacter()` (equivalente a `PlayerCanMove(false)`).
3. Si `CachedPlayer`: `DisableInteraction(true)`.

### 5.12 `CloseTutorialPanel`

1. `RemoveTutorialPanelFromStack()` (hook BP).
2. `TutorialPanelActive = false`.
3. Si `CachedPlayer`: `ContinueMovement()` y `DisableInteraction(false)`.

### 5.13 `InstructionHighlight`

1. `PushTutorialPanelToStack(TextToShow, RemoveByTimer)`.

### 5.14 `StopMovement`

1. `CachedPlayer->StopCharacter()` si `Stop`.
2. `CachedPlayer->ContinueMovement()` si no.

### 5.15 `OnInterationPressed_Event`

1. Si `DialogueActivated` y `BPPlayerController`: `BPPlayerController->ShowNextDialogue()`.

Esto conserva el avance de línea por input.

### 5.16 `PauseSequence` / `PlaySequence`

`PauseSequence`:

- `CachedSequencePlayer->Pause()` si es válido.

`PlaySequence(Time, Seconds, ShouldPlay)`:

- Si `CachedSequencePlayer` es válido:
  - Si `Seconds`: `SetPlaybackPosition` con `PositionType = Time`, `UpdateMethod = Jump`, `Time = Time`.
  - Si `ShouldPlay`: `Play()`.

### 5.17 `Tick`

```cpp
if (!CachedOverlay && BPLLGameHUD)
    CachedOverlay = BPLLGameHUD->PlayerOverlay;

if (CachedOverlay && CachedSequencePlayer)
    CachedOverlay->SetSequenceTimer(CachedSequencePlayer->GetCurrentTime().AsSeconds());
```

Sin `PrintString`; sin búsquedas por frame.

### 5.18 Delegados

- `OnDialogueAdvance → OnInterationPressed_Event`: bind una vez en `BeginPlay`; si el player no existe entonces, reintentar en `ShowNextDialogue`/`ShowDialogue`.
- `PC->OnDialogueLinesOver → DialogueEnded`: bind solo cuando se activa un diálogo; unbind en `DialogueEnded`/`CloseDialogue`. Guardar `bDialogueEndDelegateBound`.
- En `EndPlay`, remover ambos delegados con guardas.

No hay doble bind: se usa `IsAlreadyBound`/flag.

## 6. Correcciones deliberadas

1. **Cierre de diálogo:** `CloseDialogue` cierra la ventana sin importar `DialogueActivated`.
2. **`KeepDialogueWindow`:** ahora conserva la ventana al terminar el diálogo; antes el Blueprint la cerraba siempre y el flag solo evitaba `ChangeToGameInput`. Cambio deliberado aprobado como parte de la corrección.
3. **Flags de playback:** `ShouldPlayAfterClose`, `KeepDialogueWindow` y `PlayerCanMove` se asignan siempre al mostrar una línea, no solo si la secuencia se pausa.
4. **Debug:** se eliminan `PrintString` de pantalla; se reemplazan por `UE_LOG(LogTutorialManager, ...)`.
5. **Referencias:** casts y búsquedas se cachean; la DataTable se indexa una vez.
6. **Guardas:** controller/pawn/HUD/widget/secuencia/DataTable nulos no crashean.
7. **No se elimina** `LevelChanged` + `SaveGame`: se ejecutan una vez en `BeginPlay`, como en el Blueprint.
8. **No se modifica** el significado de `InDialogue` ni el avance real de líneas.

## 7. Migración de datos y limpieza de Blueprints

### 7.1 Preflight

1. Commit/backup de `BP_TutorialManager_Base`, `BP_LevelManagerBase`, `BP_Tutorial_A_01`, `BP_Tutorial_B_02`, `BP_Tutorial_C_01`, `BP_Tutorial01`, `BP_Tutorial01_B`, `BP_Tutorial02`, `BP_Tutorial03`, `BP_Maze_01`, `BP_TestLevel_01`.
2. Backup de las secuencias `IntroTutoA_01`, `IntroTutorialC`, `Tutorial_B_MainSequence`.
3. En el editor, comprobar que ningún Blueprint hijo **sobrescribe** `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `PauseSequence` o `PlaySequence`. Si alguno lo hace, migrar esa lógica o convertir la función en `BlueprintNativeEvent` antes de reparentar.

### 7.2 Renombrado previo en el Blueprint padre

Renombrar en `BP_TutorialManager_Base` (el editor actualiza hijos y nodos):

| Antes | Después |
|---|---|
| `In Level` | `InLevel` |
| `Dialogue Lines` | `DialogueLines` |
| `BP Player Controller` | `BPPlayerController` |
| `BP LLGame HUD` | `BPLLGameHUD` |
| `Player Can Move` | `PlayerCanMove` |
| `EmtpyDialogue Struct` | `EmptyDialogueStruct` (se elimina después) |

Los demás nombres ya son válidos.

### 7.3 Reparent

1. Compilar el módulo y reiniciar el editor.
2. Reparentar `BP_TutorialManager_Base` a `ALL_TutorialManager`.
3. Borrar variables duplicadas del Blueprint (ya existen en C++).
4. Borrar los custom events migrados:
   - `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `Close Tutorial Panel`, `PauseSequence`, `PlaySequence`, `InstructionHighlight`, `StopMovement`, `OnInterationPressed_Event`.
   - `Close Dialogue` **se conserva** como stub que llama a `CloseDialogue` (compatibilidad con `IntroTutoA_01`).
5. Conservar únicamente los dos hooks UI (`PushTutorialPanelToStack`, `RemoveTutorialPanelFromStack`).
6. Asignar en los defaults:
   - `TutorialWidgetClass = WBP_TutorialContainer_C`.
   - `TutorialPanelClass = WBP_TutorialController_C`.
7. Borrar `BeginPlay` y `Tick` del EventGraph (viven en C++).
8. Compilar y guardar.

`BP_LevelManagerBase`, `BP_Tutorial_A_01`, etc. no se reparentan; heredan de `BP_TutorialManager_Base`.

### 7.4 Verificación de overrides

Abrir cada hijo y comprobar:

- `DialoguesDT` conserva el asset.
- `DialoguesID` conserva el string.
- `InLevel` conserva el enum.
- `TutorialWidgetClass`/`TutorialPanelClass` heredados o asignados.
- No hay variables duplicadas ni nodos huérfanos.

Si algún valor se perdió, reasignarlo desde el backup/editor.

## 8. Verificación

### 8.1 Build

- Compilar editor (`UnrealBuildTool.exe Development Win64 -Project="F:\ParallelsGames\LittleLights 5.0\LittleLights.uproject" -TargetType=Editor -Progress`).
- Reiniciar editor tras el reparent.
- `BP_TutorialManager_Base` y todos los hijos compilan.

### 8.2 PIE

1. **Entrada al tutorial A:** BeginPlay carga `DialogueLines` desde la DataTable, crea el contenedor, resuelve la secuencia, guarda nivel y posición de secuencia.
2. **ShowDialogue(0):** pausa secuencia, detiene personaje, muestra primera línea, bloquea movimiento.
3. **Avance con input:** `OnDialogueAdvance` → controller `ShowNextDialogue` → overlay avanza líneas; al terminar se dispara `DialogueEnded`.
4. **Fin sin panel:** restaura movimiento, reanuda secuencia si `ShouldPlayAfterClose`, cierra ventana y vuelve a input de juego.
5. **Fin con `KeepDialogueWindow`:** no cierra ventana; no cambia a input de juego; restaura movimiento si corresponde.
6. **ShowPanel / Close Tutorial Panel:** panel se abre/cierra; movimiento e interacción se bloquean/restauran.
7. **InstructionHighlight:** texto se empuja al stack con timer según `RemoveByTimer`.
8. **PauseSequence / PlaySequence:** pausa, salto a tiempo y play funcionan.
9. **Cierre directo con diálogo activo:** `CloseDialogue` cierra la ventana (bug corregido).
10. **Secuencias:** `IntroTutoA_01` llama `Close Dialogue`; el stub reenvía correctamente.
11. **Assets ausentes:** sin DataTable, sin ID, sin controller, sin pawn, sin secuencia, sin widget: no crash; logs claros.
12. **Save/load:** `LevelChanged`/`SaveGame` siguen ejecutándose al entrar.
13. **Restaurar diálogo tras cargar:** entrar de nuevo al tutorial; no hay doble ejecución ni eventos duplicados.
14. **Cada hijo** (A01, B02, C01, Tutorial01/02/03, Maze, TestLevel): mismo diálogo inicial y mismo flujo que antes.

### 8.3 Verificación estática

- `rg` en `Content` y `Source`: no quedan `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `PauseSequence`, `PlaySequence`, `InstructionHighlight`, `StopMovement`, `OnInterationPressed_Event` implementados en el EventGraph de `BP_TutorialManager_Base`.
- Solo quedan los hooks `PushTutorialPanelToStack`, `RemoveTutorialPanelFromStack` y el stub `Close Dialogue`.
- No quedan variables duplicadas en el Blueprint.
- No quedan `PrintString` de debug.

## 9. Riesgos y mitigaciones

| Riesgo | Mitigación |
|---|---|
| Pérdida de overrides en hijos al reparentar | Renombrar variables con espacios antes; snapshot/backup; verificar cada hijo en editor |
| Hijos que sobrescriben eventos del padre | Preflight en editor; migrar override o usar `BlueprintNativeEvent` si existe |
| Event track `Close Dialogue` roto | Stub BP que reenvía a `CloseDialogue`; probar `IntroTutoA_01` |
| Firmas de pin distintas en llamadas BP | Mantener nombres de parámetros (`ShoulPlayAfterClose`, etc.) y `UPARAM(DisplayName="Player Can Move")` |
| Widget stack no migrado | Hooks `BlueprintImplementableEvent`; documentado como excepción; no tocar `WBP_TutorialContainer` |
| DataTable con IDs duplicados | La caché conserva el último valor por ID, igual que el loop actual que no rompe al encontrar; documentar |
| Delegate duplicado | Flag + `IsAlreadyBound`; unbind en `EndPlay` |
| Secuencia o HUD nulos | Guardas y logs; no crash |
| Cambio accidental de `InDialogue` | Se conserva sin incremento; el avance real sigue en overlay/controller |
| `LevelChanged` eliminado por error | Documentado: se ejecuta siempre en `BeginPlay` |

## 10. Fuera de alcance

- Reescribir `WBP_TutorialContainer` o `WBP_TutorialController` en C++.
- Cambiar `LL_PlayerControllerBase`, `ULL_PlayerOverlay` o el sistema de diálogos.
- Modificar `BPF_GlobalFunctions` (sus llamadas se reemplazan por C++ directo solo en el manager).
- Cambiar el formato de guardado.
- Migrar otros managers o Blueprints.

## 11. Apéndice: inventario del EventGraph

### Nodos/eventos

- `Event BeginPlay` → `BeginPlay`.
- `Event Tick` → `Tick`.
- `ShowDialogue` → `ShowDialogue`.
- `ShowNextDialogue` → `ShowNextDialogue`.
- `ShowPanel` → `ShowPanel`.
- `DialogueEnded` → `DialogueEnded`.
- `Close Dialogue` → `CloseDialogue` + stub BP.
- `Close Tutorial Panel` → `CloseTutorialPanel`.
- `PauseSequence` → `PauseSequence`.
- `PlaySequence` → `PlaySequence`.
- `InstructionHighlight` → `InstructionHighlight`.
- `StopMovement` → `StopMovement`.
- `OnInterationPressed_Event` → `OnInterationPressed_Event`.
- `ReceiveActorBeginOverlap` (deshabilitado, vacío) → eliminar.
- Prints de debug → `UE_LOG`.
- Comentarios y nodos muertos → eliminar.

### Variables eliminadas del Blueprint

Todas las de §4.3, excepto las que se conservan como hooks UI (`TutorialWBP` puede eliminarse del BP; el C++ la maneja).

---

**Pendiente:** aprobación del usuario antes de escribir el plan de implementación.
