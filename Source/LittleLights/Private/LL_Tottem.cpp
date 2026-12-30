// Fill out your copyright notice in the Description page of Project Settings.


#include "LL_Tottem.h"

#include "LevelConfiguration.h"
#include "LLGameManager.h"
#include "LL_PlayerState.h"
#include "PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "LittleLights/LittleLights.h"
#include "LittleLights/LL_GameModeBase.h"
#include "LittleLights/LL_PlayerControllerBase.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "LL_PlayerState.h"
#include "Components/ArrowComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraShakeBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"
#include "Blueprint/UserWidget.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DecalActor.h"
// Sets default values
ALL_Tottem::ALL_Tottem()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComp"));
	RootComponent = SceneComponent;
	CapsuleCollider = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleColider"));
	CapsuleCollider->SetupAttachment(SceneComponent);

	TotemBase = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TotemBase"));
	TotemBase->SetupAttachment(SceneComponent);
	TotemBase->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	TotemBase->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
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
}
// Called when the game starts or when spawned
void ALL_Tottem::BeginPlay()
{
	Super::BeginPlay();
	ResolveComponentMembers();
	LLPlayerState = LLPlayerState ==nullptr? Cast<ALL_PlayerState>(UGameplayStatics::GetPlayerState(this, 0)) : LLPlayerState;
	if (LLPlayerState)
	{
		LLPlayerState->LevelPiecesToFind = TotemPieces.Num();
	}

	if (ALL_GameModeBase* GameMode = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld())))
	{
		GameMode->OnLevelCompleted.AddUniqueDynamic(this, &ALL_Tottem::SendLevelCompleted);
	}

	for (FTottemPieceState& TootemPiece : TotemPieces)
	{
		if (TootemPiece.TotemPiecePlaced) {
			TootemPiece.TotemPiecePlaced->SetActorHiddenInGame(true);
			TootemPiece.TotemPiecePlaced->SetActorEnableCollision(false);
		}
	}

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

	EnsureBaseMaterialInstance();
	if (TottemBaseMAT)
	{
		TottemBaseMAT->SetScalarParameterValue(TEXT("EmissionIntensity"), 0.0f);
	}
}


void ALL_Tottem::Interact_Implementation(APawn* InstigatorPawn)
{
	//ILL_GameplayInterface::Interact_Implementation(InstigatorPawn);
	if(Player== nullptr)
	{
		 Player = Cast<APlayerCharacter>(InstigatorPawn);

	}
	if (Player == nullptr)return;




	if(!discovered)
	{
		UE_LOG(LogTemp,Warning,TEXT("Totem discovered "));
		discovered = true;
		TotemDiscoveredEvent();//implentation in BP
		LLPlayerController = LLPlayerController == nullptr ? Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this,0)): LLPlayerController;
		if (LLPlayerController)
		{
			LLPlayerController->ShowTotemPiecesHUD(true);
		}

		if (ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
		{
			GameManager->SetTotemDiscovered(true);
			GameManager->CapturePlayerProgress(Player);
			GameManager->SaveGame();
		}
	}else if(Player->TottemPieces.Num() > 0)
	{
		AddTotemPiece_Implementation(Player);
		
	}

	LLPlayerState = LLPlayerState ==nullptr? Cast<ALL_PlayerState>(UGameplayStatics::GetPlayerState(this, 0)) : LLPlayerState;
	if (LLPlayerState)
	{
		LLPlayerState->OnInteractionStarted.Broadcast(this,true);
		
		FTimerHandle InteractionTimeHandler;
		FTimerDelegate TimerCallback;
		TWeakObjectPtr<ALL_Tottem> WeakThis(this);
		TWeakObjectPtr<ALL_PlayerState> WeakPS(LLPlayerState);
		TimerCallback.BindLambda([WeakThis, WeakPS]
		{
			if (WeakThis.IsValid() && WeakPS.IsValid())
			{
				WeakPS->OnInteractionEnded.Broadcast(WeakThis.Get(), false);
			}
		});
		GetWorldTimerManager().SetTimer(InteractionTimeHandler,TimerCallback,2.f,false);
	}

	if (discovered)
	{
		ShowTotemPiecePaths();
	}
}


