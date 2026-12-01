// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ConsumeAffinityAbility.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityItemData.h"

#include "Engine/Engine.h"

UConsumeAffinityAbility::UConsumeAffinityAbility() : UCombatGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UConsumeAffinityAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// The pickup puts the affinity asset in the event's OptionalObject.
	const UAffinityItemData* AffinityData = TriggerEventData
		? Cast<const UAffinityItemData>(TriggerEventData->OptionalObject)
		: nullptr;

	AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UAffinityComponent* AffinityComp = Avatar ? Avatar->FindComponentByClass<UAffinityComponent>() : nullptr;

	if (!AffinityData || !AffinityComp || !AffinityComp->ApplyAffinity(AffinityData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Consumable] Consume ability ran but couldn't apply. Item: %s, AffinityComponent: %s"),
			*GetNameSafe(AffinityData), AffinityComp ? TEXT("present") : TEXT("MISSING"));

		// TEMP (testing aid)
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Red,
				TEXT("Consume ability ran but couldn't apply the affinity. Does the player Blueprint have an AffinityComponent, and is the item an AffinityConsumableData?"));
		}

		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
