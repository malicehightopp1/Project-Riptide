// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ConsumablePickup.generated.h"

class APawn;
class UConsumableItemData;
class UConsumablePromptWidget;
class USphereComponent;
class UStaticMeshComponent;
class UWidgetComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPickupRangeChanged, APawn*, Player);

/**
 * A consumable sitting in the world.
 *  - Looks like whatever ItemData says (mesh, name).
 *  - Shows a "Hold E to consume" prompt while the player stands inside its sphere.
 * Holding E and the actual consuming come in later phases.
 */
UCLASS()
class AConsumablePickup : public AActor
{
	GENERATED_BODY()

public:
	AConsumablePickup();
	
	/** Which consumable this pickup is. Set it on each placed instance in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumable")
	TObjectPtr<UConsumableItemData> ItemData;

	UFUNCTION(BlueprintPure, Category = "Consumable")
	bool IsPlayerInRange() const;

	UFUNCTION(BlueprintPure, Category = "Consumable")
	APawn* GetPlayerInRange() const;

	/** 0 to 1. Fills the progress bar on the prompt. */
	UFUNCTION(BlueprintCallable, Category = "Consumable")
	void SetHoldProgress(float Progress);
	
	/**
	 * Sends the item's Gameplay Event to the consumer's Ability System Component.
	 * If an ability handled it, the pickup removes itself and this returns true.
	 * If nothing handled it (e.g. the player is dead), the pickup stays in the world.
	 */
	UFUNCTION(BlueprintCallable, Category = "Consumable")
	bool Consume(AActor* Consumer);
	
	/** Fired when the player walks into / out of the pickup's sphere (used by the hold-E step later). */
	UPROPERTY(BlueprintAssignable, Category = "Consumable")
	FOnPickupRangeChanged OnPlayerEnteredRange;

	UPROPERTY(BlueprintAssignable, Category = "Consumable")
	FOnPickupRangeChanged OnPlayerLeftRange;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void SetPlayerInRange(APawn* NewPlayer);
	void RefreshPrompt();
	UConsumablePromptWidget* GetPrompt() const;

	/** Detects the player. Resize it in the Blueprint to change how close you must be. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Floating "Hold E" prompt. Set its Widget Class to WBP_ConsumablePrompt in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> PromptWidget;

private:
	TWeakObjectPtr<APawn> PlayerInRange;
};
