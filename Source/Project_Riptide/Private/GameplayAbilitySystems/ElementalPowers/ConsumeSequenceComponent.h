// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "ConsumeSequenceComponent.generated.h"

class APlayerController;
class AConsumablePickup;
class UCameraComponent;
class USpringArmComponent;
class UAbilitySystemComponent;

/**
 * What happens when StartSequence() is called:
 *  - State.Consuming and State.Invulnerable are added. Consuming blocks attacks, powers, jumping and
 *    picking up another item. Invulnerable makes the player take no damage.
 *  - The camera swings around to the FRONT of the player, shakes, then swings back to where it was.
 *  - When the camera is back, Consuming is removed (controls return).
 *  - Invulnerable stays for ExtraInvulnerabilityTime longer, then is removed.
 */

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UConsumeSequenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UConsumeSequenceComponent();

	UFUNCTION(BlueprintPure, Category = "Consume Sequence")
	bool IsSequenceActive() const { return Phase != EPhase::None; }

	/** Seconds the camera takes to swing to the front, and again to swing back. */
	UPROPERTY(EditDefaultsOnly, Category = "Consume Sequence", meta = (ClampMin = "0.05"))
	float SwingTime = 0.6f;

	/** How far the camera shakes while E is held, in units. 0 = no shake. */
	UPROPERTY(EditDefaultsOnly, Category = "Consume Sequence", meta = (ClampMin = "0"))
	float ShakeMagnitude = 4.0f;

	/** After a COMPLETED consume, invulnerability continues this many seconds after the camera is back. */
	UPROPERTY(EditDefaultsOnly, Category = "Consume Sequence", meta = (ClampMin = "0"))
	float ExtraInvulnerabilityTime = 1.5f;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EPhase : uint8 { None, SwingToFront, Hold, SwingBack };

	// Hooked to the ConsumableInteractComponent's events.
	UFUNCTION()
	void HandleHoldStarted(AConsumablePickup* Pickup);
	UFUNCTION()
	void HandleHoldCancelled(AConsumablePickup* Pickup);
	UFUNCTION()
	void HandleHoldCompleted(AConsumablePickup* Pickup);

	UAbilitySystemComponent* GetOwnerASC() const;
	void SetCameraYaw(float YawOffset);
	void StartReturn(float From, float To, float Duration);
	void EndSequence(float InvulnerableTail);
	void RemoveInvulnerability();

	EPhase Phase = EPhase::None;
	float PhaseTime = 0.f;
	float CurrentYaw = 0.f;        // how far round the camera is: 0 = behind, 180 = in front, 360 = behind again
	float ReturnFrom = 0.f;
	float ReturnTo = 0.f;
	float ReturnDuration = 0.6f;
	bool bFinishRequested = false; // the bar filled before the camera reached the front
	bool bAborting = false;        // released early: camera goes back the way it came

	FRotator BaseRotation = FRotator::ZeroRotator;
	FVector CameraBaseOffset = FVector::ZeroVector;
	bool bPrevUsePawnControlRotation = true;

	bool bHoldingInvulnerable = false;
	FTimerHandle InvulnerableTimer;

	TWeakObjectPtr<USpringArmComponent> Boom;
	TWeakObjectPtr<UCameraComponent> Cam;
	TWeakObjectPtr<APlayerController> LockedController;
};
