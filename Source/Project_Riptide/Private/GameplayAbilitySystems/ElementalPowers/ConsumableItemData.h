// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ConsumableItemData.generated.h"

class UTexture2D;
class UStaticMesh;

/**
 * Base data for anything that can be consumed (affinities, potions, scrolls...).
 * One asset per item: Content Browser -> Add -> Miscellaneous -> Data Asset.
 * Specific kinds (like affinities) derive from this.
 */
UCLASS(BlueprintType)
class UConsumableItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable")
	TObjectPtr<UTexture2D> Icon;

	/** Mesh shown on the world pickup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable")
	TObjectPtr<UStaticMesh> WorldMesh;
	
	/** How long the player must hold E to consume it (used from Phase 2 on). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (ClampMin = "0.1", Units = "Seconds"))
	float HoldDuration = 1.5f;

	/**
	 * Gameplay Event sent to the user's Ability System Component when consumed.
	 * Leave empty to use the default Event.Item.ConsumeAffinity tag.
	 */
	
	virtual FGameplayTag GetUseEventTag() const { return FGameplayTag(); }

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(FPrimaryAssetType(TEXT("Consumable")), GetFName());
	}
};
