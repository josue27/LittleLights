# Migración de la lógica de `BP_Totem` a `ALL_Tottem` (C++)

- **Fecha:** 2026-10-29
- **Estado:** aprobado el 2026-10-29.
- **Clase destino:** `ALL_Tottem` (`Source/LittleLights/Public/LL_Tottem.h`, `Source/LittleLights/Private/LL_Tottem.cpp`)
- **Blueprint origen:** `/Game/Blueprints/Tottems/BP_Totem` (hijo de `LL_Tottem`)
- **Objetivo:** mover toda la lógica del EventGraph, ConstructionScript, timelines y variables de `BP_Totem` a C++, dejando el Blueprint como subclase delgada de arte/configuración y datos de instancia.

---

## 1. Intención y porqué

`BP_Totem` concentra hoy comportamiento de gameplay importante: descubrimiento del totem, activación de fragmentos, spawn del beast, animación de piezas entregadas, secuencia de completado y efectos de luz/decal. Ese comportamiento está implementado con timelines y macros del Blueprint, lo que dificulta depuración, diffing y reutilización.

La migración busca:

- Que `ALL_Tottem` sea la única fuente de verdad de la lógica del totem.
- Mantener el mismo comportamiento observable y el mismo arte/instancias de nivel.
- Conservar la capacidad de ajustar curvas, tiempos, widget y assets desde el editor.
- Evitar dependencias duras de C++ hacia clases Blueprint (`BP_Totem_Fragment`, `BP_TotemPieceTrail`).

## 2. Decisiones del usuario (fijas)

Estas decisiones ya fueron tomadas y no se reabren:

1. **Componentes:** declararlos en C++ (`CreateDefaultSubobject`). Borrar los nodos SCS duplicados del Blueprint. Mallas, materiales y transforms se configuran en los defaults del Blueprint y se valida visualmente.
2. **Timelines:** `UTimelineComponent` en C++ con cuatro assets `UCurveFloat` editables, con las mismas duraciones y claves que los timelines actuales.
3. **Hooks a otros Blueprints:** usar reflexión (`FindFunction` + `ProcessEvent`) para llamar `Activate(bool)` en `BP_Totem_Fragment` y `ShowPath(bool)` en `BP_TotemPieceTrail`. No se modifican esos Blueprints.
4. **Código muerto:** política “solo debug”. Se elimina lo que es puramente debug (`InputKey M`, `PostProcessVolume`, flare/emitter loop, prints en pantalla, `DrawDebugLine`). Se conserva y porta `SpawnDecal` como API aunque hoy no se invoque, y se conservan las llamadas a sonido y camera shake con sus assets actuales (`OrbZoneLightUp_1`, `TotemCompleted_ShakeCam`).

## 3. Objetivos, no-objetivos y anti-objetivos

### Objetivos

- Portar a C++ el comportamiento completo del totem.
- Mantener los datos serializados de las instancias de `BP_Totem` en los mapas.
- Mantener nombres de componentes y propiedades para que el arte y las referencias de nivel sigan funcionando.
- Dejar `BP_Totem` sin lógica de gameplay ni timelines propios.
- Corregir el bug de animación cuando se entregan varias piezas a la vez (ver §7.3).
- Corregir la visibilidad de piezas entregadas al cargar una partida a mitad de nivel (ver §7.8).

### No-objetivos

- No modificar `BP_Totem_Fragment`, `BP_TotemPieceTrail`, `WBP_TotemDiscovered`, el GameMode, el PlayerCharacter, el HUD ni el sistema de guardado.
- No rediseñar el arte, las mallas, los materiales ni la disposición del totem en los niveles.
- No renombrar la clase ni corregir las erratas históricas (`Tottem`, `TottemPiece`, `DeltaIntenistyBase`) salvo que se indique.
- No migrar otros Blueprints.
- No cambiar el formato de save game ni el flujo de `ULLGameManager`.

### Anti-objetivos

- Que la lógica corra dos veces (C++ + Blueprint) durante o después de la migración.
- Perder referencias de instancia (`DirectionalLight`, `TotemPiecePaths`, `DelayShowPieces`, `EndDecalEffect`) en los mapas.
- Introducir dependencias duras de C++ a clases Blueprint.
- Cambiar el look o los tiempos de la secuencia de descubrimiento/completado.
- Dejar el Blueprint en un estado que no compile o que conserve nodos huérfanos.

## 4. Estado actual relevante

### 4.1 Clase y Blueprint

- `ALL_Tottem` ya existe con `RootComp` (`SceneComponent`) y `CapsuleColider` (`CapsuleComponent`).
- `BP_Totem` añade por SCS: `TotemBase`, `TottemLocation`, `PiecesA`, `TotemPieceA_A..E`, `DecalDiscover`.
- `BP_Totem` es el único Blueprint hijo de `LL_Tottem`. `BP_MainTottem_Test`, `BP_Tottem_Base` y `NewBlueprint` no heredan de `ALL_Tottem`.
- Los únicos assets que referencian `BP_Totem` son mapas (ver §8). Ningún otro Blueprint depende de sus variables, eventos o funciones.

### 4.2 Referencias de instancia que hay que preservar

En instancias de nivel, `BP_Totem` usa propiedades `EditInstanceOnly`/`EditAnywhere`:

| Propiedad | Tipo actual | Uso |
|---|---|---|
| `DirectionalLight` | `ADirectionalLight*` | Luz que se apaga al inicio y se enciende al completar |
| `TotemPiecePaths` | `TArray<BP_TotemPieceTrail_C*>` | Tralis que se muestran para piezas no entregadas |
| `DelayShowPieces` | `float` (default 3.0) | Retardo antes de activar fragmentos/spawnear beasts |
| `EndDecalEffect` | `ADecalActor*` | Usado por `SpawnDecal` (hoy no invocado) |
| `discovered`, `InLevel`, `TotemPieces`, `TextForInteraction`, `TotemCompleted` | ya en C++ | Estado existente |

`DelayShowPieces`, `DirectionalLight` y `EndDecalEffect` se migran a C++ con **el mismo nombre y tipo**. `TotemPiecePaths` se queda como variable de Blueprint por una razón de serialización (ver §6.5).

### 4.3 Timelines actuales

| Timeline | Duración | Uso |
|---|---:|---|
| `PieceMovement` | 2.0 s | Mover pieza entregada desde el jugador hasta su posición |
| `ScaleDecalDelta` | 3.0 s | Escalar `DecalDiscover` de 1 a 50 |
| `IntensityDirectionLight` | 5.0 s | Intensidad de luz de 0 a 20 |
| `DeltaIntenistyBase` | 2.0 s | `EmissionIntensity` del material base de 0 a 3 |

Las cuatro usan `LengthMode = TL_TimelineLength`, `bAutoPlay = false`, `bLoop = false`, tick group `TG_PrePhysics`.

