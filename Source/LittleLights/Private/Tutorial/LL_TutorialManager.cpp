#include "Tutorial/LL_TutorialManager.h"

#include "Blueprint/UserWidget.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlayer.h"
#include "UObject/UnrealType.h"

#include "LLGameManager.h"
#include "LLGame_HUD.h"
#include "LittleLights/LL_PlayerControllerBase.h"
#include "PlayerCharacter.h"
#include "Widget/LL_PlayerOverlay.h"

DEFINE_LOG_CATEGORY_STATIC(LogTutorialManager, Log, All);

ALL_TutorialManager::ALL_TutorialManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

void ALL_TutorialManager::BeginPlay()
{
	// Initialize before Super::BeginPlay() on purpose: children override the
	// Blueprint BeginPlay and expect DialogueLines, TutorialWBP, controller,
	// sequence and HUD to be ready when their logic runs.
	InitializeReferences();

	ULLGameManager* GameManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULLGameManager>() : nullptr;
	if (GameManager)
	{
		GameManager->LevelChanged(InLevel);
		GameManager->SaveGame();
	}

	LoadDialogue();
	EnsureTutorialWidget();
	ResolveSequence();
	RefreshHUDBindings();

	Super::BeginPlay();
}

void ALL_TutorialManager::Tick(float DeltaSeconds)
{
	// The player controller may spawn after this actor's BeginPlay; retry the
	// references and the tutorial container until both are available.
	if (!BPPlayerController)
	{
		InitializeReferences();
		RefreshHUDBindings();
	}

	EnsureTutorialWidget();
	ResolveSequence();

	if (!BPLLGameHUD)
	{
		RefreshHUDBindings();
	}

	if (!CachedOverlay && BPLLGameHUD)
	{
		CachedOverlay = BPLLGameHUD->PlayerOverlay;
	}

	if (CachedOverlay && CachedSequencePlayer)
	{
		CachedOverlay->SetSequenceTimer(static_cast<float>(CachedSequencePlayer->GetCurrentTime().AsSeconds()));
	}

	Super::Tick(DeltaSeconds);
}

void ALL_TutorialManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindAdvanceDelegate();
	UnbindDialogueEndDelegate();
	Super::EndPlay(EndPlayReason);
}

void ALL_TutorialManager::InitializeReferences()
{
	BPPlayerController = Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0));
	CachedPlayer = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	if (CachedPlayer)
	{
		CachedPlayer->StopCharacter();
		BindAdvanceDelegate();
	}
}

void ALL_TutorialManager::LoadDialogue()
{
	DialogueCache.Reset();
	DialogueLines.Reset();

	if (!DialoguesDT || DialoguesID.IsEmpty())
	{
		UE_LOG(LogTutorialManager, Warning, TEXT("DialoguesDT or DialoguesID missing"));
		return;
	}

	for (const FName& RowName : DialoguesDT->GetRowNames())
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
}

void ALL_TutorialManager::ResolveSequence()
{
	// Fall back to the first sequence actor in the level when none is assigned,
	// mirroring the Blueprint's GetAllActorsOfClass behavior.
	if (!LevelSequence)
	{
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(this, ALevelSequenceActor::StaticClass(), Actors);
		if (Actors.Num() > 0)
		{
			LevelSequence = Cast<ALevelSequenceActor>(Actors[0]);
		}
	}

	// Re-resolve only when the target actor changed (children may assign
	// LevelSequence in their own BeginPlay) or the cached player is gone.
	// This keeps the playback position untouched on repeated calls.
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
}

void ALL_TutorialManager::RefreshHUDBindings()
{
	BPLLGameHUD = BPPlayerController ? Cast<ALLGame_HUD>(BPPlayerController->GetHUD()) : nullptr;
	CachedOverlay = BPLLGameHUD ? BPLLGameHUD->PlayerOverlay : nullptr;
}

void ALL_TutorialManager::EnsureTutorialWidget()
{
	if (TutorialWidgetInstance || !TutorialWidgetClass || !BPPlayerController)
	{
		return;
	}

	TutorialWidgetInstance = CreateWidget<UUserWidget>(BPPlayerController, TutorialWidgetClass);
	if (TutorialWidgetInstance)
	{
		TutorialWidgetInstance->AddToViewport();
		SetTutorialWidgetOnBlueprint(TutorialWidgetInstance);
	}
}

void ALL_TutorialManager::SetTutorialWidgetOnBlueprint(UUserWidget* Widget)
{
	// Blueprint children still use the concrete WBP_TutorialContainer_C variable;
	// keep it in the Blueprint and publish the created widget without a BP hook.
	if (FObjectProperty* WidgetProperty = FindFProperty<FObjectProperty>(GetClass(), TEXT("TutorialWBP")))
	{
		WidgetProperty->SetObjectPropertyValue_InContainer(this, Widget);
	}
}

void ALL_TutorialManager::BindAdvanceDelegate()
{
	if (CachedPlayer && !bAdvanceDelegateBound)
	{
		CachedPlayer->OnDialogueAdvance.AddDynamic(this, &ALL_TutorialManager::OnInterationPressed_Event);
		bAdvanceDelegateBound = true;
	}
}

void ALL_TutorialManager::UnbindAdvanceDelegate()
{
	if (CachedPlayer && bAdvanceDelegateBound)
	{
		CachedPlayer->OnDialogueAdvance.RemoveDynamic(this, &ALL_TutorialManager::OnInterationPressed_Event);
		bAdvanceDelegateBound = false;
	}
}

