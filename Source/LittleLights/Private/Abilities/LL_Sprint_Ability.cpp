// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/LL_Sprint_Ability.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "PlayerCharacter.h"

void ULL_Sprint_Ability::EnsureStaminaInitialized()
{
	if (!bStaminaInitialized)
	{
		CurrentStamina = MaxStamine;
		bStaminaInitialized = true;
		
	}
}

void ULL_Sprint_Ability::Initialize(ULL_AbilityComponent* AbilityComp)
{
	Super::Initialize(AbilityComp);

	// Seed UI at game start (HUD may bind after this; Update also broadcasts every tick).
	EnsureStaminaInitialized();
	BroadcastStamina();
}

void ULL_Sprint_Ability::BroadcastStamina()
{
	EnsureStaminaInitialized();

	if (ULL_AbilityComponent* Comp = GetOwningComponent())
	{
		Comp->OnStamineChanged.Broadcast(Comp->GetOwner(), CurrentStamina, 0.f);
	}
}

void ULL_Sprint_Ability::OnAbilityStarted(AActor* Instigator, AActor* SecondActor)
{
	Super::OnAbilityStarted(Instigator, SecondActor);

	EnsureStaminaInitialized();
	BroadcastStamina();

	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Instigator))
	{
		const bool bCanRun = Player->bInfiniteSprint || CurrentStamina > 0.f;
		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = bCanRun ? SprintSpeed : Player->WalkSpeed;
		}
	}
}

void ULL_Sprint_Ability::OnAbilityStopped(AActor* Instigator, AActor* SecondActor)
{
	Super::OnAbilityStopped(Instigator, SecondActor);

	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Instigator))
	{
		Player->ResetWalkSpeed();
		Player->VelocidadMovimiento = WalkAnimVelocity;
	}
}

float ULL_Sprint_Ability::GetStaminaPercent() const
{
	return MaxStamine > 0.f ? FMath::Clamp(CurrentStamina / MaxStamine, 0.f, 1.f) : 0.f;
}

void ULL_Sprint_Ability::NativeTick(float DeltaTime)
{
	ULL_AbilityComponent* Comp = GetOwningComponent();
	APlayerCharacter* Player = Comp ? Cast<APlayerCharacter>(Comp->GetOwner()) : nullptr;
	if (!Player)
	{
		return;
	}

	EnsureStaminaInitialized();

	if (IsNativeActive())
	{
		// Sprinting: drain stamina (BP used 1 stamina per second).
		CurrentStamina = FMath::Clamp(CurrentStamina - DeltaTime, 0.f, MaxStamine);
		Comp->OnStamineChanged.Broadcast(Player, CurrentStamina, -DeltaTime);

		// With no stamina left the player keeps holding sprint but moves at walk speed.
		const bool bCanRun = Player->bInfiniteSprint || CurrentStamina > 0.f;
		Player->VelocidadMovimiento = bCanRun ? SprintAnimVelocity : WalkAnimVelocity;

		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = bCanRun ? SprintSpeed : Player->WalkSpeed;
		}
	}
	else
	{
		// Idle: recover stamina and keep legacy velocity in sync.
		const float StaminaDelta = DeltaTime * StaminaRecoveryRate;
		CurrentStamina = FMath::Clamp(CurrentStamina + StaminaDelta, 0.f, MaxStamine);
		Comp->OnStamineChanged.Broadcast(Player, CurrentStamina, StaminaDelta);

		Player->VelocidadMovimiento = WalkAnimVelocity;
	}

	// Keep the legacy player copies in sync for existing UI/debug HUD.
	Player->Stamine = MaxStamine;
	Player->CurrentStamine = CurrentStamina;
}
