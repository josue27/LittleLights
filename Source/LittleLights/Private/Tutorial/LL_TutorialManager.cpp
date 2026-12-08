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
void ALL_TutorialManager::ShowNextDialogue(bool PauseTimeLine, bool bShouldPlayAfterClose, bool KeepDialoguePanel, bool bPlayerCanMove) {}
void ALL_TutorialManager::CloseDialogue(bool CanMove, bool CloseDialogueWindow) {}
void ALL_TutorialManager::ShowPanel(int32 Num) {}
void ALL_TutorialManager::CloseTutorialPanel() {}
void ALL_TutorialManager::InstructionHighlight(const FText& TextToShow, bool RemoveByTimer) {}
void ALL_TutorialManager::StopMovement(bool Stop) {}
void ALL_TutorialManager::PauseSequence() {}
void ALL_TutorialManager::PlaySequence(float Time, bool Seconds, bool ShouldPlay) {}
void ALL_TutorialManager::OnInterationPressed_Event() {}
void ALL_TutorialManager::DialogueEnded() {}
