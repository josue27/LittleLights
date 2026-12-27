# Migración de `BP_TutorialManager_Base` a `ALL_TutorialManager` — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mover a C++ la lógica de diálogo, secuencia, panel tutorial y bloqueo de movimiento de `BP_TutorialManager_Base`, dejando el Blueprint como subclase delgada con solo dos hooks UI y un stub de compatibilidad.

**Architecture:** Nueva clase `ALL_TutorialManager` (Actor) con propiedades de nombre/tipo compatible, caché de DataTable y referencias, y un pipeline único `ShowDialogue → ShowNextDialogue → DialogueEnded → CloseDialogue`. `BP_TutorialManager_Base` se reparenta a la clase nativa; los hijos conservan sus datos. El stack de `WBP_TutorialContainer` queda detrás de dos `BlueprintImplementableEvent`.

**Tech Stack:** Unreal Engine 5.4, C++20, módulo `LittleLights`, UMG, CommonUI, LevelSequence/MovieScene, DataTable.

**Spec:** [docs/superpowers/specs/2026-12-07-tutorial-manager-cpp-design.md](../specs/2026-12-07-tutorial-manager-cpp-design.md)

## Global Constraints

- Unreal Engine 5.4, C++20, módulo único `LittleLights`.
- Añadir solo `"MovieScene"` y `"CommonUI"` a `PublicDependencyModuleNames` en `LittleLights.Build.cs`.
- Mantener nombres y firmas BP-callable; no renombrar pines visibles (`ShoulPlayAfterClose`, `Player Can Move`, `CloseDialogue`).
- No modificar `LL_PlayerControllerBase`, `ULL_PlayerOverlay`, `ULL_DialogueComponent`, `BPF_GlobalFunctions`, HUD ni formato de guardado.
- **Excepción única:** mover `ALL_PlayerControllerBase::ChangeToGameInput` de `protected` a `public` (visibilidad, sin lógica).
- `LevelChanged(InLevel)` + `SaveGame()` se ejecutan una vez en `BeginPlay`, siempre.
- Solo quedan en Blueprint: hooks `PushTutorialPanelToStack` / `RemoveTutorialPanelFromStack` y stub `Close Dialogue`.
- El proyecto no tiene tests automatizados. Cada tarea se verifica con compilación UBT y PIE.
- Compilar con el editor cerrado:
  `"E:\Epic\UE_5.4\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" Development Win64 -Project="F:\ParallelsGames\LittleLights 5.0\LittleLights.uproject" -TargetType=Editor -Progress`
- Commits solo de los archivos indicados. No incluir `LittleLights.sln.DotSettings.user` ni assets modificados fuera del alcance.

## Review Focus

1. **Cerrar diálogo directamente con `DialogueActivated == true`:** debe cerrar la ventana; antes no hacía nada. Prueba en Task 3 (PIE) y Task 7, escenario 9.
2. **`KeepDialogueWindow == true`:** la ventana debe permanecer, el movimiento restaurarse y no debe cambiarse a input de juego. Prueba en Task 3 y Task 7, escenario 5.
3. **Assets ausentes (controller, pawn, DataTable, ID, secuencia, widget):** sin crash, solo logs. Prueba en Task 2 y Task 7, escenario 11.
4. **Diálogos repetidos:** no deben duplicarse binds de `OnDialogueAdvance` ni de `OnDialogueLinesOver`. Prueba en Task 3 y Task 7, escenario 13.
5. **Datos de hijos y secuencia `Close Dialogue`:** `DialoguesDT`, `DialoguesID` e `InLevel` sobreviven al reparent; `IntroTutoA_01` sigue cerrando el diálogo. Prueba en Task 5, Task 6 y Task 7, escenarios 10 y 14.

---

### Task 1: Módulo, cabecera y clase compilable

**Files:**
- Modify: `Source/LittleLights/LittleLights.Build.cs`
- Create: `Source/LittleLights/Public/Tutorial/LL_TutorialManager.h`
- Create: `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`
- Test: compilación UBT

