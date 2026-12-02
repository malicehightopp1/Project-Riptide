// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "ConsumeAffinityAbility.generated.h"

/**
 * Runs when the Event.Item.ConsumeAffinity Gameplay Event arrives (sent by AConsumablePickup
 * once the player finishes holding E). Reads the affinity asset from the event and applies it
 * through the player's UAffinityComponent.
 *
 * Derives from UCombatGameplayAbility so it can sit in ABaseCharacter::StartupAbilities.
 * Later phases add the attack lockout, invulnerability and camera sequence here.
 */

UCLASS()
class UConsumeAffinityAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
public:
	UConsumeAffinityAbility();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

};
