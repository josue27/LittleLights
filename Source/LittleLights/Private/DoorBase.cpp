// Fill out your copyright notice in the Description page of Project Settings.


#include "DoorBase.h"

#include "LLGameManager.h"
#include "LevelConfiguration.h"
#include "../LL_GameModeBase.h"
#include "Components/BoxComponent.h"
// Sets default values
ADoorBase::ADoorBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	EndTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EndTrigger"));
	EndTrigger->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void ADoorBase::BeginPlay()
{
	LockIfLevelCompleted();
	Super::BeginPlay();

	//The game mode loads the save after every BeginPlay, so the completed totems may only be known then.
	if (ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
	{
		GameManager->OnLoadGameCompleted.AddUniqueDynamic(this, &ADoorBase::OnSaveLoaded);
	}
}

void ADoorBase::OnSaveLoaded(bool bSuccess)
{
	LockIfLevelCompleted();
}

void ADoorBase::LockIfLevelCompleted()
{
	//Exit doors use the same Blueprint and carry the id of their own level, so only the hub may lock.
	ALL_GameModeBase* GameMode = GetWorld()->GetAuthGameMode<ALL_GameModeBase>();
	const ULevelConfiguration* Config = GameMode ? GameMode->GetLevelConfiguration() : nullptr;
	const ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>();
	if (!Config || Config->InLevel != ELLMapsIndexEntry::Lobby || !GameManager || !GameManager->IsTotemCompleted(LevelID))
	{
		return;
	}

	bDoorUnlocked = false;

	//The Blueprint disables this blocker on BeginPlay for the doors it considers open.
	TInlineComponentArray<UBoxComponent*> Boxes(this);
	for (UBoxComponent* Box : Boxes)
	{
		if (Box->GetFName() == TEXT("BlockCollision"))
		{
			Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
	}
}

// Called every frame
void ADoorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

/**
 * We want to check if the animation  should start.
 * We are using the same doors for entering levels from lobby
 * @return should allow to open or not
 */
bool ADoorBase::CanOpenDoor()
{

	if(ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
	{
		return GameManager->InLevelCompleted < LevelID;
	}
	return false;
}

