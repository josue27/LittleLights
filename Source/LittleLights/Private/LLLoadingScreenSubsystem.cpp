// Fill out your copyright notice in the Description page of Project Settings.


#include "LLLoadingScreenSubsystem.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LevelStreaming.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LLLoadingScreen"

namespace
{
	/** A very short load would otherwise look like a flash. */
	constexpr double MinSecondsShown = 0.75;
	constexpr double FadeSeconds = 0.35;
	/** The player must never be left on the loading screen, even if a sublevel cannot be loaded. */
	constexpr double MaxSecondsAfterMapLoad = 15.0;
	/** Triggers around the player ask for their sublevels one or two frames after the level starts. */
	constexpr int32 ReadyFramesNeeded = 5;
	constexpr int32 LoadingScreenZOrder = 10000;
}

/** Same look as the selected option of the main menu: glowing cyan text with a rune on its left. */
class SLLLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLLLoadingScreen) {}
		SLATE_ARGUMENT(UTexture2D*, Rune)
		SLATE_ARGUMENT(UTexture2D*, Glow)
		SLATE_ARGUMENT(UFont*, Font)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		RuneBrush = FSlateImageBrush(InArgs._Rune, FVector2D(87.0, 87.0));
		GlowBrush = FSlateImageBrush(InArgs._Glow, FVector2D(420.0, 105.0));
		StartTime = FPlatformTime::Seconds();

		FSlateFontInfo TextStyle(InArgs._Font, 30, TEXT("Default"));
		TextStyle.LetterSpacing = 147;
		TextStyle.OutlineSettings = FFontOutlineSettings(1, FLinearColor(0.020289f, 0.552011f, 1.0f, 0.55f));

		ChildSlot
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor::Black)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SImage)
					.Image(&RuneBrush)
					.ColorAndOpacity(this, &SLLLoadingScreen::GetPulseColor)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(SImage)
						.Image(&GlowBrush)
						.ColorAndOpacity(this, &SLLLoadingScreen::GetPulseColor)
					]
					+ SOverlay::Slot()
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Loading", "LOADING"))
						.Font(TextStyle)
						.ColorAndOpacity(FLinearColor(0.391572f, 0.879622f, 1.0f))
					]
				]
			]
		];
	}

private:
	FSlateColor GetPulseColor() const
	{
		//Starts at full brightness, which is what stays on screen while the map load blocks the game.
		const double Seconds = FPlatformTime::Seconds() - StartTime;
		return FLinearColor(1.0f, 1.0f, 1.0f, 0.7f + 0.3f * static_cast<float>(FMath::Cos(Seconds * 4.0)));
	}

	FSlateImageBrush RuneBrush = FSlateImageBrush(NAME_None, FVector2D::ZeroVector);
	FSlateImageBrush GlowBrush = FSlateImageBrush(NAME_None, FVector2D::ZeroVector);
	double StartTime = 0.0;
};

ULLLoadingScreenSubsystem::ULLLoadingScreenSubsystem()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> RuneFinder(TEXT("/Game/UIX/MainMenu/Runes/T_MenuRune_Continue"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> GlowFinder(TEXT("/Game/UIX/MainMenu/Runes/T_MenuGlow"));
	static ConstructorHelpers::FObjectFinder<UFont> FontFinder(TEXT("/Game/UIX/Assets2D/Fonts/Spartan-Medium_Font"));
	RuneTexture = RuneFinder.Object;
	GlowTexture = GlowFinder.Object;
	TextFont = FontFinder.Object;
}

bool ULLLoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void ULLLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::OnPreLoadMap);
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ThisClass::OnWorldInitializedActors);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::OnPostLoadMap);
}

void ULLLoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	HideLoadingScreen();

	Super::Deinitialize();
}

void ULLLoadingScreenSubsystem::OnPreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	//No current world means the game is still starting, before the first map.
	if (WorldContext.OwningGameInstance == GetGameInstance() && WorldContext.World())
	{
		ShowLoadingScreen();
	}
}

void ULLLoadingScreenSubsystem::OnWorldInitializedActors(const FActorsInitializedParams& Params)
{
	//Last step before BeginPlay: the intro, the dialogues and the save restore all start after this.
	if (IsOwnGameWorld(Params.World) && HasPendingSublevels(Params.World))
	{
		Params.World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	}
}

