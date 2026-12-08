// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "MeleeAttackAbility.generated.h"

/**
 * 
 */
UCLASS()
class UMeleeAttackAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Attack") TObjectPtr<UAnimMontage> AttackMontage;
	UPROPERTY(EditDefaultsOnly, Category = "Attack") float BaseDamage = 20.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack") float PlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack|Combo") TArray<TObjectPtr<UAnimMontage>> ComboFollowUps;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Combo") float ComboStepBonus = 0.25f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Combo") float MinTimeBetweenChains = 0.2f;

	//Freeze frames on hit
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") float HitStopDuration = 0.06f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") TSubclassOf<class UCameraShakeBase> HitCameraShake;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

private:
	void PlaySwing(UAnimMontage* Montage);

	UFUNCTION() void OnMontageFinished();
	UFUNCTION() void OnMontageCancelled();
	UFUNCTION() void OnHitEvent(FGameplayEventData Payload);

	UPROPERTY() TObjectPtr<UAbilityTask_PlayMontageAndWait> CurrentSwingTask;
	int32 ComboIndex = 0;    
	float LastChainTime = -100.0f;
};