**Interfaces:**
- Consumes: `FLL_DialogueLineStruct`, `FLL_Dialogue`, `ELLMapsIndexEntry`, `ALL_PlayerControllerBase`, `ALLGame_HUD`, `APlayerCharacter`, `ULL_PlayerOverlay`, `ALevelSequenceActor`, `UMovieSceneSequencePlayer`.
- Produces:
  - Propiedades: `InLevel`, `DialoguesDT`, `DialoguesID`, `DialogueLines`, `LevelSequence`, `TutorialWBP`, `TutorialWidgetClass`, `TutorialPanelClass`, `BPPlayerController`, `BPLLGameHUD`, `InDialogue`, `DialogueActivated`, `KeepDialogueWindow`, `PlayerCanMove`, `ShouldPlayAfterClose`, `TutorialPanelActive`.
  - Funciones: `ShowDialogue`, `ShowNextDialogue`, `CloseDialogue`, `ShowPanel`, `CloseTutorialPanel`, `InstructionHighlight`, `StopMovement`, `PauseSequence`, `PlaySequence`, `OnInterationPressed_Event`, `DialogueEnded`.
  - Hooks: `PushTutorialPanelToStack`, `RemoveTutorialPanelFromStack`.
  - Internos: `DialogueCache`, `CachedPlayer`, `CachedSequencePlayer`, `CachedOverlay`, `bDialogueEndDelegateBound`, `bAdvanceDelegateBound`.

- [ ] **Step 1: Añadir dependencias de módulo**

En `Source/LittleLights/LittleLights.Build.cs`, agregar `"MovieScene"` y `"CommonUI"` a `PublicDependencyModuleNames`.

- [ ] **Step 2: Crear la cabecera con el contrato completo**

Crear `Source/LittleLights/Public/Tutorial/LL_TutorialManager.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SaveSystem/FLLGameSaveData.h"
#include "DialogueSystem/LL_DialogueComponent.h"
#include "LL_TutorialManager.generated.h"

class ALevelSequenceActor;
class ALL_PlayerControllerBase;
class ALLGame_HUD;
class APlayerCharacter;
class UCommonActivatableWidget;
class UDataTable;
class UMovieSceneSequencePlayer;
class UUserWidget;
class ULL_PlayerOverlay;

UCLASS()
class LITTLELIGHTS_API ALL_TutorialManager : public AActor
{
    GENERATED_BODY()

public:
    ALL_TutorialManager();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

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

    UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
    void ShowDialogue(int32 Num = 0, bool Pause = true, bool ShoulPlayAfterClose = true, bool KeepDialogue = false);

    UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
    void ShowNextDialogue(bool PauseTimeLine = true,
                          UPARAM(DisplayName = "ShouldPlayAfterClose") bool bShouldPlayAfterClose = true,
                          bool KeepDialoguePanel = false,
                          UPARAM(DisplayName = "Player Can Move") bool bPlayerCanMove = true);

    UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
    void CloseDialogue(bool CanMove = true,
                       UPARAM(DisplayName = "CloseDialogue") bool CloseDialogueWindow = true);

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

    UFUNCTION(BlueprintImplementableEvent, Category = "LL Tutorial|UI")
    void PushTutorialPanelToStack(const FText& TextToShow, bool RemoveByTimer);

    UFUNCTION(BlueprintImplementableEvent, Category = "LL Tutorial|UI")
    void RemoveTutorialPanelFromStack();

private:
    // UHT does not support TArray as a TMap value in a UPROPERTY.
    // FLL_DialogueLineStruct has no UObject references, so no GC tracking is needed.
    TMap<FString, TArray<FLL_DialogueLineStruct>> DialogueCache;

    UPROPERTY(Transient)
    TObjectPtr<APlayerCharacter> CachedPlayer;

    UPROPERTY(Transient)
    TObjectPtr<UMovieSceneSequencePlayer> CachedSequencePlayer;

    UPROPERTY(Transient)
    TObjectPtr<ULL_PlayerOverlay> CachedOverlay;

    TWeakObjectPtr<ALevelSequenceActor> LastSequenceActor;

    bool bDialogueEndDelegateBound = false;
    bool bAdvanceDelegateBound = false;

    void InitializeReferences();
    void LoadDialogue();
    void ResolveSequence();
    void RefreshHUDBindings();
    void BindAdvanceDelegate();
    void UnbindAdvanceDelegate();
    void BindDialogueEndDelegate();
    void UnbindDialogueEndDelegate();
};
```

- [ ] **Step 3: Crear el `.cpp` mínimo que compile**

Crear `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp` con:

