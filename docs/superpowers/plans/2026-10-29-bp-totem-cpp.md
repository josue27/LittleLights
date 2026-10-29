# Migración de `BP_Totem` a C++ — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mover toda la lógica de gameplay, timelines y variables de `BP_Totem` a `ALL_Tottem`, dejando el Blueprint como subclase de arte/configuración con `TotemPiecePaths` como único dato propio.

**Architecture:** Se añaden componentes nativos con los mismos nombres que los nodos SCS, cuatro `UTimelineComponent` con curvas `UCurveFloat` editables, y propiedades migradas con nombre/tipo idénticos para conservar la serialización de las instancias. La lógica de Blueprint se reimplementa en `LL_Tottem.cpp`; las llamadas a `BP_Totem_Fragment::Activate(bool)` y `BP_TotemPieceTrail::ShowPath(bool)` usan reflexión (`FindFunction` + `ProcessEvent`).

**Tech Stack:** Unreal Engine 5.4, C++20, módulo `LittleLights`, Enhanced Input no aplica, UMG, `UTimelineComponent`, `UCurveFloat`.

**Spec:** [docs/superpowers/specs/2026-10-29-bp-totem-cpp-design.md](../specs/2026-10-29-bp-totem-cpp-design.md)

## Global Constraints

- Unreal Engine 5.4, C++20, módulo único `LittleLights`; no añadir dependencias a `LittleLights.Build.cs`.
- Mantener nombres y tipos exactos de §6.1–§6.5 del spec; la serialización de instancias depende de ellos.
- `TotemPiecePaths` se queda como variable de Blueprint; C++ la lee por reflexión.
- No modificar `BP_Totem_Fragment`, `BP_TotemPieceTrail`, `WBP_TotemDiscovered`, `ALL_GameModeBase`, `APlayerCharacter`, HUD ni guardado.
- No añadir dependencias duras de C++ hacia clases Blueprint.
- Duraciones de timeline: `PieceMovement` 2.0 s, `ScaleDecalDelta` 3.0 s, `IntensityDirectionLight` 5.0 s, `DeltaIntenistyBase` 2.0 s. Fijarlas después de `AddInterpFloat`.
- Valores: emisión base 0→3, escala decal 1→50, intensidad luz 0→20, delays 2 s (descubrimiento), `DelayShowPieces` (default 3.0 s), 0.8 s (beacon).
- El proyecto no tiene infraestructura de tests automatizados; cada tarea se verifica con compilación UBT y, cuando el editor puede abrirse, PIE.
- Compilar con el editor cerrado:
  `"E:\Epic\UE_5.4\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" Development Win64 -Project="F:\ParallelsGames\LittleLights 5.0\LittleLights.uproject" -TargetType=Editor -Progress`
- Commits solo de los archivos indicados; no incluir `batchBuld.bat` ni otros cambios preexistentes.

## Review Focus

1. **Cargar partida a mitad de nivel con piezas entregadas:** los componentes `TotemPieceA_*` entregados deben verse en el totem tras el siguiente tick, no quedar ocultos por `BeginPlay`. Prueba en Task 9, escenario 6.
2. **Entregar varias piezas en una interacción:** cada pieza debe volar a su propio componente/target, sin amontonarse en el último. Prueba en Task 9, escenario 3.
3. **Entregar una pieza mientras otra está animándose:** la nueva debe encolarse sin reiniciar la animación actual. Prueba en Task 9, escenario 4.
4. **Assets opcionales ausentes (luz, curvas, widget, trails):** la interacción no debe crashear; solo logs. Prueba en Task 9, escenario 8.
5. **Interactuar sin piezas nuevas:** no debe animarse una pieza vieja ni romperse la cola. Prueba en Task 9, escenario 7.

---

### Task 1: Componentes nativos, timelines y propiedades base

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`
- Modify: `docs/superpowers/specs/2026-10-29-bp-totem-cpp-design.md` (estado aprobado)
- Test: compilación UBT

**Interfaces:**
- Consumes: `SceneComponent` y `CapsuleCollider` existentes.
- Produces: componentes `TotemBase`, `TottemLocation`, `PiecesA`, `TotemPieceA_A..E`, `DecalDiscover`; timelines `PieceMovement`, `ScaleDecalDelta`, `IntensityDirectionLight`, `DeltaIntenistyBase`; curvas `PieceMovementCurve`, `ScaleDecalCurve`, `LightIntensityCurve`, `BaseEmissionCurve`; propiedades `DirectionalLight`, `EndDecalEffect`, `DelayShowPieces`, `DiscoverTotemWidgetClass`, `LevelCompletedSound`, `LevelCompletedCameraShake`, `TottemBaseMAT`; estado `PieceMoveQueue`, `PieceTargetLocations`, `MoveQueueIndex`, `MoveStartLocation`, `bBeaconCompletedHandled`, `ShowPiecesTimerHandle`, `BeaconDelayTimerHandle`, `RestoreVisibilityTimerHandle`, `bBaseEmissionTimelineBound`.

- [ ] **Step 1: Preparar rama y editor**

Guardar `BP_Totem` y los mapas abiertos en el editor, cerrar el editor, y cambiar a la rama ya creada para el plan:

```powershell
git checkout feature/bp-totem-to-cpp
```

- [ ] **Step 2: Añadir forward declarations e includes al header**

En `LL_Tottem.h`, antes de `UCLASS()`:

```cpp
class UStaticMeshComponent;
class UArrowComponent;
class UDecalComponent;
class UTimelineComponent;
class UCurveFloat;
class UMaterialInstanceDynamic;
class UUserWidget;
class USoundBase;
class UCameraShakeBase;
class ADirectionalLight;
class ADecalActor;
```

- [ ] **Step 3: Declarar componentes, timelines, curvas y propiedades**

Dentro de `ALL_Tottem`, en `public:`:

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

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> PieceMovement;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> ScaleDecalDelta;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> IntensityDirectionLight;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timelines")
TObjectPtr<UTimelineComponent> DeltaIntenistyBase;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> PieceMovementCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> ScaleDecalCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> LightIntensityCurve;

UPROPERTY(EditDefaultsOnly, Category = "Timelines")
TObjectPtr<UCurveFloat> BaseEmissionCurve;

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

En la sección `private:`:

```cpp
UPROPERTY(Transient)
TArray<TObjectPtr<UStaticMeshComponent>> PieceMoveQueue;

