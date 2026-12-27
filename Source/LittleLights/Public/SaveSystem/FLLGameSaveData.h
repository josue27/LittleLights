#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Tottem_Piece.h"
#include "FLLGameSaveData.generated.h"


UENUM(BlueprintType)
enum class ELLMapsIndexEntry : uint8
{
	TutorialA,
	TutorialB,
	TutorialC,//Entrance golem base
	Lobby,//Golem base
	Level1,//Totem A
	Level2,//Totem B
	Level3,//Totem C
	LAST
};

USTRUCT(BlueprintType)
struct FLLMapListInfo : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly,EditAnywhere)
	ELLMapsIndexEntry MapID = ELLMapsIndexEntry::TutorialA;
	
	UPROPERTY(BlueprintReadOnly,EditAnywhere)
	TSoftObjectPtr<UWorld> Map;

	
};

ENUM_RANGE_BY_VALUES(ELLMapsIndexEntry,ELLMapsIndexEntry::TutorialA,ELLMapsIndexEntry::Level3);

USTRUCT(BlueprintType)
struct FLLGameSaveData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	ELLMapsIndexEntry LevelsCompleted ;//Witch level user has completed

	//Totems the user has completed, in any order. LevelsCompleted only holds the last one.
	UPROPERTY(BlueprintReadWrite)
	TArray<ELLMapsIndexEntry> CompletedTotems;
	
	UPROPERTY(BlueprintReadWrite)
	ELLMapsIndexEntry InLevel = ELLMapsIndexEntry::TutorialA;//Witch level should we load;

	//The initial movement the character makes, if completed we should not trigger this and tell the GM of the level
	UPROPERTY(BlueprintReadWrite)
	bool InitialEntranceCompleted;

	UPROPERTY(BlueprintReadWrite)
	FVector PlayerLocation;

	//Progreso medio nivel: piezas entregadas en el nivel en curso
	UPROPERTY(BlueprintReadWrite)
	TArray<TottemPieceType> DeliveredPieces;

	//Piezas en mano (recogidas, aun no entregadas)
	UPROPERTY(BlueprintReadWrite)
	TArray<TottemPieceType> CarriedPieces;

	//true cuando hay un nivel en curso que reanudar
	UPROPERTY(BlueprintReadWrite)
	bool bHasMidLevelProgress = false;

	//Nivel al que pertenece el progreso medio nivel. Evita reanudar progreso
	//de otro nivel o de una partida anterior que quedo en memoria.
	UPROPERTY(BlueprintReadWrite)
	ELLMapsIndexEntry MidLevelProgressLevel = ELLMapsIndexEntry::TutorialA;

	//Orbe: luz restante normalizada 0..1 (para reanudar)
	UPROPERTY(BlueprintReadWrite)
	float OrbRemainingDelta = 1.0f;

	//Orbe: decay en curso (para reanudar y mostrar status en WBP)
	UPROPERTY(BlueprintReadWrite)
	bool bOrbDecaying = false;

	//Antorcha encendida
	UPROPERTY(BlueprintReadWrite)
	bool bTorchLit = false;

	//Totem descubierto en el nivel en curso
	UPROPERTY(BlueprintReadWrite)
	bool bTotemDiscovered = false;

	FLLGameSaveData()
	{
		LevelsCompleted = ELLMapsIndexEntry::TutorialA;
		CompletedTotems.Empty();
		InLevel = ELLMapsIndexEntry::TutorialA;
		InitialEntranceCompleted = false;
		PlayerLocation = FVector::Zero();
		DeliveredPieces.Empty();
		CarriedPieces.Empty();
		bHasMidLevelProgress = false;
		MidLevelProgressLevel = ELLMapsIndexEntry::TutorialA;
		OrbRemainingDelta = 1.0f;
		bOrbDecaying = false;
		bTorchLit = false;
		bTotemDiscovered = false;
	}
};