FText ALL_Tottem::GetInteractText_Implementation(APawn* InstigatorPawn)
{

	if(TotemCompleted)
	{
		return NSLOCTEXT("InteractableActors","Totem","Totem completed");

	}
	return TextForInteraction;
}

void ALL_Tottem::AddTotemPiece_Implementation(APlayerCharacter* InstigatorPlayer)
{
	UE_LOG(LogTemp,Warning,TEXT("Tottem pieces:%i"),TotemPieces.Num());
	LLPlayerController = LLPlayerController == nullptr ? Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0)) : LLPlayerController;

	TMap<TottemPieceType,FVector> PiecesToMove;
	for(auto& PlayerTotemPiece : InstigatorPlayer->TottemPieces)
	{
		for(int32 i = 0; i < TotemPieces.Num(); i++)
		{
			//if type and there is no piece in place
			if(PlayerTotemPiece->PieceType == TotemPieces[i].PieceType   && !TotemPieces[i].Delivered)
			{
				ALL_PlayerState* PS = Cast<ALL_PlayerState>(Player->GetPlayerState());
				if(PS && LLPlayerController)
				{
					LLPlayerController->TotemPiecesDeliveredHUD();
				}
			
				TotemPieces[i].Delivered = true;

				if (ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
				{
					GameManager->AddDeliveredPiece(TotemPieces[i].PieceType);
				}

				PiecesToMove.Add(TotemPieces[i].PieceType,FVector::Zero());

				UE_LOG(LogTemp,Warning,TEXT("piece found and added to tottem"));

			
				// InstigatorPlayer->TottemPieces.RemoveAt(0); 
				// InstigatorPlayer->TottemPieces.Sort();
				UE_LOG(LogTemp,Warning,TEXT("Got Totem Piece from player "));

				//break;
			}
		}
	}
	InstigatorPlayer->TottemPieces.Empty();

	//Reset the carried count once, after the loop. The HUD fills one more slot every time it is told
	//about a count above zero, so removing pieces one by one marked slots that were never picked up.
	if (ALL_PlayerState* PS = Cast<ALL_PlayerState>(InstigatorPlayer->GetPlayerState()))
	{
		PS->ClearTotemPieces();
	}

	if (ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
	{
		GameManager->CapturePlayerProgress(InstigatorPlayer);
		GameManager->SaveGame();
	}

	MovePieceAnim( PiecesToMove);

}

void ALL_Tottem::MovePieceAnim(const TMap<TottemPieceType, FVector>& PiecesToMoveInfo)
{
	const bool bQueueActive = MoveQueueIndex < PieceMoveQueue.Num();
	if (!bQueueActive)
	{
		PieceMoveQueue.Empty();
		PieceTargetLocations.Empty();
		MoveQueueIndex = 0;
	}

	int32 PiecesAdded = 0;
	const TottemPieceType OrderedTypes[] = {
		TottemPieceType::PieceA,
		TottemPieceType::PieceB,
		TottemPieceType::PieceC,
		TottemPieceType::PieceD,
		TottemPieceType::PieceE
	};

	for (TottemPieceType Type : OrderedTypes)
	{
		if (!PiecesToMoveInfo.Contains(Type))
		{
			continue;
		}

		if (UStaticMeshComponent* Piece = GetTotemPieceComponent(Type))
		{
			PieceMoveQueue.Add(Piece);
			PieceTargetLocations.Add(Piece->GetComponentLocation());
			++PiecesAdded;
		}
	}

	if (PiecesAdded == 0)
	{
		if (!bQueueActive)
		{
			TotemCompletion();
		}
		return;
	}

	if (PieceMovement && PieceMovement->IsPlaying())
	{
		return;
	}

	StartMovingPiecesAnim();
}

void ALL_Tottem::StartMovingPiecesAnim()
{
	if (!PieceMoveQueue.IsValidIndex(MoveQueueIndex) || !PieceTargetLocations.IsValidIndex(MoveQueueIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::StartMovingPiecesAnim: queue index %d out of range on %s"), MoveQueueIndex, *GetName());
		TotemCompletion();
		return;
	}

	PieceMoveQueue[MoveQueueIndex]->SetVisibility(true, true);

	if (Player)
	{
		MoveStartLocation = Player->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);
	}

	if (PieceMovement)
	{
		PieceMovement->PlayFromStart();
	}
}

void ALL_Tottem::HandlePieceMovementUpdate(float Alpha)
{
	if (PieceMoveQueue.IsValidIndex(MoveQueueIndex) && PieceTargetLocations.IsValidIndex(MoveQueueIndex))
	{
		PieceMoveQueue[MoveQueueIndex]->SetWorldLocation(FMath::Lerp(MoveStartLocation, PieceTargetLocations[MoveQueueIndex], Alpha));
	}
}

void ALL_Tottem::HandlePieceMovementFinished()
{
	MovePieceAnimEnded();
}

void ALL_Tottem::MovePieceAnimEnded()
{
	++MoveQueueIndex;

	if (MoveQueueIndex >= PieceMoveQueue.Num())
	{
		TotemCompletion();
	}
	else
	{
		StartMovingPiecesAnim();
	}
}
/**
 *This will tell the gamemanager that we completed the totem, for the mean time we consider this level completed
 *and will save the game
 */

void ALL_Tottem::SendLevelCompleted()
{
	if(bDebug)return;
	
	ALL_GameModeBase* GM = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld()));
	//remember that you have to call this in each actor that has implemented this cause this is an interface not a MulticasEvent
	//this is pretty inefficiant I THINK WE SHOULD CHANGE IT TO MULTICAST DELEGATE 
	Execute_BeaconCompleted(GM);
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		if (APlayerCharacter* PC = Cast<APlayerCharacter>(PlayerController->GetPawn()))
		{
			Execute_BeaconCompleted(PC);
		}
	}
	Execute_BeaconCompleted(this);
		
	TotemCompleted = true;

	LLPlayerController = LLPlayerController == nullptr ? Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0)) : LLPlayerController;
	if (LLPlayerController)
	{
		LLPlayerController->ShowTotemPiecesHUD(true);
	}
		
}

