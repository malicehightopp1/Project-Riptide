// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "FlaskAbility.generated.h"

UCLASS()
class UFlaskAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Flask") TObjectPtr<UAnimMontage> DrinkMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = "Flask") TSubclassOf<UGameplayEffect> RestoreEffect;
	
	//Restore amount = this attribute x RestorePercent (MaxHealth or MaxMana)
	UPROPERTY(EditDefaultsOnly, Category = "Flask") FGameplayAttribute MaxAttribute;
	UPROPERTY(EditDefaultsOnly, Category = "Flask", meta = (ClampMin = "0", ClampMax = "1")) float RestorePercent = 0.4f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Flask") float RestoreDelay = 0.6f;
	//Walk speed while drinking 
	UPROPERTY(EditDefaultsOnly, Category = "Flask") float DrinkWalkSpeed = 150.0f;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION() void OnRestore();
	UFUNCTION() void OnDrinkFinished();
	UFUNCTION() void OnDrinkInterrupted();

	float SavedWalkSpeed = 0.0f;
	bool bRestored = false;
};