```cpp
#include "Tutorial/LL_TutorialManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogTutorialManager, Log, All);

ALL_TutorialManager::ALL_TutorialManager()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
}

void ALL_TutorialManager::BeginPlay() { Super::BeginPlay(); }
void ALL_TutorialManager::Tick(float DeltaSeconds) { Super::Tick(DeltaSeconds); }
void ALL_TutorialManager::EndPlay(const EEndPlayReason::Type EndPlayReason) { Super::EndPlay(EndPlayReason); }

void ALL_TutorialManager::ShowDialogue(int32 Num, bool Pause, bool ShoulPlayAfterClose, bool KeepDialogue) {}
void ALL_TutorialManager::ShowNextDialogue(bool PauseTimeLine, bool ShouldPlayAfterClose, bool KeepDialoguePanel, bool bPlayerCanMove) {}
void ALL_TutorialManager::CloseDialogue(bool CanMove, bool CloseDialogueWindow) {}
void ALL_TutorialManager::ShowPanel(int32 Num) {}
void ALL_TutorialManager::CloseTutorialPanel() {}
void ALL_TutorialManager::InstructionHighlight(const FText& TextToShow, bool RemoveByTimer) {}
void ALL_TutorialManager::StopMovement(bool Stop) {}
void ALL_TutorialManager::PauseSequence() {}
void ALL_TutorialManager::PlaySequence(float Time, bool Seconds, bool ShouldPlay) {}
void ALL_TutorialManager::OnInterationPressed_Event() {}
void ALL_TutorialManager::DialogueEnded() {}
```

- [ ] **Step 4: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` sin errores de UHT ni linker.

- [ ] **Step 5: Commit**

```bash
git add Source/LittleLights/LittleLights.Build.cs Source/LittleLights/Public/Tutorial/LL_TutorialManager.h Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp
git commit -m "feat: add ALL_TutorialManager C++ skeleton"
```

---

### Task 2: BeginPlay, referencias cacheadas y carga de DataTable

**Files:**
- Modify: `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`
- Test: compilación UBT + PIE en `Tutorial_A_Map`

**Interfaces:**
- Consumes: contrato de Task 1.
- Produces: `InitializeReferences`, `LoadDialogue`, `ResolveSequence`, `RefreshHUDBindings`, `BindAdvanceDelegate`, `UnbindAdvanceDelegate`; `BeginPlay`/`EndPlay` funcionales.

- [ ] **Step 1: Implementar `BeginPlay` con inicialización antes de `Super::BeginPlay()`**

Razón: `AActor::BeginPlay()` despacha `ReceiveBeginPlay`; los hijos llaman `Parent: BeginPlay` y usan los datos del manager. Inicializar después deja caches vacíos.

En `BeginPlay`:

1. `InitializeReferences()`.
2. `ULLGameManager* GM = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULLGameManager>() : nullptr; if (GM) { GM->LevelChanged(InLevel); GM->SaveGame(); }`.
3. `LoadDialogue()`.
4. Crear `TutorialWBP` con `TutorialWidgetClass`, `CreateWidget<UUserWidget>(BPPlayerController, TutorialWidgetClass)` y `AddToViewport()`.
5. `ResolveSequence()`.
6. `RefreshHUDBindings()`.
7. `Super::BeginPlay()` al final.

- [ ] **Step 2: Implementar `InitializeReferences` y `BindAdvanceDelegate`**

```cpp
BPPlayerController = Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0));
CachedPlayer = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

if (CachedPlayer)
{
    CachedPlayer->StopCharacter();
    BindAdvanceDelegate();
}
```

`BindAdvanceDelegate`:

```cpp
if (CachedPlayer && !bAdvanceDelegateBound)
{
    CachedPlayer->OnDialogueAdvance.AddDynamic(this, &ALL_TutorialManager::OnInterationPressed_Event);
    bAdvanceDelegateBound = true;
}
```

`UnbindAdvanceDelegate`: `RemoveDynamic` y `bAdvanceDelegateBound = false`.

- [ ] **Step 3: Implementar `LoadDialogue` con caché**

```cpp
DialogueCache.Reset();
DialogueLines.Reset();

if (!DialoguesDT || DialoguesID.IsEmpty())
{
    UE_LOG(LogTutorialManager, Warning, TEXT("DialoguesDT or DialoguesID missing"));
    return;
}

for (const FName& RowName : DialoguesDT->GetRowNames())
{
    if (const FLL_Dialogue* Row = DialoguesDT->FindRow<FLL_Dialogue>(RowName, TEXT("LL_TutorialManager"), false))
    {
        DialogueCache.Add(Row->ID, Row->DialogueLines);
    }
}