UPROPERTY(Transient)
TArray<FVector> PieceTargetLocations;

int32 MoveQueueIndex = 0;

FVector MoveStartLocation = FVector::ZeroVector;

bool bBeaconCompletedHandled = false;

bool bBaseEmissionTimelineBound = false;

FTimerHandle ShowPiecesTimerHandle;
FTimerHandle BeaconDelayTimerHandle;
FTimerHandle RestoreVisibilityTimerHandle;
```

- [ ] **Step 4: Crear subobjetos en el constructor**

En `ALL_Tottem::ALL_Tottem()`, después de `CapsuleCollider`:

```cpp
TotemBase = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemBase"));
TotemBase->SetupAttachment(SceneComponent);
TotemBase->SetCollisionProfileName(TEXT("BlockAllDynamic"));
TotemBase->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
TotemBase->bAutoWeld = true;
TotemBase->SetMobility(EComponentMobility::Movable);

TottemLocation = CreateDefaultSubobject<UArrowComponent>(TEXT("TottemLocation"));
TottemLocation->SetupAttachment(SceneComponent);

PiecesA = CreateDefaultSubobject<UArrowComponent>(TEXT("PiecesA"));
PiecesA->SetupAttachment(TotemBase);
PiecesA->SetRelativeLocation(FVector(0.0f, 0.0f, 159.0f));

TotemPieceA_A = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemPieceA_A"));
TotemPieceA_A->SetupAttachment(PiecesA);
TotemPieceA_A->SetRelativeLocation(FVector(16.0f, -4.0f, 3.0f));

TotemPieceA_B = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemPieceA_B"));
TotemPieceA_B->SetupAttachment(PiecesA);
TotemPieceA_B->SetRelativeLocation(FVector(-9.0f, -1.0f, 0.0f));

TotemPieceA_C = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemPieceA_C"));
TotemPieceA_C->SetupAttachment(PiecesA);
TotemPieceA_C->SetRelativeLocation(FVector(-5.0f, 2.0f, -30.0f));

TotemPieceA_D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemPieceA_D"));
TotemPieceA_D->SetupAttachment(PiecesA);
TotemPieceA_D->SetRelativeLocation(FVector(-2.0f, 0.0f, 45.0f));

TotemPieceA_E = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemPieceA_E"));
TotemPieceA_E->SetupAttachment(PiecesA);
TotemPieceA_E->SetRelativeLocation(FVector(1.0f, 0.0f, 70.0f));

auto SetupPiece = [](UStaticMeshComponent* Piece)
{
	Piece->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Piece->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
	Piece->bAutoWeld = true;
	Piece->SetMobility(EComponentMobility::Movable);
};

SetupPiece(TotemPieceA_A);
SetupPiece(TotemPieceA_B);
SetupPiece(TotemPieceA_C);
SetupPiece(TotemPieceA_D);
SetupPiece(TotemPieceA_E);

DecalDiscover = CreateDefaultSubobject<UDecalComponent>(TEXT("DecalDiscover"));
DecalDiscover->SetupAttachment(SceneComponent);
DecalDiscover->SetRelativeLocation(FVector(0.0f, 0.0f, 36.0f));
DecalDiscover->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
DecalDiscover->DecalSize = FVector(128.0f, 256.0f, 256.0f);
DecalDiscover->bDestroyOwnerAfterFade = true;
DecalDiscover->bAutoActivate = false;
DecalDiscover->SetMobility(EComponentMobility::Movable);

PieceMovement = CreateDefaultSubobject<UTimelineComponent>(TEXT("PieceMovement"));
ScaleDecalDelta = CreateDefaultSubobject<UTimelineComponent>(TEXT("ScaleDecalDelta"));
IntensityDirectionLight = CreateDefaultSubobject<UTimelineComponent>(TEXT("IntensityDirectionLight"));
DeltaIntenistyBase = CreateDefaultSubobject<UTimelineComponent>(TEXT("DeltaIntenistyBase"));

static ConstructorHelpers::FObjectFinder<USoundBase> SoundFinder(TEXT("/Game/Audio/SFX/OrbLightUp/OrbZoneLightUp_1"));
if (SoundFinder.Succeeded())
{
	LevelCompletedSound = SoundFinder.Object;
}

