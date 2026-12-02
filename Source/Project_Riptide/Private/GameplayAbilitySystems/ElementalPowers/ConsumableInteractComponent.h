// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ConsumableInteractComponent.generated.h"

class AConsumablePickup;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConsumableHoldEvent, AConsumablePickup*, Pickup);

/**
 * Lives on the player. Handles "hold E to consume":
 *  - BeginHold()  : the interact button was pressed. Starts a hold on the nearest pickup in range.
 *  - CancelHold() : the interact button was released (does nothing if no hold is running).
 *
 * While holding: movement input is ignored and the pickup's progress bar fills over the
 * item's HoldDuration. The hold is canceled if the player leaves the pickup's range or
 * leaves the ground (jumping, getting knocked back, dying).
 *
 * Input is NOT bound here. APlayerCharacter binds its InteractAction and calls these two functions.
 */

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UConsumableInteractComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UConsumableInteractComponent();

	UFUNCTION(BlueprintCallable, Category = "Consumable")
	void BeginHold();

	UFUNCTION(BlueprintCallable, Category = "Consumable")
	void CancelHold();

	UFUNCTION(BlueprintPure, Category = "Consumable")
	bool IsHolding() const { return bHolding; }

	/** A hold began on this pickup. (Handy later for an eating animation.) */
	UPROPERTY(BlueprintAssignable, Category = "Consumable")
	FOnConsumableHoldEvent OnHoldStarted;

	/** The hold was released early or interrupted. */
	UPROPERTY(BlueprintAssignable, Category = "Consumable")
	FOnConsumableHoldEvent OnHoldCancelled;

	/** The progress bar filled. Phase 3 will hook the actual consuming up to this. */
	UPROPERTY(BlueprintAssignable, Category = "Consumable")
	FOnConsumableHoldEvent OnHoldCompleted;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AConsumablePickup* FindBestPickup() const;
	void CompleteHold();
	void EndHold(); // shared cleanup: resets state, unlocks movement, stops ticking
	void SetMovementLocked(bool bLock);

	TWeakObjectPtr<AConsumablePickup> ActivePickup;
	float HoldElapsed = 0.f;
	float HoldDuration = 1.5f;
	bool bHolding = false;
	bool bMovementLocked = false;
	
};