if (const TArray<FLL_DialogueLineStruct>* Found = DialogueCache.Find(DialoguesID))
{
    DialogueLines = *Found;
}
else
{
    UE_LOG(LogTutorialManager, Warning, TEXT("Dialogue ID '%s' not found"), *DialoguesID);
}
```

- [ ] **Step 4: Implementar `ResolveSequence` y `RefreshHUDBindings`**

`ResolveSequence`:

`ResolveSequence` debe re-resolver si `LevelSequence` cambió respecto a la última resolución (los hijos pueden asignar `LevelSequence` en su BeginPlay). Guardar `TWeakObjectPtr<ALevelSequenceActor> LastSequenceActor` y llamar `ResolveSequence()` al inicio de `PauseSequence`, `PlaySequence`, `ShowNextDialogue` y `Tick`.

```cpp
if (!LevelSequence)
{
    TArray<AActor*> Actors;
    UGameplayStatics::GetAllActorsOfClass(this, ALevelSequenceActor::StaticClass(), Actors);
    if (Actors.Num() > 0)
    {
        LevelSequence = Cast<ALevelSequenceActor>(Actors[0]);
    }
}

if (LevelSequence && (LastSequenceActor.Get() != LevelSequence || !CachedSequencePlayer))
{
    LastSequenceActor = LevelSequence;
    CachedSequencePlayer = LevelSequence->GetSequencePlayer();
    if (CachedSequencePlayer)
    {
        CachedSequencePlayer->SetPlaybackPosition(
            FMovieSceneSequencePlaybackParams(0.0f, EUpdatePositionMethod::Jump));
    }
}
```

`RefreshHUDBindings`:

```cpp
BPLLGameHUD = BPPlayerController ? Cast<ALLGame_HUD>(BPPlayerController->GetHUD()) : nullptr;
CachedOverlay = BPLLGameHUD ? BPLLGameHUD->PlayerOverlay : nullptr;
```

- [ ] **Step 5: Implementar `EndPlay`**

- `UnbindAdvanceDelegate()`.
- `UnbindDialogueEndDelegate()`.
- `Super::EndPlay(EndPlayReason)`.

- [ ] **Step 6: Incluir cabeceras necesarias**

Añadir en el `.cpp`: `Kismet/GameplayStatics.h`, `LLGameManager.h`, `LLGame_HUD.h`, `LL_PlayerControllerBase.h`, `PlayerCharacter.h`, `Widget/LL_PlayerOverlay.h`, `Blueprint/UserWidget.h`, `LevelSequenceActor.h`, `LevelSequencePlayer.h`, `MovieSceneSequencePlayer.h`, `Engine/GameInstance.h`, `Engine/DataTable.h`.

- [ ] **Step 7: Compilar**

Run: comando UBT.
Expected: `Build succeeded`.

- [ ] **Step 8: PIE de humo**

Abrir `Tutorial_A_Map`, PIE. Expected:
- No crash.
- Log `Dialogue ID ... not found` solo si el ID no existe.
- `TutorialWBP` creado (widget visible).
- `LevelSequence` resuelto y posición 0.
- Sin erratas de cast.

- [ ] **Step 9: Commit**

```bash
git add Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp
git commit -m "feat: load tutorial dialogue and cache runtime references"
```

---

### Task 3: Pipeline de diálogo y correcciones de cierre

**Files:**
- Modify: `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`
- Modify: `Source/LittleLights/LL_PlayerControllerBase.h` (visibilidad de `ChangeToGameInput`)
- Test: compilación UBT + PIE

**Interfaces:**
- Consumes: `DialogueLines`, `InDialogue`, `BPPlayerController`, `CachedPlayer`, `CachedSequencePlayer`.
- Produces: `ShowDialogue`, `ShowNextDialogue`, `CloseDialogue`, `DialogueEnded`, `BindDialogueEndDelegate`, `UnbindDialogueEndDelegate`.

- [ ] **Step 0: Hacer público `ChangeToGameInput`**

En `Source/LittleLights/LL_PlayerControllerBase.h`, mover la declaración `void ChangeToGameInput();` de `protected` a `public`. No cambiar su implementación.

- [ ] **Step 1: Implementar `ShowDialogue`**

```cpp
InDialogue = Num;
ShowNextDialogue(Pause, ShoulPlayAfterClose, KeepDialogue, true);
```

- [ ] **Step 2: Implementar `ShowNextDialogue`**

Orden exacto:

1. Si `!BPPlayerController || !CachedPlayer`: `InitializeReferences()` y `BindAdvanceDelegate()`. Luego, si `BPPlayerController` sigue nulo, `UE_LOG` warning + `return`.
2. Guardar flags **siempre**:
   ```cpp
   ShouldPlayAfterClose = ShouldPlayAfterClose;
   KeepDialogueWindow = KeepDialoguePanel;
   PlayerCanMove = bPlayerCanMove;
   ```
   (usar `this->ShouldPlayAfterClose` si el compilador se queja por shadowing).
3. `if (PauseTimeLine) PauseSequence();`.
4. `if (CachedPlayer) CachedPlayer->StopCharacter();`.
5. `if (!DialogueLines.IsValidIndex(InDialogue)) { UE_LOG(LogTutorialManager, Warning, TEXT("NO DIALOGUE FOUND")); return; }`.
6. `BPPlayerController->ShowDialogue(DialogueLines[InDialogue], true);`.
7. `DialogueActivated = true;`.
8. `BindDialogueEndDelegate();`.
9. `if (CachedPlayer) CachedPlayer->StopCharacter();` (bloquea movimiento actual).
10. `UE_LOG(LogTutorialManager, Log, TEXT("DialogueDisplaying %d"), InDialogue);`.

No modificar `InDialogue`.

- [ ] **Step 3: Implementar `BindDialogueEndDelegate` / `UnbindDialogueEndDelegate`**

```cpp
if (BPPlayerController && !bDialogueEndDelegateBound)
{
    BPPlayerController->OnDialogueLinesOver.AddDynamic(this, &ALL_TutorialManager::DialogueEnded);
    bDialogueEndDelegateBound = true;
}
```

`Unbind`:

```cpp
if (BPPlayerController && bDialogueEndDelegateBound)
{
    BPPlayerController->OnDialogueLinesOver.RemoveDynamic(this, &ALL_TutorialManager::DialogueEnded);
    bDialogueEndDelegateBound = false;
}
```

- [ ] **Step 4: Implementar `CloseDialogue` corregido**

```cpp
if (CachedPlayer && CanMove)
{
    CachedPlayer->ContinueMovement();
}