**Importante:** la duración del timeline no siempre coincide con el último key de la curva. `PieceMovement` termina en 2.0 s aunque su curva termina en 1.0 s; `IntensityDirectionLight` termina en 5.0 s aunque su último key está en 2.998794 s. El C++ debe fijar la duración explícitamente y verificarla tras `AddInterpFloat` (ver §7.4).

## 5. Comportamiento actual exacto (a preservar)

### 5.1 `BeginPlay` (Blueprint)

Después del `BeginPlay` nativo actual, el Blueprint ejecuta en secuencia:

1. `HideTotemPieces`.
2. `DecalDiscover->SetVisibility(false, false)`.
3. `DirectionalLight->GetLightComponent()->SetIntensity(0)`.
4. `TottemBaseMAT->SetScalarParameterValue("EmissionIntensity", 0)`.

El `BeginPlay` nativo actual hace además:

- Cachear `LLPlayerState` y fijar `LevelPiecesToFind = TotemPieces.Num()`.
- Bindear `SendLevelCompleted` a `GameMode->OnLevelCompleted`.
- Ocultar y desactivar colisión de cada `TotemPiecePlaced`.

La migración conserva el orden: primero el `BeginPlay` nativo existente, luego el comportamiento del Blueprint.

### 5.2 `HideTotemPieces`

Para cada `FTottemPieceState` en `TotemPieces`:

- Si `Delivered == true`, no hace nada.
- Si no, según `PieceType` (A–E), oculta el componente correspondiente con `SetVisibility(false, true)`.

No altera colisión.

### 5.3 `Interact`

El evento Blueprint hace:

1. Llamar `Parent: Interact` (la implementación C++ actual).
2. Si `discovered == true`, llamar `ShowTotemPiecePaths`.

Como la implementación C++ marca `discovered = true` al descubrir, en la primera interacción el branch ya es verdadero y también se muestran los paths. El C++ debe llamar `ShowTotemPiecePaths()` al final de `Interact_Implementation` cuando `discovered` sea verdadero.

La implementación C++ actual no cambia:

- Cachea `Player`.
- Si no descubierto: `discovered = true`, `TotemDiscoveredEvent()`, HUD, `ULLGameManager::SetTotemDiscovered`, `CapturePlayerProgress`, `SaveGame`.
- Si ya descubierto y el jugador lleva piezas: `AddTotemPiece_Implementation(Player)`.
- Broadcast `OnInteractionStarted` y un timer de 2 s para `OnInteractionEnded`.

### 5.4 `TotemDiscoveredEvent` (Blueprint)

1. `DeltaIntenistyBase->Play()`.
2. Update: `TottemBaseMAT->SetScalarParameterValue("EmissionIntensity", Lerp(0, 3, Alpha))`.
3. Finished (a los 2 s):
   - Crear `WBP_TotemDiscovered_C` con `OwningPlayer = GetPlayerController(0)`.
   - `AddToViewport`.
   - Secuencia:
     - **Rama A:** `Delay(DelayShowPieces)` → por cada `FTottemPieceState` con `Delivered == false`:
       - Cast de `TotemPice` (el actor `ATottem_Piece`) a `BP_Totem_Fragment_C`.
       - Si el cast tiene éxito: `Activate(true)`.
       - Si `Activate` se ejecutó: Cast a `ALL_GameModeBase` y `SpawnBeast()`.
       - Por tanto `SpawnBeast()` se llama **una vez por pieza no entregada**, no una sola vez por totem.
     - **Rama B:** `ShowTotemPiecePaths()` inmediatamente después de `AddToViewport` (no espera el Delay).

Notas:

- El widget se crea recién cuando termina el timeline de 2 s.
- El `Delay` y la rama de paths arrancan a la vez; la secuencia de Blueprint no bloquea la segunda rama.
- `RestoreDiscoveredState` llama a este mismo evento.

### 5.5 `ShowTotemPiecePaths`

Para cada índice `i` de `TotemPiecePaths`:

- Toma `TotemPieces[i].Delivered`.
- Si `Delivered == false`, llama `ShowPath(true)` sobre el trail.
- Si `Delivered == true`, no hace nada (no lo oculta).

Si los arrays no están alineados o el índice no existe, el Blueprint trata el estado como no entregado y muestra el path. En C++ se usa el mismo criterio: si no hay estado válido, se muestra.

### 5.6 `AddTotemPiece` (C++ actual, sin cambios de comportamiento)

- Recorre `InstigatorPlayer->TottemPieces` contra `TotemPieces`.
- Si coincide `PieceType` y no está `Delivered`: `RemoveTotemPiece()`, HUD, `Delivered = true`, `GameManager->AddDeliveredPiece(Type)`, agrega el tipo a `TMap<TottemPieceType,FVector> PiecesToMove`.
- Vacía `InstigatorPlayer->TottemPieces`.
- Captura progreso y guarda.
- Llama `MovePieceAnim(PiecesToMove)`.

### 5.7 `MovePieceAnim` (Blueprint)

1. `Parent: MovePieceAnim` (la declaración actual es `BlueprintImplementableEvent`; se convierte en nativa).
2. Guarda el mapa en `Pieces to Move Info`.
3. Itera `TottemPieceType` en orden A→E.
4. Para cada tipo presente en el mapa:
   - Llama `GetTotemPieceByType(Type)`, que devuelve el componente y su `K2_GetComponentLocation()`.
   - Hace `AddUnique` del componente en `PieceToMove`.
   - Ejecuta un `Decrement Int` sobre `PiecesToDeliver` cuyo resultado **no está conectado** (nodo muerto).
5. Llama `StartMovingPiecesAnim`.

`GetTotemPieceByType` es una función local del Blueprint con variables locales `PieceSelected` y `LocSelected`; hace un switch por tipo y devuelve el componente correspondiente y su ubicación actual. No usa `EndPosition`.

### 5.8 `StartMovingPiecesAnim`

1. `PieceToMove[InMovingPIece]->SetVisibility(true, true)`.
2. `OriginalPos = Player->GetActorLocation() + (0,0,100)`.
3. `PieceMovement->PlayFromStart()`.

### 5.9 `PieceMovement` Update

- `Lerp (Vector)(OriginalPos, FinalLoc, Alpha)`.
- `SetWorldLocation` sobre el componente devuelto por la **última** llamada a `GetTotemPieceByType`.
- `FinalLoc` es la ubicación del componente de la **última** pieza procesada en `MovePieceAnim`.

Esto genera el bug de múltiples piezas: todas las piezas de la cola se mueven al componente/posición de la última pieza entregada. Ver §7.3.

### 5.10 `PieceMovement` Finished / `MovePieceAnimEnded`

En el Blueprint:

1. Llama `MovePieceAnimEnded` (hoy el C++ hace `return;`).
2. `Increment Int` sobre `InMovingPIece`.
3. Branch `InMovingPIece >= PieceToMove.Length`:
   - **Verdadero:** Branch `PiecesToDeliver == 0`:
     - **Verdadero:** `TotemCompletion()`.
     - **Falso:** rama muerta (sin conexión).
   - **Falso:** `StartMovingPiecesAnim()` (siguiente pieza).