static ConstructorHelpers::FClassFinder<UCameraShakeBase> ShakeFinder(TEXT("/Game/Blueprints/FX/TotemCompleted_ShakeCam"));
if (ShakeFinder.Succeeded())
{
	LevelCompletedCameraShake = ShakeFinder.Class;
}
```

- [ ] **Step 5: Añadir includes al .cpp**

```cpp
#include "Components/ArrowComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraShakeBase.h"
#include "UObject/ConstructorHelpers.h"
```

- [ ] **Step 6: Compilar con el editor cerrado**

Run: el comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0. El editor mostrará errores de nombres duplicados al reabrir `BP_Totem`; es esperado hasta Task 8. No abrir ni guardar `BP_Totem` todavía.

- [ ] **Step 7: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp docs/superpowers/specs/2026-10-29-bp-totem-cpp-design.md docs/superpowers/plans/2026-10-29-bp-totem-cpp.md
git commit -m "refactor(totem): add native components, timelines and migrated properties"
```

---

### Task 2: Reflexión, paths y `Interact`

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`

**Interfaces:**
- Consumes: `TotemPieces`, `PieceType`, `Delivered` de Task 1 y del header existente.
- Produces: `static bool InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value)`; `TArray<AActor*> GetTotemPiecePathsFromBlueprint() const`; `UFUNCTION(BlueprintCallable) void ShowTotemPiecePaths()`.

- [ ] **Step 1: Declarar funciones en el header**

En `public:`:

```cpp
UFUNCTION(BlueprintCallable)
void ShowTotemPiecePaths();
```

En `private:`:

```cpp
static bool InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value);

TArray<AActor*> GetTotemPiecePathsFromBlueprint() const;
```

- [ ] **Step 2: Implementar `InvokeActorBoolFunction`**

En `LL_Tottem.cpp`. Firma exacta:

```cpp
bool ALL_Tottem::InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value)
```

Comportamiento:
- Retornar `false` si `Target` es nulo.
- `UFunction* Function = Target->FindFunction(FunctionName)`; si es nulo, `false`.
- Localizar el primer `FBoolProperty` con `TFieldIterator<FProperty>(Function)` que sea parámetro y no `CPF_ReturnParm`; si no existe exactamente uno, `false`.
- Reservar `Function->ParmsSize` con `FMemory::Malloc`, `FMemory::Memzero`, asignar el bool con `FBoolProperty::SetPropertyValue(BoolProp->ContainerPtrToValuePtr<void>(Parms), Value)`, ejecutar `Target->ProcessEvent(Function, Parms)`, liberar con `FMemory::Free` y retornar `true`.

- [ ] **Step 3: Implementar `GetTotemPiecePathsFromBlueprint`**

- `FArrayProperty* ArrayProp = FindFProperty<FArrayProperty>(GetClass(), FName(TEXT("TotemPiecePaths")))`.
- Si es nulo o su `Inner` no es `FObjectPropertyBase`, registrar `UE_LOG(LogTemp, Warning, ...)` y retornar array vacío.
- Usar `FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(this))`.
- Para cada índice, `Cast<AActor>(ObjProp->GetObjectPropertyValue(Helper.GetRawPtr(i)))`; añadir solo si es válido.

- [ ] **Step 4: Implementar `ShowTotemPiecePaths`**

```cpp
void ALL_Tottem::ShowTotemPiecePaths()
```

- Obtener el array con `GetTotemPiecePathsFromBlueprint()`.
- Para cada índice `i`: si `TotemPieces.IsValidIndex(i) && TotemPieces[i].Delivered`, continuar; si no, llamar `InvokeActorBoolFunction(Paths[i], FName(TEXT("ShowPath")), true)`.
- No ocultar paths ya visibles.

- [ ] **Step 5: Añadir la llamada al final de `Interact_Implementation`**

Después del bloque que programa el timer de `OnInteractionEnded`:

```cpp
if (discovered)
{
	ShowTotemPiecePaths();
}
```

No duplicar la llamada dentro del branch de descubrimiento.

- [ ] **Step 6: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0.

- [ ] **Step 7: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp
git commit -m "refactor(totem): show piece paths through reflection"
```

---

### Task 3: Timelines, `BeginPlay`, descubrimiento y activación de fragmentos

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`

**Interfaces:**
- Consumes: `ShowTotemPiecePaths()` de Task 2; componentes/timelines/curvas de Task 1.
- Produces: `virtual void OnConstruction(const FTransform&) override`; `UFUNCTION(BlueprintCallable) void TotemDiscoveredEvent()`; `UStaticMeshComponent* GetTotemPieceComponent(TottemPieceType Type) const`; `void HideTotemPieces()`; `void ConfigureTimelines()`; `void BindTimelines()`; `void ActivateFragmentsAndSpawnBeasts()`; `UFUNCTION() void HandleBaseEmissionUpdate(float Alpha)`; `UFUNCTION() void HandleBaseEmissionFinished()`; `bool bBaseEmissionTimelineBound`.

- [ ] **Step 1: Cambiar `TotemDiscoveredEvent` a función nativa**

Reemplazar la declaración existente `UFUNCTION(BlueprintCallable,BlueprintImplementableEvent)` por:

```cpp
UFUNCTION(BlueprintCallable)
void TotemDiscoveredEvent();
```

- [ ] **Step 2: Declarar el resto de funciones**

En `protected:`:

```cpp
virtual void OnConstruction(const FTransform& Transform) override;
```

En `private:`:

```cpp
UStaticMeshComponent* GetTotemPieceComponent(TottemPieceType Type) const;

