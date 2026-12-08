// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/AbilitySystemComponent/CombatAbilitysystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"

void UCombatAbilitysystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[INPUT] Pressed %s"), *InputTag.ToString());

	//Collect first, activate after - activating can change the ability list mid-loop
	TArray<FGameplayAbilitySpecHandle> AbilitiesToActivate;
	bool bFoundAbility = false;
	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		const UCombatGameplayAbility* CombatAbility = Cast<UCombatGameplayAbility>(Spec.Ability);
		if (!CombatAbility || !CombatAbility->InputTag.MatchesTagExact(InputTag)) continue;

		bFoundAbility = true; 
		AbilitySpecInputPressed(Spec); //lets an already-running ability know input was pressed
		if (!Spec.IsActive())
		{
			AbilitiesToActivate.Add(Spec.Handle);
		}
	}

	if (!bFoundAbility)
	{
		UE_LOG(LogTemp, Error, TEXT("[INPUT] No granted ability has Input Tag %s"), *InputTag.ToString());
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilitiesToActivate)
	{
		if (!TryActivateAbility(Handle)) 
		{
			const FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(Handle);
			UE_LOG(LogTemp, Error, TEXT("[INPUT] %s was BLOCKED (cost, cooldown or tags)"), Spec ? *GetNameSafe(Spec->Ability) : TEXT("?"));
		}
	}
}

void UCombatAbilitysystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		const UCombatGameplayAbility* CombatAbility = Cast<UCombatGameplayAbility>(Spec.Ability);
		if (CombatAbility && CombatAbility->InputTag.MatchesTagExact(InputTag))
		{
			AbilitySpecInputReleased(Spec); //for charge/hold abilities later
		}
	}
}