void ALL_TutorialManager::BindDialogueEndDelegate()
{
	if (BPPlayerController && !bDialogueEndDelegateBound)
	{
		BPPlayerController->OnDialogueLinesOver.AddDynamic(this, &ALL_TutorialManager::DialogueEnded);
		bDialogueEndDelegateBound = true;
	}
}

void ALL_TutorialManager::UnbindDialogueEndDelegate()
{
	if (BPPlayerController && bDialogueEndDelegateBound)
	{
		BPPlayerController->OnDialogueLinesOver.RemoveDynamic(this, &ALL_TutorialManager::DialogueEnded);
		bDialogueEndDelegateBound = false;
	}
}

void ALL_TutorialManager::ShowDialogue_Implementation(int32 Num, bool Pause, bool ShoulPlayAfterClose, bool KeepDialogue)
{
	InDialogue = Num;
	ShowNextDialogue(Pause, ShoulPlayAfterClose, KeepDialogue, true);
}

void ALL_TutorialManager::ShowNextDialogue_Implementation(bool PauseTimeLine, bool ShouldPlayAfterClose, bool KeepDialoguePanel, bool bPlayerCanMove)
{
	if (!BPPlayerController || !CachedPlayer)
	{
		InitializeReferences();
		BindAdvanceDelegate();
	}

	if (!BPPlayerController)
	{
		UE_LOG(LogTutorialManager, Warning, TEXT("ShowNextDialogue: player controller missing"));
		return;
	}

	bShouldPlayAfterClose = ShouldPlayAfterClose;
	KeepDialogueWindow = KeepDialoguePanel;
	PlayerCanMove = bPlayerCanMove;

	EnsureTutorialWidget();
	ResolveSequence();

	if (PauseTimeLine)
	{
		PauseSequence();
	}

	if (CachedPlayer)
	{
		CachedPlayer->StopCharacter();
	}

	if (!DialogueLines.IsValidIndex(InDialogue))
	{
		UE_LOG(LogTutorialManager, Warning, TEXT("NO DIALOGUE FOUND"));
		return;
	}

	BPPlayerController->ShowDialogue(DialogueLines[InDialogue], true);
	DialogueActivated = true;
	BindDialogueEndDelegate();

	if (CachedPlayer)
	{
		CachedPlayer->StopCharacter();
	}
	InDialogue++;
	UE_LOG(LogTutorialManager, Log, TEXT("DialogueDisplaying %d"), InDialogue);
}

void ALL_TutorialManager::CloseDialogue(bool CanMove, bool CloseDialogueWindow)
{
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
}
void ALL_TutorialManager::ShowPanel_Implementation(int32 Num)
{
	TutorialPanelActive = true;
	PlayerCanMove = false;

	if (CachedPlayer)
	{
		CachedPlayer->StopCharacter();
		CachedPlayer->DisableInteraction(true);
	}
}

void ALL_TutorialManager::CloseTutorialPanel()
{
	RemoveTutorialPanelFromStack();
	TutorialPanelActive = false;
	PlayerCanMove = true;

	if (CachedPlayer)
	{
		CachedPlayer->ContinueMovement();
		CachedPlayer->DisableInteraction(false);
	}
}

void ALL_TutorialManager::InstructionHighlight(const FText& TextToShow, bool RemoveByTimer)
{
	EnsureTutorialWidget();
	PushTutorialPanelToStack(TextToShow, RemoveByTimer);
}

void ALL_TutorialManager::StopMovement(bool Stop)
{
	PlayerCanMove = !Stop;

	if (!CachedPlayer)
	{
		return;
	}

	if (Stop)
	{
		CachedPlayer->StopCharacter();
	}
	else
	{
		CachedPlayer->ContinueMovement();
	}
}

void ALL_TutorialManager::PauseSequence_Implementation()
{
	ResolveSequence();

	if (CachedSequencePlayer)
	{
		CachedSequencePlayer->Pause();
	}
}

void ALL_TutorialManager::PlaySequence_Implementation(float Time, bool Seconds, bool ShouldPlay)
{
	ResolveSequence();

	if (!CachedSequencePlayer)
	{
		return;
	}

	if (Seconds)
	{
		CachedSequencePlayer->SetPlaybackPosition(
			FMovieSceneSequencePlaybackParams(Time, EUpdatePositionMethod::Jump));
	}

	if (ShouldPlay)
	{
		CachedSequencePlayer->Play();
	}
}

void ALL_TutorialManager::OnInterationPressed_Event()
{
	if (TutorialPanelActive)                                                                                                                                                                                                                                                                                                                                                                                                   
	{                                                                                                                                                                                                                                                                                                                                                                                                                          
		CloseTutorialPanel();                                                                                                                                                                                                                                                                                                                                                                                                  
		return;                                                                                                                                                                                                                                                                                                                                                                                                                
	}     
	if (DialogueActivated && BPPlayerController)
	{
		BPPlayerController->ShowNextDialogue();
	}
}
void ALL_TutorialManager::DialogueEnded()
{
	DialogueActivated = false;

	if (TutorialPanelActive)
	{
		CloseTutorialPanel();
	}

	if (bShouldPlayAfterClose && CachedSequencePlayer)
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
}