if (BPPlayerController)
{
    BPPlayerController->ShowDialogue(FLL_DialogueLineStruct(), false);
}

DialogueActivated = false;

if (CloseDialogueWindow && BPPlayerController)
{
    BPPlayerController->ChangeToGameInput();
}

UnbindDialogueEndDelegate();
```

La ventana se cierra siempre; ya no depende de `DialogueActivated`.

- [ ] **Step 5: Implementar `DialogueEnded`**

```cpp
DialogueActivated = false;

if (TutorialPanelActive)
{
    CloseTutorialPanel();
}

if (ShouldPlayAfterClose && CachedSequencePlayer)
{
    CachedSequencePlayer->Play();
}

if (!KeepDialogueWindow)
{
    CloseDialogue(PlayerCanMove, true);
}
else
{
    if (CachedPlayer && PlayerCanMove)
    {
        CachedPlayer->ContinueMovement();
    }
    UnbindDialogueEndDelegate();
}
```

- [ ] **Step 6: Compilar**

Run: comando UBT.
Expected: `Build succeeded`.

- [ ] **Step 7: PIE de diálogo**

En `Tutorial_A_Map`:
- `ShowDialogue(0)` muestra la línea 0, pausa secuencia, bloquea movimiento.
- Llamar `CloseDialogue(true, true)` con diálogo activo: cierra ventana, restaura movimiento, vuelve a input de juego. (Review Focus 1)
- `ShowDialogue(0, true, true, true)` y terminar: la ventana permanece visible; movimiento restaurado; sin `ChangeToGameInput`. (Review Focus 2)
- Repetir `ShowDialogue`/`DialogueEnded` dos veces: no hay doble avance ni doble cierre. (Review Focus 4)

- [ ] **Step 8: Commit**

```bash
git add Source/LittleLights/LL_PlayerControllerBase.h Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp
git commit -m "feat: implement tutorial dialogue pipeline and close fix"
```

---

### Task 4: Secuencia, panel, movimiento y Tick

**Files:**
- Modify: `Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp`
- Test: compilación UBT + PIE

**Interfaces:**
- Consumes: `CachedSequencePlayer`, `CachedPlayer`, `CachedOverlay`, `BPLLGameHUD`, hooks UI.
- Produces: `PauseSequence`, `PlaySequence`, `ShowPanel`, `CloseTutorialPanel`, `InstructionHighlight`, `StopMovement`, `OnInterationPressed_Event`, `Tick`.

- [ ] **Step 1: Implementar `PauseSequence` y `PlaySequence`**

```cpp
void ALL_TutorialManager::PauseSequence()
{
    if (CachedSequencePlayer) CachedSequencePlayer->Pause();
}