void ULLLoadingScreenSubsystem::OnPostLoadMap(UWorld* LoadedWorld)
{
	if (!LoadingWidget.IsValid())
	{
		return;
	}

	if (!LoadedWorld)
	{
		//The map could not be loaded.
		HideLoadingScreen();
		return;
	}

	if (IsOwnGameWorld(LoadedWorld))
	{
		WaitingWorld = LoadedWorld;
		MapLoadedTime = FPlatformTime::Seconds();
		ReadyFrames = 0;
		if (!TickerHandle.IsValid())
		{
			TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickLoadingScreen));
		}
	}
}

bool ULLLoadingScreenSubsystem::TickLoadingScreen(float DeltaTime)
{
	const double Now = FPlatformTime::Seconds();

	if (FadeStartTime > 0.0)
	{
		const float Alpha = static_cast<float>((Now - FadeStartTime) / FadeSeconds);
		if (Alpha < 1.0f && LoadingWidget.IsValid())
		{
			LoadingWidget->SetRenderOpacity(1.0f - Alpha);
			return true;
		}
		HideLoadingScreen();
		return false;
	}

	UWorld* World = WaitingWorld.Get();
	const bool bTimedOut = Now - MapLoadedTime > MaxSecondsAfterMapLoad;
	if (World && !bTimedOut && HasPendingSublevels(World))
	{
		//Continuing a game can place the player inside a trigger that asks for another sublevel.
		ReadyFrames = 0;
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		return true;
	}

	++ReadyFrames;
	if (bTimedOut || (ReadyFrames >= ReadyFramesNeeded && Now - ShownTime >= MinSecondsShown))
	{
		if (bTimedOut)
		{
			UE_LOG(LogTemp, Warning, TEXT("Loading screen: gave up waiting for the sublevels"));
		}
		if (LoadingWidget.IsValid())
		{
			LoadingWidget->SetVisibility(EVisibility::HitTestInvisible);
		}
		FadeStartTime = Now;
	}
	return true;
}

void ULLLoadingScreenSubsystem::ShowLoadingScreen()
{
	//A new map change can start while the previous screen is still fading out.
	HideLoadingScreen();

	UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
	if (!Viewport || !FSlateApplication::IsInitialized())
	{
		return;
	}

	LoadingWidget = SNew(SLLLoadingScreen)
		.Rune(RuneTexture)
		.Glow(GlowTexture)
		.Font(TextFont);
	ShownTime = FPlatformTime::Seconds();
	Viewport->AddViewportWidgetContent(LoadingWidget.ToSharedRef(), LoadingScreenZOrder);

	//Loading the map blocks the game thread, so the screen has to be drawn now.
	FSlateApplication::Get().Tick();
}

void ULLLoadingScreenSubsystem::HideLoadingScreen()
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	if (LoadingWidget.IsValid())
	{
		if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
		{
			Viewport->RemoveViewportWidgetContent(LoadingWidget.ToSharedRef());
		}
		LoadingWidget.Reset();
	}

	WaitingWorld.Reset();
	FadeStartTime = 0.0;
	ReadyFrames = 0;
}

bool ULLLoadingScreenSubsystem::IsOwnGameWorld(const UWorld* World) const
{
	return World && World->IsGameWorld() && World->GetGameInstance() == GetGameInstance();
}

bool ULLLoadingScreenSubsystem::HasPendingSublevels(const UWorld* World)
{
	for (const ULevelStreaming* Sublevel : World->GetStreamingLevels())
	{
		if (IsSublevelPending(Sublevel))
		{
			return true;
		}
	}
	return false;
}

bool ULLLoadingScreenSubsystem::IsSublevelPending(const ULevelStreaming* Sublevel)
{
	return Sublevel
		&& Sublevel->ShouldBeLoaded()
		&& Sublevel->ShouldBeVisible()
		&& !Sublevel->IsLevelVisible()
		&& Sublevel->GetLevelStreamingState() != ELevelStreamingState::FailedToLoad;
}

#undef LOCTEXT_NAMESPACE