`PiecesToDeliver` **nunca se escribe** en el Blueprint:

- `HideTotemPieces` usa `IncrementInt` sobre `PiecesToDeliver`, pero el `Result` no está conectado.
- `MovePieceAnim` usa `DecrementInt` sobre `PiecesToDeliver`, pero el `Result` no está conectado.
- No existe ningún nodo `Set PiecesToDeliver`; todas las lecturas (incluidos los `Get` de `HideTotemPieces` y del EventGraph) quedan sin escritura.

Por lo tanto vale siempre 0 y el branch `PiecesToDeliver == 0` siempre es verdadero. El efecto real es: al terminar la última animación de la cola se llama siempre `TotemCompletion()`. La migración elimina `PiecesToDeliver` y llama `TotemCompletion()` directamente; el comportamiento observable es idéntico.

### 5.11 `TotemCompletion`

Cuenta cuántos `Delivered == true` hay en `TotemPieces`. Si `DeliveredCount >= TotemPieces.Num()` llama `SendLevelCompleted()`.

### 5.12 `SendLevelCompleted`

Sin cambios:

- Si `bDebug`, retorna.
- `Execute_BeaconCompleted(GM)`, sobre el pawn del primer PlayerController y sobre sí mismo.
- `TotemCompleted = true`.
- `ShowTotemPiecesHUD(true)`.

### 5.13 `BeaconCompleted` (Blueprint)

El evento Blueprint está detrás de un `Do Once`:

1. `Parent: Beacon Completed` (implementación C++ actual: log + `GameManager->LevelCompleted(InLevel)`).
2. Print `"Beacon Completed BP "` (debug, se elimina).
3. `PlaySound2D(None)` (se conserva con asset opcional).
4. `Delay(0.8)`.
5. Cast a `ALL_GameModeBase` → `LevelCompleted()`.
6. Print `"Totem:Totem Completed"` (debug, se elimina).
7. `DecalDiscover->SetVisibility(true, false)`.
8. Secuencia:
   - `ScaleDecalDelta->PlayFromStart()`; update: `SetWorldScale3D(VLerp(1, 50, Delta))` sobre `DecalDiscover`.
   - `PlayWorldCameraShake(None, GetActorLocation(), Inner=0, Outer=1000, Falloff=1)`.
   - `DirectionalLight->GetLightComponent()` → `IntensityDirectionLight->Play()`; update: `SetIntensity(Lerp(0, 20, Alpha))`.
   - `GetActorOfClass(PostProcessVolume)` (rama muerta, se elimina).

El `Do Once` protege **todo** el evento Blueprint, incluido el `Parent`. Como hoy todas las llamadas pasan por `Execute_BeaconCompleted` y el Blueprint lo overridea, la implementación nativa actual también corre una sola vez por totem. Al migrar, el guard `bBeaconCompletedHandled` debe cubrir toda la implementación nativa (cuerpo actual + secuencia visual).

### 5.14 `SpawnDecal`

Custom event nunca invocado en el Blueprint:

- Si `EndDecalEffect == nullptr`: `SpawnActor<ADecalActor>` con `GetActorTransform()` y asignar a `EndDecalEffect`.
- Luego `SetDecalMaterial(None)` (no-op).

Se porta como `UFUNCTION(BlueprintCallable)`.

### 5.15 Código muerto detectado

- `InputKey M`.
- `PostProcessVolume` / `GetActorOfClass`.
- Flare/emitter `SpawnEmitterAtLocation` y `SpawnActor BP_TotemPiecePathFlare` dentro de un loop no conectado.
- `EndDecal` (`FMovieSceneBindingProxy`).
- `BeaconCompleted_Debug`.
- Prints en pantalla y `DrawDebugLine` del ConstructionScript.
- `PiecesToDeliver` (estado nunca escrito; ver §5.10).
- El resultado sin conectar de `IncrementInt`/`DecrementInt` sobre `PiecesToDeliver`.

## 6. Diseño C++

### 6.1 Cabecera: componentes

Agregar a `LL_Tottem.h` (dentro de `ALL_Tottem`):

```cpp
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemBase;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UArrowComponent> TottemLocation;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UArrowComponent> PiecesA;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemPieceA_A;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemPieceA_B;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemPieceA_C;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemPieceA_D;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UStaticMeshComponent> TotemPieceA_E;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
TObjectPtr<UDecalComponent> DecalDiscover;
```

No cambiar los nombres: son los mismos nodos SCS actuales y los mapas serializan overrides por nombre.

### 6.2 Jerarquía y defaults de componentes

En el constructor de C++:

| Componente | Clase | Padre | Transform relativo | Arte / colisión |
|---|---|---|---|---|
| `TotemBase` | `UStaticMeshComponent` | `SceneComponent` (RootComp) | 0,0,0; rot 0; escala 1 | Malla `SM_Base_A`; materiales observados `MI_BaseBottom` (slot 0) y `MI_BaseTop` (slot 1); `BlockAllDynamic`; `Wall = Overlap`; `bAutoWeld = true`; Movable |
| `TottemLocation` | `UArrowComponent` | `SceneComponent` | 0,0,0; rot 0; escala 1 | Defaults de flecha; sin colisión; Movable |
| `PiecesA` | `UArrowComponent` | `TotemBase` | 0,0,159; rot 0; escala 1 | Defaults de flecha; sin colisión; Movable |
| `TotemPieceA_A` | `UStaticMeshComponent` | `PiecesA` | 16,-4,3 | Malla `DM_BigTottemA_Piece_A`; material `MI_BigTottem_A`; misma colisión que TotemBase; Movable |
| `TotemPieceA_B` | `UStaticMeshComponent` | `PiecesA` | -9,-1,0 | `DM_BigTottemA_Piece_B`; `MI_BigTottem_A` |
| `TotemPieceA_C` | `UStaticMeshComponent` | `PiecesA` | -5,2,-30 | `DM_BigTottemA_Piece_C`; `MI_BigTottem_A` |
| `TotemPieceA_D` | `UStaticMeshComponent` | `PiecesA` | -2,0,45 | `DM_BigTottemA_Piece_D`; `MI_BigTottem_A` |
| `TotemPieceA_E` | `UStaticMeshComponent` | `PiecesA` | 1,0,70 | `DM_BigTottemA_Piece_E`; `MI_BigTottem_A` |
| `DecalDiscover` | `UDecalComponent` | `SceneComponent` | 0,0,36; rot Pitch=90, Yaw=0, Roll=0; escala 1 | Material `M_TotemEndCircle_Decal_Inst`; `DecalSize=(128,256,256)`; `bDestroyOwnerAfterFade=true`; `bAutoActivate=false`; Movable |

Notas:

- `RootComp` y `CapsuleColider` ya existen; no se recrean.
- Las mallas/materiales se asignan en los **defaults del Blueprint** sobre los componentes heredados (decisión del usuario), no con `ConstructorHelpers` en C++. Si al borrar los nodos SCS el mesh no conserva sus materiales por defecto, asignar los materiales observados como overrides del componente en el Blueprint.
- `TotemBase` y las piezas usan `CollisionProfileName = "BlockAllDynamic"` y respuesta `Overlap` al canal `Wall` (`ECC_GameTraceChannel1`). `bAutoWeld = true`.
- La movilidad de todos es `Movable`.
- El decal comienza visible en el CDO; el `BeginPlay` lo oculta.

### 6.3 Timelines

Agregar cuatro componentes:

```cpp
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> PieceMovement;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> ScaleDecalDelta;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> IntensityDirectionLight;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> DeltaIntenistyBase;
```

Se conserva la errata `DeltaIntenistyBase` para que el mapeo con el Blueprint sea evidente y para evitar renombrados innecesarios.

Curvas editables:

```cpp
UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> PieceMovementCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> ScaleDecalCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> LightIntensityCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> BaseEmissionCurve;
```

Assets nuevos propuestos (mismos keys exactos capturados del Blueprint):

- `/Game/Curves/Totem/C_TotemPieceMovement`
- `/Game/Curves/Totem/C_TotemScaleDecal`
- `/Game/Curves/Totem/C_TotemLightIntensity`
- `/Game/Curves/Totem/C_TotemBaseEmission`

| Asset | Duración del timeline | Keys exactos |
|---|---:|---|
| `C_TotemPieceMovement` | 2.0 s | `(0,0)` default; `(1.0,1.0)` default |
| `C_TotemScaleDecal` | 3.0 s | `(0,0)` Cubic/Break, Arrive=1.277347, Leave=0.199170; `(1.849760,0.473233)` Cubic/Break, Arrive=0.546353, Leave=0.506906; `(3.0,1.0)` default |
| `C_TotemLightIntensity` | 5.0 s | `(0,0)` default; `(1.201156,0.655224)` Cubic/Break, Arrive=0.323336, Leave=0.323336; `(2.998794,0.969617)` default |
| `C_TotemBaseEmission` | 2.0 s | `(0,0)` Cubic/Break; `(1.999098,1.001417)` Cubic/Break, Arrive=0.973059 |

Propiedades de timeline: `SetTimelineLengthMode(TL_TimelineLength)`, `SetTimelineLength(...)` con la duración de la tabla, `SetLooping(false)`, `SetPlayRate(1.0f)`. Fijar la duración **después** de `AddInterpFloat` y verificar que no fue sobrescrita.

Bindings:

- `PieceMovement`: update → `HandlePieceMovementUpdate`; finished → `HandlePieceMovementFinished` (o `MovePieceAnimEnded`).
- `ScaleDecalDelta`: update → `HandleScaleDecalUpdate`.
- `IntensityDirectionLight`: update → `HandleLightIntensityUpdate`.
- `DeltaIntenistyBase`: update → `HandleBaseEmissionUpdate`; finished → `HandleBaseEmissionFinished`.

Los handlers deben ser `UFUNCTION()` porque los delegados de timeline son dinámicos (`BindUFunction`).

Valores aplicados:

- `HandlePieceMovementUpdate(Alpha)`: `FMath::Lerp(MoveStartLocation, TargetLocation, Alpha)`; `SetWorldLocation` en el componente actual.
- `HandleScaleDecalUpdate(Delta)`: `DecalDiscover->SetWorldScale3D(FMath::Lerp(FVector(1.0f), FVector(50.0f), Delta))`.
- `HandleLightIntensityUpdate(Alpha)`: `DirectionalLight->GetLightComponent()->SetIntensity(FMath::Lerp(0.0f, 20.0f, Alpha))`.
- `HandleBaseEmissionUpdate(Alpha)`: `TottemBaseMAT->SetScalarParameterValue("EmissionIntensity", FMath::Lerp(0.0f, 3.0f, Alpha))`.

Todos con guardas de nulos.

### 6.4 Propiedades migradas

```cpp
UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "LL Totem")
TObjectPtr<ADirectionalLight> DirectionalLight;

UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "LL Totem")
TObjectPtr<ADecalActor> EndDecalEffect;

UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Totem")
float DelayShowPieces = 3.0f;

UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "LL Totem|UI")
TSubclassOf<UUserWidget> DiscoverTotemWidgetClass;

UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "LL Totem|Audio")
TObjectPtr<USoundBase> LevelCompletedSound;

UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "LL Totem|Camera")
TSubclassOf<UCameraShakeBase> LevelCompletedCameraShake;

UPROPERTY(Transient, BlueprintReadOnly, Category = "LL Totem")
TObjectPtr<UMaterialInstanceDynamic> TottemBaseMAT;
```

- `DirectionalLight`, `EndDecalEffect` y `DelayShowPieces` mantienen nombre y tipo para que las instancias de nivel sigan resolviendo sus valores.
- `DiscoverTotemWidgetClass` se asigna en los defaults de `BP_Totem` a `/Game/UIX/PlayerHUDs/WBP_TotemDiscovered`.
- `LevelCompletedSound` y `LevelCompletedCameraShake` se asignan en el constructor con `ConstructorHelpers` a los assets existentes:
  - `LevelCompletedSound = /Game/Audio/SFX/OrbLightUp/OrbZoneLightUp_1`.
  - `LevelCompletedCameraShake = /Game/Blueprints/FX/TotemCompleted_ShakeCam`.
  - Las llamadas siguen guardadas por si un diseñador limpia el default.
- `TottemBaseMAT` se crea en `OnConstruction`; no se serializa.

### 6.5 `TotemPiecePaths`: excepción deliberada

`TotemPiecePaths` se queda como variable de Blueprint (`TArray<BP_TotemPieceTrail_C*>`, `EditInstanceOnly`). Razón:

- C++ no puede declarar `TArray<BP_TotemPieceTrail_C*>` sin una dependencia dura a una clase Blueprint.
- Declararla como `TArray<AActor*>` cambiaría el tipo serializado de la propiedad y podría perder las referencias ya guardadas en los mapas.
- Reparentar `BP_TotemPieceTrail` a una base C++ queda fuera de alcance.

C++ la lee por reflexión:

- `GetClass()->FindPropertyByName("TotemPiecePaths")`.
- `FArrayProperty` + `FScriptArrayHelper`.
- Cada elemento se obtiene como `UObject*`/`AActor*` con `FObjectPropertyBase`.
- Si la propiedad no existe (por ejemplo, se borró por error), se registra un warning y se devuelve un array vacío; no debe crashear.

La variable se mantiene en `BP_Totem`, pero no contiene lógica.

### 6.6 Estado interno C++

```cpp
UPROPERTY(Transient)
TArray<TObjectPtr<UStaticMeshComponent>> PieceMoveQueue;

UPROPERTY(Transient)
TArray<FVector> PieceTargetLocations;

int32 MoveQueueIndex = 0;

FVector MoveStartLocation = FVector::ZeroVector;

bool bBeaconCompletedHandled = false;

FTimerHandle ShowPiecesTimerHandle;
FTimerHandle BeaconDelayTimerHandle;
FTimerHandle RestoreVisibilityTimerHandle;
```

