// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PlayerCharacter.h"
#include "Tottem_Piece.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Actor.h"
#include "LL_Tottem.generated.h"

enum class ELLMapsIndexEntry : uint8;
class ALL_PlayerControllerBase;
class ALL_PlayerState;
class AStaticMeshActor;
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

USTRUCT(BlueprintType)
struct FTottemPieceState
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	TottemPieceType PieceType;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	ATottem_Piece* TotemPice;//The piece that the player has to recover and set to the player
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	AStaticMeshActor* TotemPiecePlaced;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	AActor* TotemPiece_Dummy;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	bool Delivered;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector EndPosition;
	
	FTottemPieceState()
	{
		PieceType = TottemPieceType::PieceA;
		Delivered = false;
		EndPosition = FVector::Zero();
		TotemPice = nullptr;
		TotemPiecePlaced = nullptr;
		TotemPiece_Dummy = nullptr;
		
	}
};

UCLASS()
class LITTLELIGHTS_API ALL_Tottem : public AActor, public ILL_GameplayInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALL_Tottem();

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem")
	bool discovered;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem")
	ELLMapsIndexEntry InLevel;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Components")
	USceneComponent* SceneComponent;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Components")
	UCapsuleComponent* CapsuleCollider;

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


	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem")
	TArray<FTottemPieceState> TotemPieces;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem|UI")
	FText TextForInteraction;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem")
	bool TotemCompleted;

	
	
	virtual FText GetInteractText_Implementation(APawn* InstigatorPawn) override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	virtual void BeaconCompleted_Implementation() override;

	UFUNCTION(BlueprintCallable)
	void TotemDiscoveredEvent();

	UFUNCTION(CallInEditor)
		void SetEndPositions();

	UFUNCTION(BlueprintCallable)
		void RestoreDiscoveredState();

	/** Marks the saved pieces as delivered and replays them on the HUD, which only counts events. */
	void RestoreDeliveredPieces(const TArray<TottemPieceType>& DeliveredPieces);

	UFUNCTION(BlueprintCallable)
	void ShowTotemPiecePaths();

	UFUNCTION(BlueprintCallable)
	void SpawnDecal();

	

protected:

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LL Totem")
	bool bDebug;
	UPROPERTY(BlueprintReadWrite, Category="LL Totem")
	APlayerCharacter* Player;
	
	UPROPERTY(BlueprintReadWrite, Category = "LL Totem | UI")
		UUserWidget* DiscoverTotemWidget;
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void AddTotemPiece(APlayerCharacter* InstigatorPlayer);

	UFUNCTION(BlueprintCallable)
	void TotemCompletion();

	UFUNCTION(BlueprintCallable)
	void MovePieceAnim(const TMap<TottemPieceType, FVector>& PiecesToMoveInfo);

	UFUNCTION(BlueprintCallable)
	void StartMovingPiecesAnim();

	UFUNCTION(BlueprintCallable)
	void MovePieceAnimEnded();

	UFUNCTION(BlueprintCallable)
	void SendLevelCompleted();
	
private:
	UPROPERTY()
		ALL_PlayerControllerBase* LLPlayerController;
	UPROPERTY()
		ALL_PlayerState* LLPlayerState;

	static bool InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value);

	TArray<AActor*> GetTotemPiecePathsFromBlueprint() const;

	UStaticMeshComponent* GetTotemPieceComponent(TottemPieceType Type) const;

	void HideTotemPieces();

	void ResolveComponentMembers();

	void EnsureBaseMaterialInstance();

	void ConfigureTimelines();

	void BindTimelines();

	void ActivateFragmentsAndSpawnBeasts();

	void RefreshRestoredPieceVisibility();

	UFUNCTION()
	void HandleBaseEmissionUpdate(float Alpha);

	UFUNCTION()
	void HandleBaseEmissionFinished();

	UFUNCTION()
	void HandlePieceMovementUpdate(float Alpha);

	UFUNCTION()
	void HandlePieceMovementFinished();

	void FinishBeaconDelay();

	UFUNCTION()
	void HandleScaleDecalUpdate(float Delta);

	UFUNCTION()
	void HandleLightIntensityUpdate(float Alpha);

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
	FTimerHandle RestoreCompletionTimerHandle;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