void ALL_TutorialManager::PlaySequence(float Time, bool Seconds, bool ShouldPlay)
{
    if (!CachedSequencePlayer) return;

    if (Seconds)
    {
        CachedSequencePlayer->SetPlaybackPosition(
            FMovieSceneSequencePlaybackParams(Time, EUpdatePositionMethod::Jump));
    }

    if (ShouldPlay) CachedSequencePlayer->Play();
}
```

- [ ] **Step 2: Implementar `ShowPanel` y `CloseTutorialPanel`**

```cpp
void ALL_TutorialManager::ShowPanel(int32 Num)
{
    TutorialPanelActive = true;
    PlayerCanMove = false;
    if (CachedPlayer) CachedPlayer->StopCharacter();
    if (CachedPlayer) CachedPlayer->DisableInteraction(true);
}

void ALL_TutorialManager::CloseTutorialPanel()
{
    RemoveTutorialPanelFromStack();
    TutorialPanelActive = false;
    PlayerCanMove = true;
    if (CachedPlayer) CachedPlayer->ContinueMovement();
    if (CachedPlayer) CachedPlayer->DisableInteraction(false);
}
```

- [ ] **Step 3: Implementar `InstructionHighlight` y `StopMovement`**

```cpp
void ALL_TutorialManager::InstructionHighlight(const FText& TextToShow, bool RemoveByTimer)
{
    PushTutorialPanelToStack(TextToShow, RemoveByTimer);
}

void ALL_TutorialManager::StopMovement(bool Stop)
{
    PlayerCanMove = !Stop;
    if (!CachedPlayer) return;
    if (Stop) CachedPlayer->StopCharacter();
    else CachedPlayer->ContinueMovement();
}
```

- [ ] **Step 4: Implementar `OnInterationPressed_Event`**

```cpp
if (DialogueActivated && BPPlayerController)
{
    BPPlayerController->ShowNextDialogue();
}
```

- [ ] **Step 5: Implementar `Tick`**

```cpp
if (!BPLLGameHUD) RefreshHUDBindings();
if (!CachedOverlay && BPLLGameHUD) CachedOverlay = BPLLGameHUD->PlayerOverlay;

if (CachedOverlay && CachedSequencePlayer)
{
    CachedOverlay->SetSequenceTimer(CachedSequencePlayer->GetCurrentTime().AsSeconds());
}
```

- [ ] **Step 6: Implementar `EndPlay` para desbindear**

Ya hecho en Task 2; confirmar que `UnbindDialogueEndDelegate` y `UnbindAdvanceDelegate` están.

- [ ] **Step 7: Compilar**

Run: comando UBT.
Expected: `Build succeeded`.

- [ ] **Step 8: PIE de humo**

- `ShowPanel(0)` bloquea movimiento/interacción; `CloseTutorialPanel()` los restaura.
- `InstructionHighlight` empuja texto (hook BP aún no implementado; log/placeholder hasta Task 6).
- `PauseSequence`/`PlaySequence(2.0, true, true)` saltan y reproducen.
- Tick actualiza `SetSequenceTimer` sin spam de logs.

- [ ] **Step 9: Commit**

```bash
git add Source/LittleLights/Private/Tutorial/LL_TutorialManager.cpp
git commit -m "feat: port tutorial sequence, panel and movement control"
```

---

### Task 5: Preflight y renombrado de variables en el Blueprint padre

**Files:**
- Modify: `Content/Blueprints/LevelManagers/BP_TutorialManager_Base.uasset`
- Modify: `Content/Blueprints/LevelManagers/BP_LevelManagerBase.uasset` (si el editor lo actualiza)
- Modify: hijos si el editor los re-guarda: `BP_Tutorial_A_01`, `BP_Tutorial_B_02`, `BP_Tutorial_C_01`, `BP_Tutorial01`, `BP_Tutorial01_B`, `BP_Tutorial02`, `BP_Tutorial03`, `BP_Maze_01`, `BP_TestLevel_01`
- Test: editor + PIE de datos

**Interfaces:**
- Consumes: C++ compilado de Tasks 1–4.
- Produces: variables del Blueprint renombradas y valores de hijos preservados; clases UI asignadas.

- [ ] **Step 1: Crear rama y respaldar**

```bash
git checkout -b feature/bp-tutorial-manager-to-cpp
git status
```

Guardar/duplicar los assets listados. No continuar si hay cambios ajenos sin commit.

- [ ] **Step 2: Preflight de overrides**

En el editor, abrir cada hijo y comprobar que no sobrescribe `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `PauseSequence`, `PlaySequence`, `InstructionHighlight`, `StopMovement` ni `OnInterationPressed_Event`. Si alguno lo hace, detenerse y migrar ese override o convertirlo en `BlueprintNativeEvent` antes de reparentar.