void HideTotemPieces();

void ConfigureTimelines();

void BindTimelines();

void ActivateFragmentsAndSpawnBeasts();

UFUNCTION()
void HandleBaseEmissionUpdate(float Alpha);

UFUNCTION()
void HandleBaseEmissionFinished();
```

- [ ] **Step 3: Implementar `GetTotemPieceComponent`**

Switch sobre `Type`:
`PieceA` → `TotemPieceA_A`, `PieceB` → `TotemPieceA_B`, `PieceC` → `TotemPieceA_C`, `PieceD` → `TotemPieceA_D`, `PieceE` → `TotemPieceA_E`; default `nullptr`.

- [ ] **Step 4: Implementar `HideTotemPieces`**

Para cada `FTottemPieceState& State : TotemPieces`: si `State.Delivered`, continuar; `UStaticMeshComponent* Piece = GetTotemPieceComponent(State.PieceType)`; si es válido, `Piece->SetVisibility(false, true)`.

- [ ] **Step 5: Implementar `OnConstruction`**

```cpp
void ALL_Tottem::OnConstruction(const FTransform& Transform)
```

- `Super::OnConstruction(Transform)`.
- Si `TotemBase` es válido y `TotemBase->GetMaterial(0)` no es nulo: `TottemBaseMAT = UMaterialInstanceDynamic::Create(TotemBase->GetMaterial(0), this)` y `TotemBase->SetMaterial(0, TottemBaseMAT)`.
- No añadir debug ni lógica de gameplay.

- [ ] **Step 6: Implementar `BindTimelines` (solo emisión base)**

- Si `BaseEmissionCurve` y `DeltaIntenistyBase` son válidos: crear `FOnTimelineFloat UpdateDelegate; UpdateDelegate.BindUFunction(this, FName(TEXT("HandleBaseEmissionUpdate")));` y `DeltaIntenistyBase->AddInterpFloat(BaseEmissionCurve, UpdateDelegate)`.
- Crear `FOnTimelineEvent FinishedDelegate; FinishedDelegate.BindUFunction(this, FName(TEXT("HandleBaseEmissionFinished")));` y `DeltaIntenistyBase->SetTimelineFinishedFunc(FinishedDelegate)`.
- Asignar `bBaseEmissionTimelineBound = true` solo si ambos pasos anteriores se ejecutaron.

- [ ] **Step 7: Implementar `ConfigureTimelines`**

Para cada timeline: `SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength)`, `SetLooping(false)`, `SetPlayRate(1.0f)`, y después `SetTimelineLength(...)` con `2.0f`, `3.0f`, `5.0f`, `2.0f` para `PieceMovement`, `ScaleDecalDelta`, `IntensityDirectionLight`, `DeltaIntenistyBase` respectivamente. Guardar cada timeline antes de usarlo.

- [ ] **Step 8: Extender `BeginPlay`**

Después de la lógica nativa existente (cache de PlayerState, bind de `OnLevelCompleted`, ocultar `TotemPiecePlaced`):

```cpp
BindTimelines();
ConfigureTimelines();
HideTotemPieces();

if (DecalDiscover)
{
	DecalDiscover->SetVisibility(false, false);
}

if (DirectionalLight && DirectionalLight->GetLightComponent())
{
	DirectionalLight->GetLightComponent()->SetIntensity(0.0f);
}

if (TottemBaseMAT)
{
	TottemBaseMAT->SetScalarParameterValue(TEXT("EmissionIntensity"), 0.0f);
}
```

- [ ] **Step 9: Implementar `HandleBaseEmissionUpdate`**

Si `TottemBaseMAT`: `SetScalarParameterValue(TEXT("EmissionIntensity"), FMath::Lerp(0.0f, 3.0f, Alpha))`.

- [ ] **Step 10: Implementar `TotemDiscoveredEvent` y `HandleBaseEmissionFinished`**

`TotemDiscoveredEvent()`:
- Si `TottemBaseMAT && bBaseEmissionTimelineBound && DeltaIntenistyBase`: `DeltaIntenistyBase->Play()`.
- Si no: `UE_LOG(LogTemp, Warning, ...)` y llamar `HandleBaseEmissionFinished()` directamente para no bloquear el descubrimiento.

`HandleBaseEmissionFinished()`:
1. Si `DiscoverTotemWidgetClass` es válido: `APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)`; si `PC`, `DiscoverTotemWidget = CreateWidget<UUserWidget>(PC, DiscoverTotemWidgetClass)`; si se creó, `AddToViewport()`. Si no se pudo, warning.
2. `ShowTotemPiecePaths()` inmediatamente.
3. `GetWorldTimerManager().SetTimer(ShowPiecesTimerHandle, this, &ALL_Tottem::ActivateFragmentsAndSpawnBeasts, DelayShowPieces, false)`.

- [ ] **Step 11: Implementar `ActivateFragmentsAndSpawnBeasts`**

Para cada `FTottemPieceState& State : TotemPieces`: si `State.Delivered`, continuar; si `State.TotemPice` es válido y `InvokeActorBoolFunction(State.TotemPice, FName(TEXT("Activate")), true)` retorna `true`: obtener `ALL_GameModeBase* GM = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld()))`; si es válido, `GM->SpawnBeast()`.

- [ ] **Step 12: Añadir includes**

```cpp
#include "Blueprint/UserWidget.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Materials/MaterialInstanceDynamic.h"
```

- [ ] **Step 13: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0.

- [ ] **Step 14: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp
git commit -m "refactor(totem): port discovery timeline and fragment activation to C++"
```

