// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableItemData.h"
#include "GameplayTagContainer.h"
#include "AffinityItemData.generated.h"

class UCombatGameplayAbility;
class UGameplayEffect;
class UTexture2D;

/**
 * One power (ability) that an affinity grants. The UI reads a list of these to draw its ability icons,
 * so everything the UI needs to show a power lives here.
 *
 * The input that triggers the power is NOT set here. It is the "Input Tag" on the ability itself
 * (UCombatGameplayAbility::InputTag), which is what the ability system matches against.
 */

USTRUCT(BlueprintType)
struct FPowerAbilityEntry
{
	GENERATED_BODY()

	/** The ability to grant. Uses the same base class as ABaseCharacter::StartupAbilities. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Power")
	TSubclassOf<UCombatGameplayAbility> Ability;

	/** Name shown in the UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Power")
	FText DisplayName;

	/** Icon shown in the UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UTexture2D> Icon;
};

/**
 * A consumable that grants an elemental affinity (Fire, Water, Wind, Lightning, Earth).
 * One asset per affinity: DA_Affinity_Fire, DA_Affinity_Water, ...
 */

UCLASS(BlueprintType)
class UAffinityItemData : public UConsumableItemData
{
	GENERATED_BODY()

public:
	/** One of the Affinity.* tags (Affinity.Fire, Affinity.Water, ...). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Affinity", meta = (Categories = "Affinity"))
	FGameplayTag AffinityTag;

	/**
	 * Infinite-duration Gameplay Effects applied while this affinity is active, and removed
	 * when it's swapped out. The first one should grant the matching Affinity.* tag.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Affinity")
	TArray<TSubclassOf<UGameplayEffect>> PassiveEffects;

	/**
	 * The powers this affinity grants, in the order the UI should show them.
	 * Kept separate from the character's Startup Abilities on purpose.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Powers")
	TArray<FPowerAbilityEntry> PowerAbilities;

	/** Consuming an affinity sends Event.Item.ConsumeAffinity. */
	virtual FGameplayTag GetUseEventTag() const override;
};