/**
 * Checks if the totem has been completed and if successful trigger completion events
 */
void ALL_Tottem::TotemCompletion()
{

	int32 NumPiecesInPlace = 0;
	for(FTottemPieceState TotemState : TotemPieces)
	{
		if(TotemState.Delivered )
		{
			NumPiecesInPlace +=1;
		}
	}
	if(NumPiecesInPlace >= TotemPieces.Num())
	{
		
		SendLevelCompleted();//It seems its not necessary
	}
	
	
}

void ALL_Tottem::BeaconCompleted_Implementation()
{
	if (bBeaconCompletedHandled)
	{
		return;
	}
	bBeaconCompletedHandled = true;

	LogOnScreen(GetWorld(),"Beacon completed");
	if(ULLGameManager* GameManager = GetGameInstance()->GetSubsystem<ULLGameManager>())
	{
		GameManager->LevelCompleted(InLevel);
	}

	if (LevelCompletedSound)
	{
		UGameplayStatics::PlaySound2D(this, LevelCompletedSound);
	}

	GetWorldTimerManager().SetTimer(BeaconDelayTimerHandle, this, &ALL_Tottem::FinishBeaconDelay, 0.8f, false);
}

void ALL_Tottem::FinishBeaconDelay()
{
	if (ALL_GameModeBase* GM = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld())))
	{
		GM->LevelCompleted();
	}

	if (DecalDiscover)
	{
		DecalDiscover->SetVisibility(true, false);
	}

	if (ScaleDecalDelta)
	{
		ScaleDecalDelta->PlayFromStart();
	}

	if (LevelCompletedCameraShake)
	{
		UGameplayStatics::PlayWorldCameraShake(this, LevelCompletedCameraShake, GetActorLocation(), 0.0f, 1000.0f, 1.0f, false);
	}

	if (IntensityDirectionLight && DirectionalLight)
	{
		IntensityDirectionLight->Play();
	}
}

void ALL_Tottem::HandleScaleDecalUpdate(float Delta)
{
	if (DecalDiscover)
	{
		DecalDiscover->SetWorldScale3D(FMath::Lerp(FVector(1.0f), FVector(50.0f), Delta));
	}
}

void ALL_Tottem::HandleLightIntensityUpdate(float Alpha)
{
	if (DirectionalLight && DirectionalLight->GetLightComponent())
	{
		DirectionalLight->GetLightComponent()->SetIntensity(FMath::Lerp(0.0f, 20.0f, Alpha));
	}
}