- [ ] **Step 3: Renombrar variables en `BP_TutorialManager_Base`**

Renombrar exactamente:

| Antes | Después |
|---|---|
| `In Level` | `InLevel` |
| `Dialogue Lines` | `DialogueLines` |
| `BP Player Controller` | `BPPlayerController` |
| `BP LLGame HUD` | `BPLLGameHUD` |
| `Player Can Move` | `PlayerCanMove` |
| `EmtpyDialogue Struct` | `EmptyDialogueStruct` |

El editor debe propagar el rename a hijos y nodos. Compilar y guardar el Blueprint.

- [ ] **Step 4: Verificar datos de hijos**

Para cada hijo, comprobar:
- `DialoguesDT` conserva el DataTable.
- `DialoguesID` conserva el string.
- `InLevel` conserva el enum.

- [ ] **Step 5: Commit de assets**

```bash
git add Content/Blueprints/LevelManagers/BP_TutorialManager_Base.uasset Content/Blueprints/LevelManagers/BP_LevelManagerBase.uasset Content/Blueprints/LevelManagers/BP_Tutorial_A_01.uasset Content/Blueprints/LevelManagers/BP_Tutorial_B_02.uasset Content/Blueprints/LevelManagers/BP_Tutorial_C_01.uasset Content/Blueprints/LevelManagers/BP_Tutorial01.uasset Content/Blueprints/LevelManagers/BP_Tutorial01_B.uasset Content/Blueprints/LevelManagers/BP_Tutorial02.uasset Content/Blueprints/LevelManagers/BP_Tutorial03.uasset Content/Blueprints/LevelManagers/BP_Maze_01.uasset Content/Blueprints/LevelManagers/BP_TestLevel_01.uasset
git commit -m "chore: rename tutorial manager variables for C++ migration"
```

---

### Task 6: Reparent, limpieza de EventGraph y hooks UI

**Files:**
- Modify: `Content/Blueprints/LevelManagers/BP_TutorialManager_Base.uasset`
- Test: compilación del Blueprint + PIE

**Interfaces:**
- Consumes: `ALL_TutorialManager` de Tasks 1–4.
- Produces: `BP_TutorialManager_Base` sin lógica salvo hooks y stub; hijos sin cambios funcionales.

- [ ] **Step 1: Reparentar**

`BP_TutorialManager_Base` → Class Settings → Parent Class = `ALL_TutorialManager`.

- [ ] **Step 2: Borrar variables duplicadas**

Borrar del Blueprint todas las variables migradas en §4.3 del spec, incluida `EmptyDialogueStruct`. Si el editor impide borrar por conflicto, borrar primero las que coinciden con propiedades nativas y recompilar.

- [ ] **Step 3: Borrar eventos migrados**