- `PieceMoveQueue` y `PieceTargetLocations` están alineados por índice.
- Si la cola está inactiva (`MoveQueueIndex >= PieceMoveQueue.Num()`), se vacía y `MoveQueueIndex = 0` al comenzar un nuevo `MovePieceAnim`. Si la cola está a mitad de animación, las piezas nuevas se agregan al final para no cortar la pieza actual.
- `MoveStartLocation` se recalcula para cada pieza al comenzar su animación.
- Se elimina `PiecesToDeliver` (muerto).
- Se eliminan las variables de Blueprint `Pieces to Move Info`, `PieceToMove`, `InMovingPIece`, `OriginalPos`.

### 6.7 Funciones

Públicas/protegidas:

```cpp
virtual void OnConstruction(const FTransform& Transform) override;
virtual void BeginPlay() override;

UFUNCTION(BlueprintCallable)
void TotemDiscoveredEvent(); // deja de ser BlueprintImplementableEvent

UFUNCTION(BlueprintCallable)
void MovePieceAnim(const TMap<TottemPieceType, FVector>& PiecesToMoveInfo); // deja de ser BlueprintImplementableEvent

UFUNCTION(BlueprintCallable)
void MovePieceAnimEnded();

UFUNCTION(BlueprintCallable)
void ShowTotemPiecePaths();

UFUNCTION(BlueprintCallable)
void StartMovingPiecesAnim();

UFUNCTION(BlueprintCallable)
void SpawnDecal();
```

Privadas:

```cpp
UStaticMeshComponent* GetTotemPieceComponent(TottemPieceType Type) const;
void HideTotemPieces();
void ActivateFragmentsAndSpawnBeasts();

void HandlePieceMovementUpdate(float Alpha);
void HandlePieceMovementFinished();
void HandleScaleDecalUpdate(float Delta);
void HandleLightIntensityUpdate(float Alpha);
void HandleBaseEmissionUpdate(float Alpha);
void HandleBaseEmissionFinished();

void FinishBeaconDelay();
void ConfigureTimelines();
void BindTimelines();
```

Reflexión:

```cpp
static bool InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value);
TArray<AActor*> GetTotemPiecePathsFromBlueprint() const;
```

`InvokeActorBoolFunction`:

- `UFunction* Function = Target->FindFunction(FunctionName)`.
- Acepta solo funciones con un parámetro bool (sin valor de retorno).
- Inicializa el buffer de parámetros con `Function->ParmsSize`, asigna el bool vía `FBoolProperty`, ejecuta `ProcessEvent` y limpia.
- Devuelve `false` si la función no existe o no tiene la firma esperada.

Uso:

- `BP_Totem_Fragment`: `Activate(true)`.
- `BP_TotemPieceTrail`: `ShowPath(true)`.

### 6.8 `OnConstruction`

- `Super::OnConstruction(Transform)`.
- Si `TotemBase` y su material 0 son válidos:
  - `TottemBaseMAT = UMaterialInstanceDynamic::Create(TotemBase->GetMaterial(0), this)`.
  - `TotemBase->SetMaterial(0, TottemBaseMAT)`.
- No crear `DrawDebugLine` ni otra lógica de debug.
- No tocar el estado de gameplay.

### 6.9 `BeginPlay`

1. `Super::BeginPlay()` (código actual).
2. `BindTimelines()`: `AddInterpFloat` + `SetTimelineFinishedFunc`.
3. `ConfigureTimelines()`: longitudes, looping, play rate. Va después de `AddInterpFloat` para que la longitud fijada no sea sobrescrita por la curva.
4. `HideTotemPieces()`.
5. `DecalDiscover->SetVisibility(false, false)`.
6. Si `DirectionalLight` y su light component: `SetIntensity(0)`.
7. Si `TottemBaseMAT`: `SetScalarParameterValue("EmissionIntensity", 0)`.

Las guardas evitan crashes si el Blueprint no tiene asignado algún asset/instancia.

### 6.10 `TotemDiscoveredEvent`

- Si `TottemBaseMAT`: `DeltaIntenistyBase->Play()`.
- Si el timeline no está bindeado o la curva falta: log de error, no crash.
- El resto del flujo ocurre en `HandleBaseEmissionFinished`:
  1. Crear widget si `DiscoverTotemWidgetClass` es válido; `CreateWidget<UUserWidget>(GetWorld(), DiscoverTotemWidgetClass, PlayerController)`; `AddToViewport()`; guardar en `DiscoverTotemWidget`.
  2. `ShowTotemPiecePaths()` inmediatamente.
  3. Timer `ShowPiecesTimerHandle` con duración `DelayShowPieces` → `ActivateFragmentsAndSpawnBeasts()`.
- Si el widget no se puede crear, se registra warning y se continúa con paths y timer.

`ActivateFragmentsAndSpawnBeasts`:

- Para cada `FTottemPieceState` con `!Delivered`:
  - Si `TotemPice` es válido y `InvokeActorBoolFunction(TotemPice, "Activate", true)` devuelve `true`:
    - Obtener GameMode (`UGameplayStatics::GetGameMode`), cast a `ALL_GameModeBase`.
    - Si es válido, `SpawnBeast()`.
- Refleja el orden y la condición del Blueprint: el beast solo se spawnea si el fragmento pudo activarse.

### 6.11 `Interact_Implementation`

- Mantener el cuerpo actual.
- Al final, después del broadcast/timer, si `discovered`: `ShowTotemPiecePaths()`.
- No duplicar la llamada dentro del branch de descubrimiento.

### 6.12 `MovePieceAnim`

- Mantener la firma `const TMap<TottemPieceType,FVector>&`.
- Si la cola está inactiva (`MoveQueueIndex >= PieceMoveQueue.Num()`): vaciar `PieceMoveQueue`, `PieceTargetLocations` y `MoveQueueIndex = 0`.
- Iterar tipos en orden A→E (como el `ForEachElementInEnum` del Blueprint):
  - Si el mapa contiene el tipo:
    - Obtener el componente con `GetTotemPieceComponent(Type)`.
    - Si es válido: agregar a `PieceMoveQueue` y `PieceTargetLocations.Add(Component->GetComponentLocation())`.
- Si no se agregó ninguna pieza nueva:
  - Si la cola está inactiva: llamar `TotemCompletion()` y retornar (evita animar una cola vieja o colgar la interacción).
  - Si el timeline está reproduciéndose: retornar y dejar que la animación actual termine; su finished volverá a evaluar la cola.
- Si el timeline ya está reproduciéndose, no reiniciarlo: las piezas nuevas quedan encoladas y se animarán al terminar la actual.
- Si no está reproduciéndose, llamar `StartMovingPiecesAnim()`.

### 6.13 `StartMovingPiecesAnim`

