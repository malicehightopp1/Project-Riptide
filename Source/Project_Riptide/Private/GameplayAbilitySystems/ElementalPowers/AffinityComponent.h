// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ActiveGameplayEffectHandle.h"
#include "AffinityItemData.h"
#include "AffinityComponent.generated.h"

class UAbilitySystemComponent;
class UAffinityItemData;
class UGameplayEffect;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAffinityChanged, const UAffinityItemData*, NewAffinity);

/**
 * Lives on the player. Owns the ONE active affinity: applies its effects (which grant the
 * Affinity.* tag) and removes them again when a different affinity is applied.
 *
 * Add it to the player Blueprint with Add Component. It is a normal ability-system user,
 * so it needs the player's Ability System Component to exist on the same actor.
 */

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UAffinityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAffinityComponent();

	/** Makes this the active affinity, replacing any current one. Returns false if it couldn't be applied. */
	UFUNCTION(BlueprintCallable, Category = "Affinity")
	bool ApplyAffinity(const UAffinityItemData* Affinity);

	/** Removes the current affinity and everything it applied. */
	UFUNCTION(BlueprintCallable, Category = "Affinity")
	void RemoveCurrentAffinity();

	UFUNCTION(BlueprintPure, Category = "Affinity")
	const UAffinityItemData* GetCurrentAffinityData() const { return CurrentAffinity; }

	UFUNCTION(BlueprintPure, Category = "Affinity")
	bool HasAffinity() const { return CurrentAffinity != nullptr; }

	/** Fires after the affinity changes (NewAffinity is null when it was removed). Good for UI. */
	UPROPERTY(BlueprintAssignable, Category = "Affinity")
	FOnAffinityChanged OnAffinityChanged;

private:
	UAbilitySystemComponent* GetOwnerASC() const;
	void ApplyEffectClass(UAbilitySystemComponent* ASC, TSubclassOf<UGameplayEffect> EffectClass, const UObject* SourceObject);
	void ClearAffinity(bool bBroadcast);

	UPROPERTY(Transient)
	TObjectPtr<const UAffinityItemData> CurrentAffinity;

	TArray<FActiveGameplayEffectHandle> GrantedEffects;
};
