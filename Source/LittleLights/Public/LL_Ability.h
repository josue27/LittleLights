// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LL_AbilityComponent.h"

#include "LL_Ability.generated.h"

/**
 * 
 */
class USoundBase;
UCLASS(Blueprintable)
class LITTLELIGHTS_API ULL_Ability : public UObject
{
	GENERATED_BODY()

public:

	
	
	UPROPERTY(EditDefaultsOnly,Category="Ability")
	bool bTick;
	UPROPERTY(EditDefaultsOnly,Category="Ability")
	FName AbilityName;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	float RemainingActionTime;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	USoundBase* CorrectSoundCue;

	UFUNCTION(BlueprintNativeEvent,Category="Ability")
	void StartAbility(AActor* Instigator, AActor* SecondActor =nullptr);
	
	UFUNCTION(BlueprintNativeEvent,Category="Ability")
	void StopAbility(AActor* Instigator,AActor* SecondActor =nullptr);

	UFUNCTION(BlueprintNativeEvent,Category="Ability")
	bool CanStart(AActor* Instigator);

	UFUNCTION(BlueprintCallable,Category="Ability")
	bool IsRunning();

	UFUNCTION(BlueprintNativeEvent,Category="Ability")
	void CorrectKeyPressed();

	UFUNCTION(BlueprintNativeEvent,Category="Ability")
	void InCorrectKeyPressed();
	
	UFUNCTION(BlueprintCallable,Category="Ability Tags")
	ULL_AbilityComponent* GetOwningComponent();

	UFUNCTION()
	virtual void Initialize(ULL_AbilityComponent* AbilityComp);

	UFUNCTION(BlueprintCallable)
	UWorld* GetWorld() const override;

	UFUNCTION(BlueprintNativeEvent,Category="Abilit Tags")
	void Update(float DeltaTime);
	virtual void Update_Implementation(float DeltaTime);

	/**
	 * Plain virtual tick called by ULL_AbilityComponent every frame while the ability ticks.
	 * Not a UFUNCTION, so a Blueprint override of Update() cannot bypass native logic.
	 */
	virtual void NativeTick(float DeltaTime);

	/**
	 * Native lifecycle hooks called by ULL_AbilityComponent after StartAbility/StopAbility.
	 * Plain virtuals: Blueprint cannot override them, so C++ side effects always run even
	 * when a Blueprint child overrides the BlueprintNativeEvent StartAbility/StopAbility.
	 */
	virtual void OnAbilityStarted(AActor* Instigator, AActor* SecondActor = nullptr);
	virtual void OnAbilityStopped(AActor* Instigator, AActor* SecondActor = nullptr);
	bool IsNativeActive() const { return bNativeActive; }

	protected:

	/** True between OnAbilityStarted and OnAbilityStopped, independent from Blueprint state. */
	bool bNativeActive = false;

	/**The ability currently running?*/
	UPROPERTY()
	bool bIsRunning;

	UPROPERTY()
	bool bFailed;
	
	UPROPERTY(BlueprintReadOnly)
	ULL_AbilityComponent* AbilityComponent;
	
	UPROPERTY(EditDefaultsOnly, Category = "LL Ability | Tags")
		FGameplayTagContainer GrantsTags;//add tags when using this ability
	UPROPERTY(EditDefaultsOnly, Category = "LL Ability | Tags")
		FGameplayTagContainer BlockedTags;//tags that blocks this ability


};
