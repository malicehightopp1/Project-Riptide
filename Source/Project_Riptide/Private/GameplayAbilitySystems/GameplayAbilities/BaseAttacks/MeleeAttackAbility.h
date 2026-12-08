// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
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

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	UPROPERTY(EditDefaultsOnly, Category = "Attack|Combo") TArray<FName> ComboSections;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Combo") float ComboStepBonus = 0.25f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") float HitStopDuration = 0.06f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") TSubclassOf<class UCameraShakeBase> HitCameraShake;

	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
private:
	UFUNCTION() void OnMontageFinished();
	UFUNCTION() void OnMontageCancelled();
	UFUNCTION() void OnHitEvent(FGameplayEventData Payload);
	
	//combo
	int32 QueuedComboIndex = 0;
	int32 GetCurrentComboIndex() const;
};
