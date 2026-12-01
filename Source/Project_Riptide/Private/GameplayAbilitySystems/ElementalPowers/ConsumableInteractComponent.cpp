// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ConsumableInteractComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumablePickup.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableItemData.h"

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

UConsumableInteractComponent::UConsumableInteractComponent()
{
	// Only ticks while a hold is running (see BeginHold / EndHold).
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UConsumableInteractComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Never leave the player's movement locked if we disappear mid-hold.
	if (bHolding)
	{
		EndHold();
	}
	Super::EndPlay(EndPlayReason);
}

AConsumablePickup* UConsumableInteractComponent::FindBestPickup() const
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return nullptr;
	}

	AConsumablePickup* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	// There are only a handful of pickups, and this only runs when the button is pressed.
	for (TActorIterator<AConsumablePickup> It(World); It; ++It)
	{
		AConsumablePickup* Pickup = *It;
		if (!Pickup || !Pickup->ItemData || Pickup->GetPlayerInRange() != Owner)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), Pickup->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Pickup;
		}
	}
	return Best;
}

void UConsumableInteractComponent::BeginHold()
{
	if (bHolding)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !Character->GetCharacterMovement() || !Character->GetCharacterMovement()->IsMovingOnGround())
	{
		return; // no starting a hold in mid-air (or when dead / movement disabled)
	}

	AConsumablePickup* Pickup = FindBestPickup();
	if (!Pickup)
	{
		return; // nothing in range, so pressing E does nothing
	}

	ActivePickup = Pickup;
	HoldDuration = FMath::Max(Pickup->ItemData->HoldDuration, 0.1f);
	HoldElapsed = 0.f;
	bHolding = true;

	Character->GetCharacterMovement()->StopMovementImmediately();
	SetMovementLocked(true);
	SetComponentTickEnabled(true);

	OnHoldStarted.Broadcast(Pickup);
}

void UConsumableInteractComponent::CancelHold()
{
	if (!bHolding)
	{
		return;
	}

	AConsumablePickup* Pickup = ActivePickup.Get();
	EndHold();
	OnHoldCancelled.Broadcast(Pickup);
}

void UConsumableInteractComponent::CompleteHold()
{
	AConsumablePickup* Pickup = ActivePickup.Get();
	EndHold();
	OnHoldCompleted.Broadcast(Pickup);

	// The bar filled: send the item's event to the player's abilities.
	// If something handled it, the pickup removes itself.
	if (Pickup)
	{
		Pickup->Consume(GetOwner());
	}
}

void UConsumableInteractComponent::EndHold()
{
	if (AConsumablePickup* Pickup = ActivePickup.Get())
	{
		Pickup->SetHoldProgress(0.f);
	}

	ActivePickup.Reset();
	HoldElapsed = 0.f;
	bHolding = false;

	SetMovementLocked(false);
	SetComponentTickEnabled(false);
}

void UConsumableInteractComponent::SetMovementLocked(bool bLock)
{
	if (bLock == bMovementLocked)
	{
		return;
	}

	if (const APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (AController* Controller = Pawn->GetController())
		{
			// SetIgnoreMoveInput counts up and down, so every lock needs exactly one unlock.
			Controller->SetIgnoreMoveInput(bLock);
			bMovementLocked = bLock;
		}
	}
}

void UConsumableInteractComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bHolding)
	{
		SetComponentTickEnabled(false);
		return;
	}

	AConsumablePickup* Pickup = ActivePickup.Get();
	const ACharacter* Character = Cast<ACharacter>(GetOwner());

	const bool bStillValid = Pickup
		&& Character
		&& Pickup->GetPlayerInRange() == Character
		&& Character->GetCharacterMovement()
		&& Character->GetCharacterMovement()->IsMovingOnGround();

	if (!bStillValid)
	{
		CancelHold(); // walked away, jumped, got launched, died, or the pickup vanished
		return;
	}

	HoldElapsed += DeltaTime;
	const float Progress = FMath::Clamp(HoldElapsed / HoldDuration, 0.f, 1.f);
	Pickup->SetHoldProgress(Progress);

	if (Progress >= 1.f)
	{
		CompleteHold();
	}
}