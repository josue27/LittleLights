#pragma once

#include "CoreMinimal.h"
#include "DialogueSystem/LL_DialogueComponent.h"
#include "Engine/Classes/GameFramework/Actor.h"
#include "GameFramework/Actor.h"
#include "SaveSystem/FLLGameSaveData.h"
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

	UPROPERTY(Transient, BlueprintReadOnly, Category = "LL Tutorial|UI")
	TObjectPtr<UUserWidget> TutorialWidgetInstance;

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
	bool bShouldPlayAfterClose = true;

	UPROPERTY(BlueprintReadWrite, Category = "LL Tutorial|UI")
	bool TutorialPanelActive = false;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "LL Tutorial|Dialogue")
	void ShowDialogue(int32 Num = 0, bool Pause = true, bool ShoulPlayAfterClose = true, bool KeepDialogue = false);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "LL Tutorial|Dialogue")
	void ShowNextDialogue(bool PauseTimeLine = true, bool ShouldPlayAfterClose = true,
	                      bool KeepDialoguePanel = false,
	                      UPARAM(DisplayName = "Player Can Move") bool bPlayerCanMove = true);

	UFUNCTION(BlueprintCallable, Category = "LL Tutorial|Dialogue")
	void CloseDialogue(bool CanMove = true,
	                   UPARAM(DisplayName = "CloseDialogue") bool CloseDialogueWindow = true);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "LL Tutorial|UI")
	void ShowPanel(int32 Num = 0);

	UFUNCTION(BlueprintCallable, Category = "LL Tutorial|UI")
	void CloseTutorialPanel();

	UFUNCTION(BlueprintCallable, Category = "LL Tutorial|UI")
	void InstructionHighlight(const FText& TextToShow, bool RemoveByTimer = true);

	UFUNCTION(BlueprintCallable, Category = "LL Tutorial")
	void StopMovement(bool Stop);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "LL Tutorial|Sequence")
	void PauseSequence();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "LL Tutorial|Sequence")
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
	// UHT does not support a TArray as a TMap value in a UPROPERTY.
	// The struct holds no UObject references, so no GC tracking is required.
	TMap<FString, TArray<FLL_DialogueLineStruct>> DialogueCache;

	UPROPERTY(Transient)
	TObjectPtr<APlayerCharacter> CachedPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UMovieSceneSequencePlayer> CachedSequencePlayer;

	UPROPERTY(Transient)
	TObjectPtr<ULL_PlayerOverlay> CachedOverlay;

	// Tracks the actor used for the current CachedSequencePlayer so a child
	// Blueprint assigning LevelSequence in its own BeginPlay re-resolves it.
	TWeakObjectPtr<ALevelSequenceActor> LastSequenceActor;

	bool bDialogueEndDelegateBound = false;
	bool bAdvanceDelegateBound = false;

	void InitializeReferences();
	void LoadDialogue();
	void ResolveSequence();
	void RefreshHUDBindings();
	void EnsureTutorialWidget();
	void SetTutorialWidgetOnBlueprint(UUserWidget* Widget);
	void BindAdvanceDelegate();
	void UnbindAdvanceDelegate();
	void BindDialogueEndDelegate();
	void UnbindDialogueEndDelegate();
};
