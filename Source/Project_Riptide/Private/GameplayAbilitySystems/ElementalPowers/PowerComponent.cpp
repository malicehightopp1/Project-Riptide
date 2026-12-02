// Fill out your copyright notice in the Description page of Project Settings.

#include "GameplayAbilitySystems/ElementalPowers/PowerComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityItemData.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"

UPowerComponent::UPowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}


void UPowerComponent::BeginPlay()
{
	Super::BeginPlay();

	UAffinityComponent* Affinity = GetOwner() ? GetOwner()->FindComponentByClass<UAffinityComponent>() : nullptr;
	if (!Affinity)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Powers] %s has a PowerComponent but no AffinityComponent, so no powers will be granted."),
			*GetNameSafe(GetOwner()));
		return;
	}

	Affinity->OnAffinityChanged.AddDynamic(this, &UPowerComponent::HandleAffinityChanged);

	// Pick up an affinity that is already active (normally there is none at the start).
	if (Affinity->HasAffinity())
	{
		HandleAffinityChanged(Affinity->GetCurrentAffinityData());
	}
}

UAbilitySystemComponent* UPowerComponent::GetOwnerASC() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

void UPowerComponent::ClearPowers()
{
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		for (const FGameplayAbilitySpecHandle& Handle : GrantedAbilities)
		{
			ASC->ClearAbility(Handle); // cancels the ability if it is running, then removes it
		}
	}
	GrantedAbilities.Reset();
	CurrentPowers.Reset();
}

void UPowerComponent::HandleAffinityChanged(const UAffinityItemData* NewAffinity)
{
	// The previous affinity's powers always go first, so a swap never leaves old powers behind.
	ClearPowers();

	UAbilitySystemComponent* ASC = GetOwnerASC();
	FString MissingInput;

	if (NewAffinity && ASC)
	{
		for (const FPowerAbilityEntry& Entry : NewAffinity->PowerAbilities)
		{
			if (!Entry.Ability)
			{
				continue;
			}

			// Same way ABaseCharacter grants its StartupAbilities: level 1, no input ID (input is by tag).
			GrantedAbilities.Add(ASC->GiveAbility(FGameplayAbilitySpec(Entry.Ability, 1, INDEX_NONE, GetOwner())));
			CurrentPowers.Add(Entry);

			// The ability system finds a power by the Input Tag on the ability. Warn if it was left empty.
			const UCombatGameplayAbility* AbilityDefaults = Entry.Ability.GetDefaultObject();
			if (AbilityDefaults && !AbilityDefaults->InputTag.IsValid())
			{
				MissingInput += FString::Printf(TEXT(" %s"), *GetNameSafe(Entry.Ability));
			}
		}
	}

	OnPowersChanged.Broadcast();

	// TEMP (testing aid)
	if (GEngine)
	{
		FString Names;
		for (const FPowerAbilityEntry& Entry : CurrentPowers)
		{
			if (!Names.IsEmpty())
			{
				Names += TEXT(", ");
			}
			Names += Entry.DisplayName.IsEmpty() ? GetNameSafe(Entry.Ability) : Entry.DisplayName.ToString();
		}

		FString Message = FString::Printf(TEXT("Powers: %s"), Names.IsEmpty() ? TEXT("none") : *Names);
		if (!MissingInput.IsEmpty())
		{
			Message += FString::Printf(TEXT("| WARNING: no Input Tag set on:%s"), *MissingInput);
		}
		GEngine->AddOnScreenDebugMessage(-1, 6.f, MissingInput.IsEmpty() ? FColor::Green : FColor::Yellow, Message);
	}
}
