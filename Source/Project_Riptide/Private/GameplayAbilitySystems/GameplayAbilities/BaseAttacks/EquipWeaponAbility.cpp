// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/BaseAttacks/EquipWeaponAbility.h"

#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"

UEquipWeaponAbility::UEquipWeaponAbility()
{
	//Runs when a pickup sends Event.Item.EquipWeapon
	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = CombatTags::Event_Item_EquipWeapon;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);
}

void UEquipWeaponAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ABaseCharacter* Character = Cast<ABaseCharacter>(GetAvatarActorFromActorInfo());
	const UWeaponData* Weapon = TriggerEventData ? Cast<const UWeaponData>(TriggerEventData->OptionalObject.Get()) : nullptr;

	if (Character && Weapon && CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		Character->EquipWeapon(const_cast<UWeaponData*>(Weapon));
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}