Borrar del EventGraph:
`BeginPlay`, `Tick`, `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `Close Tutorial Panel`, `PauseSequence`, `PlaySequence`, `InstructionHighlight`, `StopMovement`, `OnInterationPressed_Event`, `ReceiveActorBeginOverlap`.

No borrar aún `Close Dialogue`.

- [ ] **Step 4: Mantener `Close Dialogue` como stub**

Dejar el custom event `Close Dialogue(CanMove, CloseDialogue)` con un solo nodo que llame a `CloseDialogue(CanMove, CloseDialogue)`. Esto conserva el event track de `IntroTutoA_01`.

- [ ] **Step 5: Implementar los dos hooks UI**

Añadir al EventGraph:

- Event `PushTutorialPanelToStack(TextToShow, RemoveByTimer)`:
  - `Cast To WBP_TutorialContainer` desde `TutorialWBP`.
  - Si es válido: `PushWidgetToStack(TutorialPanelClass, TextToShow, RemoveByTimer)`.
- Event `RemoveTutorialPanelFromStack()`:
  - `Cast To WBP_TutorialContainer` desde `TutorialWBP`.
  - Si es válido: `RemoveWidgetFromStack` con el mismo nodo/valor que usaba `Close Tutorial Panel`.

- [ ] **Step 6: Asignar clases UI en defaults**

En `BP_TutorialManager_Base` Class Defaults:
- `TutorialWidgetClass = WBP_TutorialContainer_C`.
- `TutorialPanelClass = WBP_TutorialController_C`.

- [ ] **Step 7: Compilar el Blueprint**

Compilar y guardar `BP_TutorialManager_Base` y `BP_LevelManagerBase`. Expected: 0 errores, 0 warnings de nodos huérfanos.

- [ ] **Step 8: PIE de apertura**

Abrir `Tutorial_A_Map`:
- No aparece doble diálogo ni doble widget.
- El BeginPlay nativo carga datos/crea widget.
- Los hijos conservan `DialoguesID`/`DialogueLines`.

- [ ] **Step 9: Commit**

```bash
git add Content/Blueprints/LevelManagers/BP_TutorialManager_Base.uasset Content/Blueprints/LevelManagers/BP_LevelManagerBase.uasset
git commit -m "refactor: reparent tutorial manager to C++ base"
```

---

### Task 7: Verificación completa, limpieza y changelog

**Files:**
- Modify: `CHANGELOG.md`
- Test: UBT + PIE completo + búsqueda estática

**Interfaces:**
- Consumes: todo lo anterior.
- Produces: migración verificada y documentada.

- [ ] **Step 1: Compilar editor**

Run: comando UBT.
Expected: `Build succeeded`.

- [ ] **Step 2: PIE completo**

1. Entrada a `Tutorial_A_Map`: carga DataTable, crea contenedor, resuelve secuencia, `LevelChanged` + `SaveGame`.
2. `ShowDialogue(0)`: pausa, detiene personaje, muestra línea, bloquea movimiento.
3. Avance con input: overlay avanza; al terminar se dispara `DialogueEnded`.
4. Fin normal: restaura movimiento, reanuda secuencia, cierra ventana, vuelve a input de juego.
5. `KeepDialogueWindow = true`: ventana permanece; movimiento restaurado; sin cambio a input de juego. (Review Focus 2)
6. `ShowPanel`/`CloseTutorialPanel`: bloqueo/restauración de movimiento e interacción.
7. `InstructionHighlight`: texto empujado al stack; timer según `RemoveByTimer`.
8. `PauseSequence`/`PlaySequence`: pausa, salto y play.
9. `CloseDialogue` con diálogo activo: cierra. (Review Focus 1)
10. `IntroTutoA_01`: `Close Dialogue` sigue funcionando. (Review Focus 5)
11. Assets ausentes: sin controller/pawn/DT/ID/secuencia/widget no crashea. (Review Focus 3)
12. Save/load: `LevelChanged`/`SaveGame` al entrar; sin doble evento al recargar.
13. Repetir diálogo dos veces: sin delegates duplicados. (Review Focus 4)
14. Abrir `BP_Tutorial_B_02`, `BP_Tutorial_C_01`, `BP_Tutorial01`, `BP_Tutorial02`, `BP_Tutorial03`, `BP_Maze_01`, `BP_TestLevel_01`: mismo flujo inicial que antes.

- [ ] **Step 3: Verificación estática**

En el editor, comprobar:
- `BP_TutorialManager_Base` solo tiene hooks UI + stub `Close Dialogue`.
- No hay variables duplicadas.
- No hay `PrintString` de debug.
- Los nodos `ShowDialogue`, `ShowNextDialogue`, `ShowPanel`, `DialogueEnded`, `PauseSequence`, `PlaySequence`, `InstructionHighlight`, `StopMovement`, `OnInterationPressed_Event` no existen en el EventGraph del padre.

No usar `rg` sobre `.uasset` como criterio: la name table conserva strings aunque la lógica se haya borrado.

- [ ] **Step 4: Actualizar `CHANGELOG.md`**

Añadir entrada con: nueva clase `ALL_TutorialManager`, migración del manager, fixes de cierre/`KeepDialogueWindow`, y verificación PIE.

- [ ] **Step 5: Commit final**

```bash
git add CHANGELOG.md
git commit -m "docs: record tutorial manager C++ migration"
```

---

## Self-review notes

- **Spec coverage:** Tasks 1–4 cubren §5 completo; Task 5 cubre §7.1–§7.3; Task 6 cubre §7.3–§7.4; Task 7 cubre §8.
- **No automated tests:** el proyecto no tiene framework; se usa UBT + PIE explícito, igual que la migración previa.
- **Riesgo abierto:** los overrides de eventos en hijos se confirman en Task 5, Step 2 antes de reparentar. Si existen, el plan se detiene y se migra el override.
- **Decisiones confirmadas:** `KeepDialogueWindow` conserva la ventana (cambio deliberado), `CloseDialogue` cierra siempre, `LevelChanged`/`SaveGame` se mantienen.
