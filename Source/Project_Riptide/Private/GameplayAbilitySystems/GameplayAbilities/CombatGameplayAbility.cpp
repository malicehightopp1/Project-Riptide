// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayAbilitySystems/AttributeSets/CombatAttributeSet.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"

UCombatGameplayAbility::UCombatGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

bool UCombatGameplayAbility::ApplyDamageToTarget(AActor* TargetActor, float BaseDamage, bool bIsPowerDamage, FGameplayTag AffinityTag)
{
	UAbilitySystemComponent* AttackerASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!AttackerASC || !TargetASC || AttackerASC == TargetASC)
	{
		return false;
	}

	//Dead or mid-dodge = no damage
	if (TargetASC->HasMatchingGameplayTag(CombatTags::State_Dead) || TargetASC->HasMatchingGameplayTag(CombatTags::State_Invulnerable))
	{
		return false;
	}

	const ABaseCharacter* Attacker = Cast<ABaseCharacter>(GetAvatarActorFromActorInfo());
	if (!Attacker || !Attacker->DamageEffect)
	{
		return false;
	}

	if (Attacker->IsA<APlayerCharacter>() == TargetActor->IsA<APlayerCharacter>())
	{
		return false;
	}

	const FGameplayAttribute MultiplierAttribute = bIsPowerDamage ? UCombatAttributeSet::GetPowerDamageMultiplierAttribute() : UCombatAttributeSet::GetWeaponDamageMultiplierAttribute();
	float FinalDamage = BaseDamage * AttackerASC->GetNumericAttribute(MultiplierAttribute);

	if (AffinityTag.IsValid() && AttackerASC->HasMatchingGameplayTag(AffinityTag))
	{
		FinalDamage *= AffinityDamageBonus;
	}

	FGameplayEffectSpecHandle DamageSpec = MakeOutgoingGameplayEffectSpec(Attacker->DamageEffect, GetAbilityLevel());
	if (!DamageSpec.IsValid())
	{
		return false;
	}
	DamageSpec.Data->SetSetByCallerMagnitude(CombatTags::Data_Damage, FinalDamage);
	AttackerASC->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetASC);

	if (StatusEffectOnHit) //THIS IS FOR SETTING the status effect based on per ability
	{
		FGameplayEffectSpecHandle StatusSpec = MakeOutgoingGameplayEffectSpec(StatusEffectOnHit, GetAbilityLevel());
		if (StatusSpec.IsValid())
		{
			AttackerASC->ApplyGameplayEffectSpecToTarget(*StatusSpec.Data.Get(), TargetASC);
		}
	}
	return true;
}