- Si `MoveQueueIndex` fuera de rango: log warning, llamar `TotemCompletion()` y retornar.
- `PieceMoveQueue[MoveQueueIndex]->SetVisibility(true, true)`.
- Si `Player` es válido: `MoveStartLocation = Player->GetActorLocation() + FVector(0,0,100)`.
- `PieceMovement->PlayFromStart()`.
- El target de la animación es `PieceTargetLocations[MoveQueueIndex]`.

### 6.14 Update y Finished de movimiento

- `HandlePieceMovementUpdate(Alpha)`: `SetWorldLocation` en `PieceMoveQueue[MoveQueueIndex]` usando `FMath::Lerp(MoveStartLocation, PieceTargetLocations[MoveQueueIndex], Alpha)`.
- `HandlePieceMovementFinished()` / `MovePieceAnimEnded()`:
  - `++MoveQueueIndex`.
  - Si `MoveQueueIndex >= PieceMoveQueue.Num()`: `TotemCompletion()`.
  - Si no: `StartMovingPiecesAnim()`.
- Este diseño corrige el bug de múltiples piezas: cada índice usa su propio componente y target.

### 6.15 `ShowTotemPiecePaths`

- Obtener paths con `GetTotemPiecePathsFromBlueprint()`.
- Para `i` en paths:
  - Si `TotemPieces.IsValidIndex(i) && TotemPieces[i].Delivered`: continuar.
  - Si no: `InvokeActorBoolFunction(Paths[i], "ShowPath", true)`.
- No ocultar paths de piezas entregadas (igual que el Blueprint).

### 6.16 `BeaconCompleted_Implementation`

- Al inicio: si `bBeaconCompletedHandled`, retornar; `bBeaconCompletedHandled = true`.
- Ejecutar el cuerpo nativo actual: `LogOnScreen`, `GameManager->LevelCompleted(InLevel)`.
- `UGameplayStatics::PlaySound2D(this, LevelCompletedSound)` si `LevelCompletedSound`.
- Timer `BeaconDelayTimerHandle` de 0.8 s → `FinishBeaconDelay()`.

`FinishBeaconDelay()`:

- Cast a `ALL_GameModeBase`; si válido, `LevelCompleted()`.
- `DecalDiscover->SetVisibility(true, false)`.
- `ScaleDecalDelta->PlayFromStart()`.
- Si `LevelCompletedCameraShake`: `UGameplayStatics::PlayWorldCameraShake(this, LevelCompletedCameraShake, GetActorLocation(), 0.0f, 1000.0f, 1.0f, false)`.
- `IntensityDirectionLight->Play()` si `DirectionalLight` es válido.
- No `GetActorOfClass(PostProcessVolume)`.
- No prints de debug.

### 6.17 `SpawnDecal`

- Si `EndDecalEffect != nullptr`, retornar (el Blueprint no hace nada en ese caso).
- Spawnear `ADecalActor` en `GetActorTransform()`.
- Asignar a `EndDecalEffect`.
- Llamar `GetDecal()->SetDecalMaterial(nullptr)` (no-op conservado).

### 6.18 `RestoreDiscoveredState`

Sin cambios de firma. Sigue llamando `TotemDiscoveredEvent()` y mostrando el HUD. La diferencia es que ahora el evento es nativo.

Además programa un refresh diferido con `SetTimerForNextTick` (`RestoreVisibilityTimerHandle`) porque el GameMode llama a `RestoreDiscoveredState()` antes de marcar `Delivered` en `TotemPieces`:

- Al ejecutarse, recorrer `TotemPieces`.
- Para cada estado con `Delivered == true`, obtener su componente `TotemPieceA_*` con `GetTotemPieceComponent` y llamar `SetVisibility(true, true)`.
- No tocar `TotemPice` ni `TotemPiecePlaced`; `RestoreLevelProgress` ya los oculta.
- Usar un weak lambda o `TWeakObjectPtr` para tolerar que el totem se destruya antes del tick.

## 7. Cambios de comportamiento deliberados

### 7.1 Eliminación de `PiecesToDeliver`

Estado nunca escrito en el Blueprint. Se elimina y se llama `TotemCompletion()` directamente al terminar la cola. Comportamiento observable idéntico.

### 7.2 Cola de movimiento por entrega

`PieceMoveQueue` se vacía solo cuando la cola está inactiva (`MoveQueueIndex >= PieceMoveQueue.Num()`); si una entrega llega a mitad de animación, sus piezas se agregan al final y no se reinicia el timeline. El Blueprint acumulaba `PieceToMove` y usaba un índice global; el nuevo diseño es más robusto para entregas repetidas y para entregas sin piezas nuevas.

### 7.3 Fix de múltiples piezas

Cada pieza usa su propio componente y su propio target. El Blueprint movía todas las piezas al último componente/target cacheado.

### 7.4 Duraciones explícitas de timeline

Se fijan longitudes después de `AddInterpFloat`; verificar que `PieceMovement` dure 2 s y `IntensityDirectionLight` 5 s. Sin esto, el final de la animación y el encendido de luz ocurrirían antes.

### 7.5 Guardas de nulos

Se agregan guardas para `DirectionalLight`, `TottemBaseMAT`, curvas, widget, trail paths, `Player`, `GameMode` y `LLPlayerController` donde el Blueprint podía tolerar `None` o donde el C++ actual podía crashear. No cambia el comportamiento cuando los assets están configurados.

### 7.6 Eliminación de debug

Se eliminan `InputKey M`, `PostProcessVolume`, flare/emitter, `BeaconCompleted_Debug`, prints en pantalla y `DrawDebugLine`. Se conservan logs de gameplay existentes (`LogOnScreen("Beacon completed")`, `UE_LOG` actuales).

### 7.7 `SpawnBeast` por pieza

Se preserva la llamada actual: `SpawnBeast()` una vez por cada pieza no entregada, solo si su fragmento se activa. No se “arregla” a una sola llamada porque eso cambiaría el diseño actual; cualquier cambio de ese comportamiento debe ser una petición aparte.

### 7.8 Visibilidad de piezas entregadas tras cargar partida

Se corrige el comportamiento actual: `BeginPlay` oculta los componentes `TotemPieceA_*` antes de que `RestoreLevelProgress` marque `Delivered`, por lo que las piezas ya entregadas desaparecían del totem al cargar. El refresh diferido de §6.18 las vuelve a mostrar. Aprobado por el usuario; es el único fix fuera de la migración estricta además del bug de múltiples piezas.

## 8. Preservación de datos de instancia y plan de limpieza

### 8.1 Mapas que referencian `BP_Totem`

Lista obtenida del Asset Registry:

- `/Game/Maps/DialogueSystem/DialogueTest_Level`
- `/Game/Maps/SandBox/SandBox_4`
- `/Game/Maps/SandBox/SandBox_6`
- `/Game/Maps/SandBox/SandBox_6B`
- `/Game/Maps/SandBox/SandBox_7`
- `/Game/Maps/SandBox/Untitled`
- `/Game/Maps/TestLevels/TestLevel_03`
- `/Game/Maps/TestLevels/TestLevel_4`
- `/Game/Maps/Tottem_B_Map`
- `/Game/Maps/Tottem_C_Map`
- `/Game/Maps/Tutorials/SandBox_8_Anim`
- `/Game/Maps/Tutorials/Tutorial_C_01_PreGolemBase`

