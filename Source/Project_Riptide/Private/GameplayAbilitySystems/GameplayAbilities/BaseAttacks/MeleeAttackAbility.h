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

	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") float HitStopDuration = 0.06f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feel") TSubclassOf<class UCameraShakeBase> HitCameraShake;

	//----------------------------------------------------------------------------------//
	//									Movement during attacks
	//----------------------------------------------------------------------------------//
	
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Movement") bool bAimSwings = true;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Movement") float SoftTargetRange = 400.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Movement") float LungeDistance = 120.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Movement") float LungeDuration = 0.15f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Movement") float LungeStopDistance = 110.0f;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

private:
	void PlaySwing(UAnimMontage* Montage);
	void AimAndLunge();

	UFUNCTION() void OnMontageFinished();
	UFUNCTION() void OnMontageCancelled();
	UFUNCTION() void OnHitEvent(FGameplayEventData Payload);

	UPROPERTY() TObjectPtr<UAbilityTask_PlayMontageAndWait> CurrentSwingTask;
	int32 ComboIndex = 0;    
	float LastChainTime = -100.0f;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Weapon") bool bUseEquippedWeapon = false;
	
private:
	void ResolveMoveset();
	
	UPROPERTY() TObjectPtr<UAnimMontage> ActiveFirstSwing;
	UPROPERTY() TArray<TObjectPtr<UAnimMontage>> ActiveFollowUps;
	
	float ActiveDamage = 0.0f;
	float ActivePlayRate = 1.0f;
};
