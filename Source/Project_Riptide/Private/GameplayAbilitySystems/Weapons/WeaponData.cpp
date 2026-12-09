// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Weapons/WeaponData.h"

#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"


FGameplayTag UWeaponData::GetUseEventTag() const
{
	return CombatTags::Event_Item_EquipWeapon;
}
