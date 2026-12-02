// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "AffinityItemData.h"
#include "PowerComponent.generated.h"

class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPowersChanged);

/**
 * Lives on the player, next to the AffinityComponent. Whenever the affinity changes it removes
 * the old affinity's powers and grants the new one's (its "Power Abilities" list).
 *
 * The UI reads GetCurrentPowers() and redraws on OnPowersChanged.
 * Each ability is triggered by the Input Tag set on the ability itself.
 */

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UPowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UPowerComponent();
	
	/** The powers the player has right now, in display order. Empty when there's no affinity. */
	UFUNCTION(BlueprintPure, Category = "Powers")
	TArray<FPowerAbilityEntry> GetCurrentPowers() const { return CurrentPowers; }

	/** Fires after powers are granted or removed. Redraw the ability icons here. */
	UPROPERTY(BlueprintAssignable, Category = "Powers")
	FOnPowersChanged OnPowersChanged;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleAffinityChanged(const UAffinityItemData* NewAffinity);

	void ClearPowers();
	UAbilitySystemComponent* GetOwnerASC() const;

	TArray<FGameplayAbilitySpecHandle> GrantedAbilities;
	TArray<FPowerAbilityEntry> CurrentPowers;
};