---

### Task 4: Cola de movimiento de piezas

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`

**Interfaces:**
- Consumes: `PieceMoveQueue`, `PieceTargetLocations`, `MoveQueueIndex`, `MoveStartLocation`, `GetTotemPieceComponent`; `TotemCompletion` existente; `PieceMovement`/`PieceMovementCurve`.
- Produces: `UFUNCTION(BlueprintCallable) void MovePieceAnim(const TMap<TottemPieceType, FVector>& PiecesToMoveInfo)`; `UFUNCTION(BlueprintCallable) void StartMovingPiecesAnim()`; `UFUNCTION(BlueprintCallable) void MovePieceAnimEnded()`; `UFUNCTION() void HandlePieceMovementUpdate(float Alpha)`; `UFUNCTION() void HandlePieceMovementFinished()`.

- [ ] **Step 1: Reemplazar la declaración de `MovePieceAnim`**

Cambiar `UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)` por:

```cpp
UFUNCTION(BlueprintCallable)
void MovePieceAnim(const TMap<TottemPieceType, FVector>& PiecesToMoveInfo);
```

Añadir en `public:`:

```cpp
UFUNCTION(BlueprintCallable)
void StartMovingPiecesAnim();
```

En `private:`:

```cpp
UFUNCTION()
void HandlePieceMovementUpdate(float Alpha);

UFUNCTION()
void HandlePieceMovementFinished();
```

- [ ] **Step 2: Añadir el binding de `PieceMovement` en `BindTimelines`**

Si `PieceMovementCurve` y `PieceMovement` son válidos: `HandlePieceMovementUpdate` como update y `HandlePieceMovementFinished` como finished, con `BindUFunction`.

- [ ] **Step 3: Implementar `MovePieceAnim`**

- Si `MoveQueueIndex >= PieceMoveQueue.Num()` (cola inactiva): `PieceMoveQueue.Empty()`, `PieceTargetLocations.Empty()`, `MoveQueueIndex = 0`.
- Recorrer en orden `PieceA, PieceB, PieceC, PieceD, PieceE`. Si `PiecesToMoveInfo.Contains(Type)`: obtener `UStaticMeshComponent* Piece = GetTotemPieceComponent(Type)`; si es válido, `PieceMoveQueue.Add(Piece)` y `PieceTargetLocations.Add(Piece->GetComponentLocation())`. Contar las piezas añadidas.
- Si no se añadió ninguna: si la cola está inactiva, `TotemCompletion()`; retornar en ambos casos.
- Si `PieceMovement && PieceMovement->IsPlaying()`, retornar (las piezas nuevas quedan encoladas).
- Llamar `StartMovingPiecesAnim()`.

- [ ] **Step 4: Implementar `StartMovingPiecesAnim`**

- Si `!PieceMoveQueue.IsValidIndex(MoveQueueIndex)` o `!PieceTargetLocations.IsValidIndex(MoveQueueIndex)`: warning, `TotemCompletion()`, retornar.
- `PieceMoveQueue[MoveQueueIndex]->SetVisibility(true, true)`.
- Si `Player`: `MoveStartLocation = Player->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f)`.
- Si `PieceMovement`: `PieceMovement->PlayFromStart()`.

- [ ] **Step 5: Implementar `HandlePieceMovementUpdate`**

Si los arrays e índice son válidos: `PieceMoveQueue[MoveQueueIndex]->SetWorldLocation(FMath::Lerp(MoveStartLocation, PieceTargetLocations[MoveQueueIndex], Alpha))`.

- [ ] **Step 6: Implementar `HandlePieceMovementFinished` y `MovePieceAnimEnded`**

`HandlePieceMovementFinished()` llama `MovePieceAnimEnded()`.

`MovePieceAnimEnded()`:
- `++MoveQueueIndex`.
- Si `MoveQueueIndex >= PieceMoveQueue.Num()`: `TotemCompletion()`.
- Si no: `StartMovingPiecesAnim()`.

Eliminar el `return;` y el código comentado actuales.

- [ ] **Step 7: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0.

- [ ] **Step 8: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp
git commit -m "refactor(totem): port piece movement queue to C++"
```

---

### Task 5: Secuencia de completado y `SpawnDecal`

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`

**Interfaces:**
- Consumes: `bBeaconCompletedHandled`, `BeaconDelayTimerHandle`, `LevelCompletedSound`, `LevelCompletedCameraShake`, `DecalDiscover`, `ScaleDecalDelta`, `IntensityDirectionLight`, `DirectionalLight`, `EndDecalEffect`.
- Produces: `UFUNCTION(BlueprintCallable) void SpawnDecal()`; `void FinishBeaconDelay()`; `UFUNCTION() void HandleScaleDecalUpdate(float Delta)`; `UFUNCTION() void HandleLightIntensityUpdate(float Alpha)`.

- [ ] **Step 1: Declarar funciones**

En `public:`:

```cpp
UFUNCTION(BlueprintCallable)
void SpawnDecal();
```

En `private:`:

```cpp
void FinishBeaconDelay();