void ALL_Tottem::SpawnDecal()
{
	if (EndDecalEffect)
	{
		return;
	}

	EndDecalEffect = GetWorld()->SpawnActor<ADecalActor>(ADecalActor::StaticClass(), GetActorTransform());
	if (EndDecalEffect && EndDecalEffect->GetDecal())
	{
		EndDecalEffect->GetDecal()->SetDecalMaterial(nullptr);
	}
}

// Called every frame
void ALL_Tottem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ALL_Tottem::SetEndPositions()
{
	ResolveComponentMembers();

	for (auto& TotemPiece : TotemPieces)
	{
		if (TotemPiece.TotemPiecePlaced != nullptr)
		{
			TotemPiece.EndPosition = TotemPiece.TotemPiecePlaced->GetActorLocation();
		}
	}
}

void ALL_Tottem::RestoreDiscoveredState()
{
	ResolveComponentMembers();
	discovered = true;
	TotemDiscoveredEvent();

	LLPlayerController = LLPlayerController == nullptr ? Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0)) : LLPlayerController;
	if (LLPlayerController)
	{
		LLPlayerController->ShowTotemPiecesHUD(true);
	}

	RestoreVisibilityTimerHandle = GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ALL_Tottem::RefreshRestoredPieceVisibility));
}

void ALL_Tottem::RestoreDeliveredPieces(const TArray<TottemPieceType>& DeliveredPieces)
{
	LLPlayerController = LLPlayerController == nullptr ? Cast<ALL_PlayerControllerBase>(UGameplayStatics::GetPlayerController(this, 0)) : LLPlayerController;
	LLPlayerState = LLPlayerState == nullptr ? Cast<ALL_PlayerState>(UGameplayStatics::GetPlayerState(this, 0)) : LLPlayerState;

	int32 NumDelivered = 0;
	for (FTottemPieceState& State : TotemPieces)
	{
		if (!DeliveredPieces.Contains(State.PieceType))
		{
			continue;
		}

		State.Delivered = true;
		++NumDelivered;

		if (State.TotemPiecePlaced)
		{
			State.TotemPiecePlaced->SetActorHiddenInGame(true);
			State.TotemPiecePlaced->SetActorEnableCollision(false);
		}
		//Same events as a real pick up and delivery, so the HUD slot ends up filled and dimmed.
		if (LLPlayerState && LLPlayerController)
		{
			LLPlayerState->AddTotemPiece();
			LLPlayerState->RemoveTotemPiece();
			LLPlayerController->TotemPiecesDeliveredHUD();
		}
	}

	//Look the pieces up by their own type. In Totem B and C the A and B slots reference each other's
	//piece, so going through the slot removed a piece that was still missing.
	TArray<AActor*> PieceActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATottem_Piece::StaticClass(), PieceActors);
	for (AActor* Actor : PieceActors)
	{
		ATottem_Piece* Piece = Cast<ATottem_Piece>(Actor);
		if (Piece && DeliveredPieces.Contains(Piece->PieceType))
		{
			Piece->SetActorHiddenInGame(true);
			Piece->SetActorEnableCollision(false);
			Piece->bTaken = true;
			Piece->bDelivered = true;
		}
	}

	//The save is written on delivery, before the completion runs. Without this, continuing after the
	//last delivery leaves the totem unfinished and the exit door locked for good.
	if (TotemPieces.Num() > 0 && NumDelivered == TotemPieces.Num())
	{
		GetWorldTimerManager().SetTimer(RestoreCompletionTimerHandle, this, &ALL_Tottem::TotemCompletion, 1.0f, false);
	}
}

void ALL_Tottem::RefreshRestoredPieceVisibility()
{
	for (const FTottemPieceState& State : TotemPieces)
	{
		if (!State.Delivered)
		{
			continue;
		}

		if (UStaticMeshComponent* Piece = GetTotemPieceComponent(State.PieceType))
		{
			Piece->SetVisibility(true, true);
		}
	}
}

