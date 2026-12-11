// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "EquipWeaponAbility.generated.h"

/**
 * 
 */
UCLASS()
class UEquipWeaponAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
public:
	UEquipWeaponAbility();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

};