Antes de tocar código/BP: guardar `BP_Totem` (está dirty) y respaldar estos mapas con git. Después de la migración, abrir cada mapa y verificar las instancias.

### 8.2 Estrategia de serialización

- Las propiedades que se migran a C++ conservan **nombre y tipo** exactos: `DirectionalLight`, `EndDecalEffect`, `DelayShowPieces`.
- Los datos serializados de las instancias se guardan por nombre de propiedad; al existir la propiedad nativa con el mismo nombre/tipo, deben volver a enlazar.
- `TotemPiecePaths` permanece como variable de Blueprint, por lo que su tipo serializado no cambia.
- Las variables eliminadas no tienen datos de instancia relevantes (`PiecesToDeliver`, `PieceToMove`, `InMovingPIece`, `OriginalPos`, `Pieces to Move Info`, `EndDecal`, `PostProcess`, `TottemBaseMAT`).
- Los componentes nativos usan los mismos nombres que los nodos SCS (`TotemBase`, `TottemLocation`, `PiecesA`, `TotemPieceA_A..E`, `DecalDiscover`), preservando overrides de instancia por nombre de componente.

### 8.3 Limpieza del Blueprint

Después de compilar el C++ y reiniciar el editor:

1. Abrir `BP_Totem`. Es posible que el Blueprint muestre errores de compilación por nombres duplicados: los nodos SCS, variables y timelines del Blueprint usan los mismos nombres que las propiedades/componentes nativos recién añadidos. No recompilar todavía.
2. **Primero borrar los duplicados que causan el conflicto de nombres** (los datos de arte ya están capturados en §6.2):
   - Nodos SCS: `TotemBase`, `TottemLocation`, `PiecesA`, `TotemPieceA_A..E`, `DecalDiscover`. Conservar `RootComp` y `CapsuleColider` heredados.
   - Variables: `DirectionalLight`, `EndDecalEffect`, `TottemBaseMAT`, `DelayShowPieces`, `PiecesToDeliver`, `Pieces to Move Info`, `PieceToMove`, `InMovingPIece`, `OriginalPos`, `EndDecal`, `PostProcess`.
   - **Conservar `TotemPiecePaths`** (excepción de §6.5).
   - Timelines y sus templates/curvas embebidas (`PieceMovement`, `ScaleDecalDelta`, `IntensityDirectionLight`, `DeltaIntenistyBase`, `CurveFloat_0..3`), porque sus nombres también chocan con los componentes nativos.
3. Configurar los defaults de los componentes heredados con la tabla de §6.2 (mallas, materiales, transforms, decal, colisión).
4. Borrar del EventGraph:
   - `BeginPlay`, `Interact`, `MovePieceAnim`, `TotemDiscoveredEvent`, `BeaconCompleted`, `InputKey M`, `SpawnDecal`, `ShowTotemPiecePaths`, `StartMovingPiecesAnim`, `HideTotemPieces`, `GetTotemPieceByType`, `BeaconCompleted_Debug`.
   - Nodos de debug/prints y ramas muertas.
5. Borrar los nodos del UserConstructionScript (la creación del MID pasa a `OnConstruction`).
6. Compilar y guardar `BP_Totem`.
7. Verificar que no queden nodos huérfanos ni errores de compilación.

`BP_Totem` queda como subclase de configuración/arte con `TotemPiecePaths` como único dato propio.

Si el editor no permite borrar un nodo SCS/variable/timeline por el estado de compilación, hacerlo en el orden anterior igualmente desde el panel de Components/My Blueprint; el Blueprint puede estar temporalmente inválido hasta que se borren todos los duplicados. No guardar el Blueprint en un estado intermedio.

### 8.4 Assets nuevos

- Crear las cuatro curvas de §6.3.
- Asignar en los defaults de `BP_Totem`:
  - `DiscoverTotemWidgetClass = WBP_TotemDiscovered_C`.
  - `PieceMovementCurve`, `ScaleDecalCurve`, `LightIntensityCurve`, `BaseEmissionCurve` a los assets nuevos.
  - `LevelCompletedSound = /Game/Audio/SFX/OrbLightUp/OrbZoneLightUp_1` y `LevelCompletedCameraShake = /Game/Blueprints/FX/TotemCompleted_ShakeCam` (ambos existen; se asignan en C++).
- Verificar que el material del decal y las mallas siguen asignados tras borrar SCS.

## 9. Verificación

### 9.1 Build

- Compilar el editor (`UnrealBuildTool.exe Development Win64 -Project="F:\ParallelsGames\LittleLights 5.0\LittleLights.uproject" -TargetType=Editor -Progress`).
- Reiniciar el editor por cambios de UPROPERTY/componentes (no confiar en Live Coding).
- Verificar que `BP_Totem` compile sin errores y que `ALL_Tottem` no tenga warnings nuevos.

### 9.2 Verificación visual/editor

- Jerarquía de componentes heredados idéntica a la original.
- Mallas, materiales y transforms correctos.
- `DecalDiscover` con material, tamaño y rotación correctos.
- Timelines con duración correcta: 2/3/5/2 s.
- Curvas con los keys/tangentes exactos.

### 9.3 Verificación de mapas

- Abrir los 12 mapas de §8.1.
- Para cada instancia de `BP_Totem`, comprobar:
  - `DirectionalLight` no es `None` donde lo era.
  - `TotemPiecePaths` conserva cantidad y referencias.
  - `DelayShowPieces` conserva override si lo había.
  - `EndDecalEffect` conserva valor si lo había.
- Re-guardar solo tras verificar. Si un mapa no tiene overrides, no es necesario re-guardarlo.

### 9.4 Pruebas en PIE