bool ALL_Tottem::InvokeActorBoolFunction(AActor* Target, FName FunctionName, bool Value)
{
	if (!Target)
	{
		return false;
	}

	UFunction* Function = Target->FindFunction(FunctionName);
	if (!Function)
	{
		return false;
	}

	int32 NumParams = 0;
	FBoolProperty* BoolProp = nullptr;
	for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
	{
		if (It->PropertyFlags & CPF_ReturnParm)
		{
			return false;
		}

		++NumParams;
		if (FBoolProperty* AsBool = CastField<FBoolProperty>(*It))
		{
			BoolProp = AsBool;
		}
	}

	if (NumParams != 1 || !BoolProp)
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::InvokeActorBoolFunction: %s.%s does not take a single bool parameter"),
			*Target->GetName(), *FunctionName.ToString());
		return false;
	}

	uint8* Parms = static_cast<uint8*>(FMemory::Malloc(Function->ParmsSize));
	FMemory::Memzero(Parms, Function->ParmsSize);
	BoolProp->SetPropertyValue(BoolProp->ContainerPtrToValuePtr<void>(Parms), Value);
	Target->ProcessEvent(Function, Parms);
	FMemory::Free(Parms);

	return true;
}

TArray<AActor*> ALL_Tottem::GetTotemPiecePathsFromBlueprint() const
{
	TArray<AActor*> Result;

	FArrayProperty* ArrayProp = FindFProperty<FArrayProperty>(GetClass(), FName(TEXT("TotemPiecePaths")));
	if (!ArrayProp)
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::GetTotemPiecePathsFromBlueprint: 'TotemPiecePaths' not found on %s"), *GetName());
		return Result;
	}

	FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(ArrayProp->Inner);
	if (!ObjProp)
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::GetTotemPiecePathsFromBlueprint: 'TotemPiecePaths' inner property is not an object property on %s"), *GetName());
		return Result;
	}

	FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(this));
	for (int32 Index = 0; Index < Helper.Num(); ++Index)
	{
		if (AActor* Path = Cast<AActor>(ObjProp->GetObjectPropertyValue(Helper.GetRawPtr(Index))))
		{
			Result.Add(Path);
		}
	}

	return Result;
}

void ALL_Tottem::ShowTotemPiecePaths()
{
	const TArray<AActor*> Paths = GetTotemPiecePathsFromBlueprint();
	for (int32 Index = 0; Index < Paths.Num(); ++Index)
	{
		if (TotemPieces.IsValidIndex(Index) && TotemPieces[Index].Delivered)
		{
			continue;
		}

		InvokeActorBoolFunction(Paths[Index], FName(TEXT("ShowPath")), true);
	}
}

UStaticMeshComponent* ALL_Tottem::GetTotemPieceComponent(TottemPieceType Type) const
{
	switch (Type)
	{
	case TottemPieceType::PieceA:
		return TotemPieceA_A;
	case TottemPieceType::PieceB:
		return TotemPieceA_B;
	case TottemPieceType::PieceC:
		return TotemPieceA_C;
	case TottemPieceType::PieceD:
		return TotemPieceA_D;
	case TottemPieceType::PieceE:
		return TotemPieceA_E;
	default:
		return nullptr;
	}
}

void ALL_Tottem::HideTotemPieces()
{
	for (const FTottemPieceState& State : TotemPieces)
	{
		if (State.Delivered)
		{
			continue;
		}

		if (UStaticMeshComponent* Piece = GetTotemPieceComponent(State.PieceType))
		{
			Piece->SetVisibility(false, true);
		}
	}
}

void ALL_Tottem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ResolveComponentMembers();
	EnsureBaseMaterialInstance();
}

