// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LL_Ability.h"
#include "LL_Sprint_Ability.generated.h"

/**
 * 
 */
UCLASS()
class LITTLELIGHTS_API ULL_Sprint_Ability : public ULL_Ability
{
	GENERATED_BODY()
public:
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "LL Ability ")
	float MaxStamine = 8.f;

	/** MaxWalkSpeed applied to the player while this ability is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Ability|Sprint")
	float SprintSpeed = 700.f;

	/** Current stamina, drained while sprinting and recovered while idle. Initialized to MaxStamine. */
	UPROPERTY(BlueprintReadOnly, Category = "LL Ability|Sprint")
	float CurrentStamina = 0.f;

	/** Stamina recovered per second while not sprinting (BP default was 0.4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Ability|Sprint")
	float StaminaRecoveryRate = 0.4f;

	/** Legacy VelocidadMovimiento used while sprinting (BP default was 55). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Ability|Sprint")
	float SprintAnimVelocity = 55.f;

	/** Legacy VelocidadMovimiento used while walking (BP default was 30). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LL Ability|Sprint")
	float WalkAnimVelocity = 30.f;

	/** Called by ULL_AbilityComponent when the ability object is created. Sends the initial UI update. */
	virtual void Initialize(ULL_AbilityComponent* AbilityComp) override;

	virtual void OnAbilityStarted(AActor* Instigator, AActor* SecondActor = nullptr) override;
	virtual void OnAbilityStopped(AActor* Instigator, AActor* SecondActor = nullptr) override;

	/** Drains/recoveres stamina and broadcasts OnStamineChanged. Ticked natively by ULL_AbilityComponent. */
	virtual void NativeTick(float DeltaTime) override;

	/** 0..1 stamina ratio for UI bars. */
	UFUNCTION(BlueprintPure, Category = "LL Ability|Sprint")
	float GetStaminaPercent() const;

	/** Sends CurrentStamina through OnStamineChanged. Callable from UI after binding the delegate. */
	UFUNCTION(BlueprintCallable, Category = "LL Ability|Sprint")
	void BroadcastStamina();

private:
	void EnsureStaminaInitialized();
	bool bStaminaInitialized = false;

};
