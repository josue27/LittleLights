// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LLLoadingScreenSubsystem.generated.h"

class SWidget;
class ULevelStreaming;
class UFont;
class UTexture2D;
struct FActorsInitializedParams;
struct FWorldContext;

/**
 * Covers every map change with a loading screen and makes sure the sublevels the map
 * starts with are loaded and visible before any actor begins play.
 *
 * The engine only waits for "Always Loaded" sublevels. The ones using the "Blueprint"
 * streaming method with Initially Loaded/Visible keep loading after the level has started.
 */
UCLASS()
class LITTLELIGHTS_API ULLLoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	ULLLoadingScreenSubsystem();

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "LL | Loading")
	bool IsLoadingScreenVisible() const { return LoadingWidget.IsValid(); }

private:
	void OnPreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	void OnWorldInitializedActors(const FActorsInitializedParams& Params);
	void OnPostLoadMap(UWorld* LoadedWorld);
	bool TickLoadingScreen(float DeltaTime);

	void ShowLoadingScreen();
	void HideLoadingScreen();

	bool IsOwnGameWorld(const UWorld* World) const;
	static bool HasPendingSublevels(const UWorld* World);
	static bool IsSublevelPending(const ULevelStreaming* Sublevel);

	UPROPERTY()
	TObjectPtr<UTexture2D> RuneTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> GlowTexture;

	UPROPERTY()
	TObjectPtr<UFont> TextFont;

	TSharedPtr<SWidget> LoadingWidget;
	TWeakObjectPtr<UWorld> WaitingWorld;
	FTSTicker::FDelegateHandle TickerHandle;

	double ShownTime = 0.0;
	double MapLoadedTime = 0.0;
	/** Zero until the screen starts to fade out. */
	double FadeStartTime = 0.0;
	/** Consecutive frames in which nothing was left to load. */
	int32 ReadyFrames = 0;
};