UFUNCTION()
void HandleScaleDecalUpdate(float Delta);

UFUNCTION()
void HandleLightIntensityUpdate(float Alpha);
```

- [ ] **Step 2: Añadir bindings de escala y luz en `BindTimelines`**

`ScaleDecalCurve` → `ScaleDecalDelta` con `HandleScaleDecalUpdate`.
`LightIntensityCurve` → `IntensityDirectionLight` con `HandleLightIntensityUpdate`.

- [ ] **Step 3: Extender `BeaconCompleted_Implementation`**

Al inicio: `if (bBeaconCompletedHandled) return; bBeaconCompletedHandled = true;`.
Mantener `LogOnScreen` y `GameManager->LevelCompleted(InLevel)`.
Después: si `LevelCompletedSound`, `UGameplayStatics::PlaySound2D(this, LevelCompletedSound)`.
Programar `BeaconDelayTimerHandle` a 0.8 s con `&ALL_Tottem::FinishBeaconDelay`.

- [ ] **Step 4: Implementar `FinishBeaconDelay`**

- `ALL_GameModeBase* GM = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld()))`; si válido, `GM->LevelCompleted()`.
- Si `DecalDiscover`: `SetVisibility(true, false)`.
- Si `ScaleDecalDelta`: `PlayFromStart()`.
- Si `LevelCompletedCameraShake`: `UGameplayStatics::PlayWorldCameraShake(this, LevelCompletedCameraShake, GetActorLocation(), 0.0f, 1000.0f, 1.0f, false)`.
- Si `IntensityDirectionLight` y `DirectionalLight`: `IntensityDirectionLight->Play()`.
- No buscar `PostProcessVolume` ni imprimir debug.

- [ ] **Step 5: Implementar handlers de escala y luz**

`HandleScaleDecalUpdate(float Delta)`: si `DecalDiscover`, `SetWorldScale3D(FMath::Lerp(FVector(1.0f), FVector(50.0f), Delta))`.

`HandleLightIntensityUpdate(float Alpha)`: si `DirectionalLight` y `DirectionalLight->GetLightComponent()`, `SetIntensity(FMath::Lerp(0.0f, 20.0f, Alpha))`.

- [ ] **Step 6: Implementar `SpawnDecal`**

- Si `EndDecalEffect`, retornar.
- `EndDecalEffect = GetWorld()->SpawnActor<ADecalActor>(ADecalActor::StaticClass(), GetActorTransform())`.
- Si es válido y `EndDecalEffect->GetDecal()`, `GetDecal()->SetDecalMaterial(nullptr)`.

- [ ] **Step 7: Añadir includes**

```cpp
#include "Engine/DecalActor.h"
```

- [ ] **Step 8: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0.

- [ ] **Step 9: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp
git commit -m "refactor(totem): port completion sequence and decal spawn to C++"
```

---

### Task 6: Visibilidad de piezas entregadas al cargar partida

**Files:**
- Modify: `Source/LittleLights/Public/LL_Tottem.h`
- Modify: `Source/LittleLights/Private/LL_Tottem.cpp`

**Interfaces:**
- Consumes: `RestoreDiscoveredState`, `TotemPieces`, `GetTotemPieceComponent`, `RestoreVisibilityTimerHandle`.
- Produces: `void RefreshRestoredPieceVisibility()`.

- [ ] **Step 1: Declarar el helper**

En `private:`:

```cpp
void RefreshRestoredPieceVisibility();
```

- [ ] **Step 2: Programar el refresh en `RestoreDiscoveredState`**

Al final del cuerpo actual:

```cpp
RestoreVisibilityTimerHandle = GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ALL_Tottem::RefreshRestoredPieceVisibility));
```

- [ ] **Step 3: Implementar `RefreshRestoredPieceVisibility`**

Para cada `FTottemPieceState& State : TotemPieces`: si `State.Delivered`, obtener `UStaticMeshComponent* Piece = GetTotemPieceComponent(State.PieceType)`; si es válido, `Piece->SetVisibility(true, true)`.

No tocar `TotemPice` ni `TotemPiecePlaced`.

- [ ] **Step 4: Compilar**

Run: comando UBT de Global Constraints.
Expected: `Build succeeded` y exit code 0.

- [ ] **Step 5: Commit**

```powershell
git add Source/LittleLights/Public/LL_Tottem.h Source/LittleLights/Private/LL_Tottem.cpp
git commit -m "fix(totem): restore delivered piece visibility after loading a save"
```

---

### Task 7: Crear las cuatro curvas

**Files:**
- Create: `Content/Curves/Totem/C_TotemPieceMovement.uasset`
- Create: `Content/Curves/Totem/C_TotemScaleDecal.uasset`
- Create: `Content/Curves/Totem/C_TotemLightIntensity.uasset`
- Create: `Content/Curves/Totem/C_TotemBaseEmission.uasset`

