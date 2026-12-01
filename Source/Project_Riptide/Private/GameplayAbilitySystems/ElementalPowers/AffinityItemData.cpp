// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/AffinityItemData.h"
#include "ConsumableGameplayTags.h"

FGameplayTag UAffinityItemData::GetUseEventTag() const
{
	return ConsumableTags::Event_Item_ConsumeAffinity.GetTag();
}