void ALL_Tottem::ResolveComponentMembers()
{
	auto FindNamedComponent = [this](const TCHAR* ComponentName) -> UActorComponent*
	{
		for (UActorComponent* Component : GetComponents())
		{
			if (Component && Component->GetFName() == FName(ComponentName))
			{
				return Component;
			}
		}
		return nullptr;
	};

	if (!SceneComponent)
	{
		SceneComponent = Cast<USceneComponent>(FindNamedComponent(TEXT("RootComp")));
	}
	if (!CapsuleCollider)
	{
		CapsuleCollider = Cast<UCapsuleComponent>(FindNamedComponent(TEXT("CapsuleColider")));
	}
	if (!TotemBase)
	{
		TotemBase = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemBase")));
	}
	if (!TottemLocation)
	{
		TottemLocation = Cast<UArrowComponent>(FindNamedComponent(TEXT("TottemLocation")));
	}
	if (!PiecesA)
	{
		PiecesA = Cast<UArrowComponent>(FindNamedComponent(TEXT("PiecesA")));
	}
	if (!TotemPieceA_A)
	{
		TotemPieceA_A = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemPieceA_A")));
	}
	if (!TotemPieceA_B)
	{
		TotemPieceA_B = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemPieceA_B")));
	}
	if (!TotemPieceA_C)
	{
		TotemPieceA_C = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemPieceA_C")));
	}
	if (!TotemPieceA_D)
	{
		TotemPieceA_D = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemPieceA_D")));
	}
	if (!TotemPieceA_E)
	{
		TotemPieceA_E = Cast<UStaticMeshComponent>(FindNamedComponent(TEXT("TotemPieceA_E")));
	}
	if (!DecalDiscover)
	{
		DecalDiscover = Cast<UDecalComponent>(FindNamedComponent(TEXT("DecalDiscover")));
	}
	if (!PieceMovement)
	{
		PieceMovement = Cast<UTimelineComponent>(FindNamedComponent(TEXT("PieceMovement")));
	}
	if (!ScaleDecalDelta)
	{
		ScaleDecalDelta = Cast<UTimelineComponent>(FindNamedComponent(TEXT("ScaleDecalDelta")));
	}
	if (!IntensityDirectionLight)
	{
		IntensityDirectionLight = Cast<UTimelineComponent>(FindNamedComponent(TEXT("IntensityDirectionLight")));
	}
	if (!DeltaIntenistyBase)
	{
		DeltaIntenistyBase = Cast<UTimelineComponent>(FindNamedComponent(TEXT("DeltaIntenistyBase")));
	}
}

void ALL_Tottem::EnsureBaseMaterialInstance()
{
	if (TottemBaseMAT != nullptr || TotemBase == nullptr)
	{
		return;
	}

	// The construction script may already have assigned a MID to the slot. PIE duplicates
	// that reference but drops the Transient property, so reuse the slot's MID instead of
	// building a MID on top of a MID, which the material system rejects as a parent.
	if (UMaterialInstanceDynamic* ExistingMID = Cast<UMaterialInstanceDynamic>(TotemBase->GetMaterial(0)))
	{
		TottemBaseMAT = ExistingMID;
		return;
	}

	if (UMaterialInterface* BaseMaterial = TotemBase->GetMaterial(0))
	{
		TottemBaseMAT = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		TotemBase->SetMaterial(0, TottemBaseMAT);
	}
}

void ALL_Tottem::BindTimelines()
{
	// The finished event must exist even when the curve is missing: without it the
	// piece movement queue never advances and the totem can never be completed.
	if (PieceMovement)
	{
		FOnTimelineEvent FinishedDelegate;
		FinishedDelegate.BindUFunction(this, FName(TEXT("HandlePieceMovementFinished")));
		PieceMovement->SetTimelineFinishedFunc(FinishedDelegate);
	}

	if (PieceMovementCurve && PieceMovement)
	{
		FOnTimelineFloat UpdateDelegate;
		UpdateDelegate.BindUFunction(this, FName(TEXT("HandlePieceMovementUpdate")));
		PieceMovement->AddInterpFloat(PieceMovementCurve, UpdateDelegate);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::BindTimelines: PieceMovementCurve or PieceMovement missing on %s; the piece movement animation is disabled."), *GetName());
	}

	if (ScaleDecalCurve && ScaleDecalDelta)
	{
		FOnTimelineFloat UpdateDelegate;
		UpdateDelegate.BindUFunction(this, FName(TEXT("HandleScaleDecalUpdate")));
		ScaleDecalDelta->AddInterpFloat(ScaleDecalCurve, UpdateDelegate);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::BindTimelines: ScaleDecalCurve or ScaleDecalDelta missing on %s; the completion decal will not scale."), *GetName());
	}

	if (LightIntensityCurve && IntensityDirectionLight)
	{
		FOnTimelineFloat UpdateDelegate;
		UpdateDelegate.BindUFunction(this, FName(TEXT("HandleLightIntensityUpdate")));
		IntensityDirectionLight->AddInterpFloat(LightIntensityCurve, UpdateDelegate);
	}
	else if (DirectionalLight)
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::BindTimelines: LightIntensityCurve or IntensityDirectionLight missing on %s; the directional light will not ramp."), *GetName());
	}

	if (BaseEmissionCurve && DeltaIntenistyBase)
	{
		FOnTimelineFloat UpdateDelegate;
		UpdateDelegate.BindUFunction(this, FName(TEXT("HandleBaseEmissionUpdate")));
		DeltaIntenistyBase->AddInterpFloat(BaseEmissionCurve, UpdateDelegate);

		FOnTimelineEvent FinishedDelegate;
		FinishedDelegate.BindUFunction(this, FName(TEXT("HandleBaseEmissionFinished")));
		DeltaIntenistyBase->SetTimelineFinishedFunc(FinishedDelegate);

		bBaseEmissionTimelineBound = true;
	}
}