1. **Primer descubrimiento:** acercarse/interactuar. Emission del base 0→3 en 2 s; decal oculto; a los 2 s aparece `WBP_TotemDiscovered`; paths visibles de inmediato; a los `DelayShowPieces` (3 s) se activan fragmentos y se spawnea beast por pieza no entregada.
2. **Entrega de una pieza:** la pieza se oculta al inicio; al entregar aparece en `Player + (0,0,100)` y llega a su posición en 1 s, manteniéndose hasta los 2 s; HUD y save actualizados; no completa si faltan piezas.
3. **Entrega de varias piezas a la vez:** cada pieza se mueve a su propio target, en orden A→E, sin amontonarse en el último target. Al terminar la última, se evalúa `TotemCompletion`.
4. **Completar todas:** `BeaconCompleted` corre una sola vez: `GameManager::LevelCompleted(InLevel)`, sonido si está asignado, a los 0.8 s `GameMode::LevelCompleted()`, decal visible y escala 1→50 en 3 s, shake si está asignado, luz 0→~19.39 en 5 s. No hay `PostProcessVolume`.
5. **Save/load con progreso:** `discovered` y `Delivered` persisten; al restaurar se re-ejecuta la presentación de descubrimiento; tras el siguiente tick, los componentes `TotemPieceA_*` de piezas entregadas se ven; sus fragmentos `TotemPice` y los `TotemPiecePlaced` quedan ocultos; las no entregadas siguen ocultas en el totem.
6. **Interactuar sin piezas nuevas:** no se rompe la cola ni se anima una pieza vieja; se llama `TotemCompletion` de forma segura.
7. **Assets opcionales ausentes:** sin `DirectionalLight`, sin curvas, sin widget, sin trails, sin GameMode: no crash; logs claros.
8. **Reflexión:** `Activate(true)` llega a `BP_Totem_Fragment`; `ShowPath(true)` llega a `BP_TotemPieceTrail`; no se modifican esos Blueprints.

### 9.5 Verificación estática

- `rg` sobre `Content` y `Source`: no debe quedar lógica de totem en el Blueprint salvo `TotemPiecePaths`.
- `BP_Totem` no debe tener timelines ni curvas embebidas.
- No deben quedar referencias a variables eliminadas en otros assets.

## 10. Riesgos y mitigaciones

| Riesgo | Mitigación |
|---|---|
| Pérdida de datos de instancia al mover propiedades | Mismos nombres/tipos; `TotemPiecePaths` se queda en BP; verificar los 12 mapas antes de re-guardar |
| Conflicto de nombres entre componentes nativos y nodos SCS | Compilar C++, reiniciar editor, borrar SCS duplicados y configurar defaults heredados en una sola pasada |
| Duración de timeline sobrescrita por `AddInterpFloat` | Fijar longitud después del binding y verificar en PIE |
| Reflexión falla por firma distinta | Helper estricto de un bool; logs si no encuentra la función; probar ambos hooks |
| Doble ejecución C++ + BP durante la transición | Borrar los eventos/variables del BP en la misma pasada; probar que no queden nodos |
| `SpawnBeast` por pieza cambia si se “simplifica” | Preservar el comportamiento observado; documentado como no-objetivo |
| Widget duplicado en `RestoreDiscoveredState` | Comportamiento actual; no se cambia en esta migración |
| `LLPlayerController` nulo en `SendLevelCompleted` | Añadir guarda defensiva si no existe; no cambia el flujo normal |
| Pérdida de materiales al borrar SCS | Asignar mallas/materiales observados en defaults; validar visualmente |

## 11. Llamadas del diseñador (para revisar)

- Mantener la errata `DeltaIntenistyBase` en el componente/timeline para trazabilidad.
- Mantener `TotemPiecePaths` como variable de Blueprint; es la única excepción a “todo a C++”.
- Eliminar `PiecesToDeliver` y simplificar el branch final; es estado muerto comprobado.
- Vaciar la cola de movimiento y resetear el índice solo cuando la cola está inactiva; agregar al final si llega una entrega a mitad de animación.
- Corregir el target por pieza (bug de múltiples piezas).
- Fijar longitudes de timeline explícitamente después de `AddInterpFloat`.
- Mantener `SpawnDecal` como `BlueprintCallable`, aunque hoy no se invoque.
- Conservar `LevelCompletedSound` y `LevelCompletedCameraShake` con los assets actuales (`OrbZoneLightUp_1`, `TotemCompleted_ShakeCam`), editables en defaults.
- Restaurar visibilidad de piezas entregadas tras cargar partida (§7.8); aprobado por el usuario.
- Eliminar prints/draw debug, `InputKey M`, `PostProcessVolume`, flare/emitter y `BeaconCompleted_Debug`.

## 12. Fuera de alcance

- Reparentar `BP_TotemPieceTrail` a una clase C++.
- Convertir `BP_Totem_Fragment` o `BP_TotemPieceTrail` a C++.
- Cambiar el número de beasts spawneados por descubrimiento.
- Cambiar el sistema de guardado o el HUD.
- Reemplazar `Tottem` por `Totem` en nombres existentes.
- Limpiar código legacy ajeno al totem.

## 13. Apéndice: inventario de Blueprint

### Variables (12)

| Variable | Tipo | Flags / default | Destino |
|---|---|---|---|
| `DirectionalLight` | `ADirectionalLight*` | EditInstanceOnly, None | C++ |
| `EndDecalEffect` | `ADecalActor*` | EditInstanceOnly, None | C++ |
| `TottemBaseMAT` | `UMaterialInstanceDynamic*` | EditDefaultsOnly, None | C++ transient |
| `EndDecal` | `FMovieSceneBindingProxy` | muerto | eliminar |
| `PostProcess` | `UPostProcessComponent*` | muerto | eliminar |
| `PiecesToDeliver` | `int32` | 0, nunca escrito | eliminar |
| `Pieces to Move Info` | `TMap<TottemPieceType,FVector>` | intermedio | eliminar |
| `TotemPiecePaths` | `TArray<BP_TotemPieceTrail_C*>` | EditInstanceOnly | conservar en BP |
| `DelayShowPieces` | `float` | EditAnywhere, 3.0 | C++ |
| `PieceToMove` | `TArray<UStaticMeshComponent*>` | acumulador | C++ queue |
| `InMovingPIece` | `int32` | índice | C++ |
| `OriginalPos` | `FVector` | inicio de animación | C++ |

### Eventos / funciones / custom events

- `Event BeginPlay` → C++.
- `Event Interact` → C++ (llamada final a paths).
- `Event Move Piece Anim` → C++ nativo.
- `Event Totem Discovered Event` → C++ nativo.
- `Event Beacon Completed` → C++ nativo.
- `HideTotemPieces` → C++.
- `GetTotemPieceByType` → helper C++.
- `ShowTotemPiecePaths` → C++.
- `StartMovingPiecesAnim` → C++.
- `MovePieceAnimEnded` → C++.
- `SpawnDecal` → C++ `BlueprintCallable`.
- `BeaconCompleted_Debug` → eliminar.
- `InputKey M` → eliminar.
- `ReceiveActorBeginOverlap`, `ReceiveTick` vacíos → eliminar/ignorar.

### Timelines y curvas

- Cuatro `UTimelineComponent` nativos + cuatro `UCurveFloat` assets.
- Borrar timelines, templates y `CurveFloat_0..3` embebidos del Blueprint tras migrar.

### Blueprints no modificados

- `/Game/Blueprints/Tottems/BP_Totem_Fragment` (función `Activate(bool)`).
- `/Game/Blueprints/Tottems/BP_TotemPieceTrail` (función `ShowPath(bool bShowPath)`).
- `/Game/UIX/PlayerHUDs/WBP_TotemDiscovered`.

---

**Aprobado por el usuario el 2026-10-29.** Plan de implementación: `docs/superpowers/plans/2026-10-29-bp-totem-cpp.md`.