**Interfaces:**
- Produces: assets asignables a `PieceMovementCurve`, `ScaleDecalCurve`, `LightIntensityCurve`, `BaseEmissionCurve`.

- [ ] **Step 1: Abrir el editor**

Abrir `LittleLights.uproject` y esperar compilación de shaders. No abrir `BP_Totem` todavía.

- [ ] **Step 2: Crear `C_TotemPieceMovement`**

En Content Browser, crear carpeta `/Game/Curves/Totem`. Crear `Curve Float` llamado `C_TotemPieceMovement`.
Keys: `(0,0)` default y `(1.0,1.0)` default. Guardar.

- [ ] **Step 3: Crear `C_TotemScaleDecal`**

Crear `Curve Float` `C_TotemScaleDecal`.
Keys:
- `(0,0)` Cubic/Break, ArriveTangent `1.277347`, LeaveTangent `0.199170`.
- `(1.849760,0.473233)` Cubic/Break, ArriveTangent `0.546353`, LeaveTangent `0.506906`.
- `(3.0,1.0)` default.
Guardar.

- [ ] **Step 4: Crear `C_TotemLightIntensity`**

Crear `Curve Float` `C_TotemLightIntensity`.
Keys:
- `(0,0)` default.
- `(1.201156,0.655224)` Cubic/Break, ArriveTangent `0.323336`, LeaveTangent `0.323336`.
- `(2.998794,0.969617)` default.
Guardar.

- [ ] **Step 5: Crear `C_TotemBaseEmission`**

Crear `Curve Float` `C_TotemBaseEmission`.
Keys:
- `(0,0)` Cubic/Break.
- `(1.999098,1.001417)` Cubic/Break, ArriveTangent `0.973059`.
Guardar.

- [ ] **Step 6: Verificar assets**

En Content Browser deben existir los cuatro assets bajo `/Game/Curves/Totem/`. Abrir cada uno y comparar keys/tangentes con los pasos anteriores.

- [ ] **Step 7: Commit**

```powershell
git add Content/Curves/Totem
git commit -m "feat(totem): add timeline curve assets"
```

---

### Task 8: Limpiar `BP_Totem` y configurar defaults

**Files:**
- Modify: `Content/Blueprints/Tottems/BP_Totem.uasset`

**Interfaces:**
- Consumes: clases C++ de Tasks 1–6; curvas de Task 7.
- Produces: `BP_Totem` sin lógica, con arte/configuración y `TotemPiecePaths`.

- [ ] **Step 1: Abrir `BP_Totem` sin compilar**

Abrir `/Game/Blueprints/Tottems/BP_Totem`. Si muestra errores por nombres duplicados, continuar sin compilar.

- [ ] **Step 2: Borrar nodos SCS duplicados**

En Components, borrar `TotemBase`, `TottemLocation`, `PiecesA`, `TotemPieceA_A..E`, `DecalDiscover`. Conservar `RootComp` y `CapsuleColider` heredados.

- [ ] **Step 3: Borrar variables migradas**

En My Blueprint, borrar `DirectionalLight`, `EndDecalEffect`, `TottemBaseMAT`, `DelayShowPieces`, `PiecesToDeliver`, `Pieces to Move Info`, `PieceToMove`, `InMovingPIece`, `OriginalPos`, `EndDecal`, `PostProcess`. Conservar `TotemPiecePaths`.

- [ ] **Step 4: Borrar timelines y curvas embebidas**

Borrar `PieceMovement`, `ScaleDecalDelta`, `IntensityDirectionLight`, `DeltaIntenistyBase` y sus templates/curvas `CurveFloat_0..3`.

- [ ] **Step 5: Configurar defaults de arte en componentes heredados**

Seleccionar cada componente heredado y asignar los valores de §6.2 del spec:
- `TotemBase`: malla `/Game/Meshes/Base/SM_Base_A`; materiales `MI_BaseBottom` (slot 0) y `MI_BaseTop` (slot 1).
- `TotemPieceA_A..E`: mallas `DM_BigTottemA_Piece_A..E`; material `/Game/Materials/Instances/Tottems/MI_BigTottem_A`.
- `DecalDiscover`: material `/Game/Material/M_TotemEndCircle_Decal_Inst`.
- No duplicar transforms/colisión: ya están en C++.

- [ ] **Step 6: Asignar curvas, widget y assets**

En Class Defaults:
- `PieceMovementCurve = C_TotemPieceMovement`.
- `ScaleDecalCurve = C_TotemScaleDecal`.
- `LightIntensityCurve = C_TotemLightIntensity`.
- `BaseEmissionCurve = C_TotemBaseEmission`.
- `DiscoverTotemWidgetClass = /Game/UIX/PlayerHUDs/WBP_TotemDiscovered`.
- Verificar que `LevelCompletedSound` y `LevelCompletedCameraShake` conservan `OrbZoneLightUp_1` y `TotemCompleted_ShakeCam`; si el Blueprint los sobreescribe con `None`, limpiar el override.

- [ ] **Step 7: Borrar lógica del EventGraph y ConstructionScript**