void ALL_Tottem::ConfigureTimelines()
{
	if (PieceMovement)
	{
		PieceMovement->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
		PieceMovement->SetLooping(false);
		PieceMovement->SetPlayRate(1.0f);
		PieceMovement->SetTimelineLength(2.0f);
	}

	if (ScaleDecalDelta)
	{
		ScaleDecalDelta->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
		ScaleDecalDelta->SetLooping(false);
		ScaleDecalDelta->SetPlayRate(1.0f);
		ScaleDecalDelta->SetTimelineLength(3.0f);
	}

	if (IntensityDirectionLight)
	{
		IntensityDirectionLight->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
		IntensityDirectionLight->SetLooping(false);
		IntensityDirectionLight->SetPlayRate(1.0f);
		IntensityDirectionLight->SetTimelineLength(5.0f);
	}

	if (DeltaIntenistyBase)
	{
		DeltaIntenistyBase->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
		DeltaIntenistyBase->SetLooping(false);
		DeltaIntenistyBase->SetPlayRate(1.0f);
		DeltaIntenistyBase->SetTimelineLength(2.0f);
	}
}

void ALL_Tottem::HandleBaseEmissionUpdate(float Alpha)
{
	if (TottemBaseMAT)
	{
		TottemBaseMAT->SetScalarParameterValue(TEXT("EmissionIntensity"), FMath::Lerp(0.0f, 3.0f, Alpha));
	}
}

void ALL_Tottem::TotemDiscoveredEvent()
{
	ResolveComponentMembers();
	EnsureBaseMaterialInstance();

	if (TottemBaseMAT && bBaseEmissionTimelineBound && DeltaIntenistyBase)
	{
		DeltaIntenistyBase->Play();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::TotemDiscoveredEvent: base emission timeline unavailable on %s; continuing discovery without it"), *GetName());
		HandleBaseEmissionFinished();
	}
}

void ALL_Tottem::HandleBaseEmissionFinished()
{
	if (DiscoverTotemWidgetClass)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (PC)
		{
			DiscoverTotemWidget = CreateWidget<UUserWidget>(PC, DiscoverTotemWidgetClass);
			if (DiscoverTotemWidget)
			{
				DiscoverTotemWidget->AddToViewport();
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::HandleBaseEmissionFinished: could not create %s"), *DiscoverTotemWidgetClass->GetName());
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ALL_Tottem::HandleBaseEmissionFinished: no player controller on %s"), *GetName());
		}
	}

	ShowTotemPiecePaths();

	GetWorldTimerManager().SetTimer(ShowPiecesTimerHandle, this, &ALL_Tottem::ActivateFragmentsAndSpawnBeasts, DelayShowPieces, false);
}

void ALL_Tottem::ActivateFragmentsAndSpawnBeasts()
{
	for (const FTottemPieceState& State : TotemPieces)
	{
		if (!State.TotemPice || State.TotemPice->bDelivered)
		{
			continue;
		}

		//A piece restored in the player's hands must not show up in the level again, but it still brings its beast.
		if (State.TotemPice->bTaken || InvokeActorBoolFunction(State.TotemPice, FName(TEXT("Activate")), true))
		{
			if (ALL_GameModeBase* GM = Cast<ALL_GameModeBase>(UGameplayStatics::GetGameMode(GetWorld())))
			{
				GM->SpawnBeast();
			}
		}
	}
}