Borrar los nodos:
`BeginPlay`, `Interact`, `MovePieceAnim`, `TotemDiscoveredEvent`, `BeaconCompleted`, `InputKey M`, `SpawnDecal`, `ShowTotemPiecePaths`, `StartMovingPiecesAnim`, `HideTotemPieces`, `GetTotemPieceByType`, `BeaconCompleted_Debug`, prints, DrawDebugLine y ramas muertas.
Borrar todo el `UserConstructionScript` (el MID pasa a `OnConstruction`).

- [ ] **Step 8: Compilar y guardar**

Compilar `BP_Totem`. Expected: sin errores. Guardar.
Verificar: solo queda `TotemPiecePaths` como variable propia; EventGraph y ConstructionScript vacíos; sin timelines propios.

- [ ] **Step 9: Commit**

```powershell
git add Content/Blueprints/Tottems/BP_Totem.uasset
git commit -m "refactor(totem): remove blueprint logic after C++ migration"
```

---

### Task 9: Integración, PIE y verificación de mapas

**Files:**
- Verify: `Source/LittleLights/Public/LL_Tottem.h`, `Source/LittleLights/Private/LL_Tottem.cpp`
- Verify: `Content/Blueprints/Tottems/BP_Totem.uasset`
- Verify: los 12 mapas de §8.1 del spec.
- Modify: `CHANGELOG.md`

**Interfaces:**
- Consumes: todo lo anterior.
- Produces: migración verificada.

- [ ] **Step 1: Recompilar y abrir el editor**

Con el editor cerrado, ejecutar el comando UBT de Global Constraints. Expected: `Build succeeded`. Abrir el editor y esperar shaders.

- [ ] **Step 2: PIE — primer descubrimiento**

Abrir `/Game/Maps/Tottem_B_Map`, PIE, interactuar con el totem.
Expected: emission del base 0→3 en 2 s; decal oculto; a los 2 s aparece `WBP_TotemDiscovered`; paths visibles de inmediato; a los 3 s se activan fragmentos y se spawnea un beast por pieza no entregada.

- [ ] **Step 3: PIE — entrega de una pieza**

Recoger una pieza, interactuar.
Expected: la pieza se oculta al inicio; vuela desde `Player + (0,0,100)` hasta su posición en 1 s y se queda hasta 2 s; HUD/save actualizados; no completa si faltan piezas.

- [ ] **Step 4: PIE — entrega de varias piezas**

Recoger dos piezas distintas e interactuar una vez.
Expected: cada pieza se mueve a su propio target, en orden A→E; no se amontonan; al terminar la última se evalúa `TotemCompletion`.

- [ ] **Step 5: PIE — entrega durante animación**

Acercar temporalmente un segundo fragmento al totem (sin guardar el mapa). Entregar una pieza; mientras corre la animación, recoger el segundo fragmento e interactuar.
Expected: la animación actual no se reinicia; la nueva pieza se anima al terminar la actual.

- [ ] **Step 6: PIE — completar todas y save/load**

Completar todas las piezas.
Expected: `BeaconCompleted` una sola vez; `GameManager::LevelCompleted(InLevel)`; sonido; a los 0.8 s `GameMode::LevelCompleted()`; decal visible y escala 1→50 en 3 s; shake; luz 0→~19.39 en 5 s; sin `PostProcessVolume`.
En una partida nueva: entregar una pieza, guardar, salir y cargar la partida.
Expected: tras el siguiente tick, los componentes `TotemPieceA_*` entregados se ven; sus fragmentos y `TotemPiecePlaced` quedan ocultos.

- [ ] **Step 7: PIE — interacción sin piezas nuevas**

Interactuar con el totem sin llevar piezas.
Expected: no se anima una pieza vieja; no crash; `TotemCompletion` seguro.

- [ ] **Step 8: PIE — assets opcionales ausentes**

En un mapa de prueba, dejar `DirectionalLight`/`EndDecalEffect` en `None` y quitar temporalmente una curva del default.
Expected: sin crash; logs claros; el flujo de descubrimiento no queda colgado. Revertir sin guardar.

- [ ] **Step 9: Verificar los 12 mapas**

Abrir cada mapa de §8.1 y revisar las instancias de `BP_Totem`:
- `DirectionalLight` no es `None` donde lo era.
- `TotemPiecePaths` conserva cantidad y referencias.
- `DelayShowPieces` conserva override si lo había.
- `EndDecalEffect` conserva valor si lo había.
Guardar solo si el asset cambió y la verificación pasó.

- [ ] **Step 10: Verificación estática**

- `BP_Totem`: sin EventGraph lógico, sin ConstructionScript, sin timelines; solo `TotemPiecePaths`.
- Ejecutar `rg -n "PiecesToDeliver|BeaconCompleted_Debug|InputKey|PostProcessVolume" Source/LittleLights`; expected: sin resultados.
- `BP_Totem_Fragment` y `BP_TotemPieceTrail` sin cambios (`git status`).

- [ ] **Step 11: Actualizar `CHANGELOG.md`**

- Actualizar `Estado actual` con fecha 2026-10-29.
- Añadir entrada en Historial: migración de `BP_Totem` a C++, curvas nuevas, fix de visibilidad tras cargar partida, verificación de mapas.

- [ ] **Step 12: Commit final**

```powershell
git add CHANGELOG.md Content/Blueprints/Tottems/BP_Totem.uasset Content/Curves/Totem Source/LittleLights docs/superpowers
git commit -m "feat(totem): complete blueprint to C++ migration"
```
