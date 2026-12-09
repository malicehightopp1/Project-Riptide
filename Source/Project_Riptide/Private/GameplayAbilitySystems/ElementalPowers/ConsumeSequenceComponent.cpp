// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ConsumeSequenceComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableGameplayTags.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableInteractComponent.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameplayTagContainer.h"

UConsumeSequenceComponent::UConsumeSequenceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only ticks while a sequence runs
}

void UConsumeSequenceComponent::BeginPlay()
{
	Super::BeginPlay();

	UConsumableInteractComponent* Interact = GetOwner() ? GetOwner()->FindComponentByClass<UConsumableInteractComponent>() : nullptr;
	if (!Interact)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConsumeSequence] %s has no ConsumableInteractComponent, so the sequence will never start."),
			*GetNameSafe(GetOwner()));
		return;
	}

	Interact->OnHoldStarted.AddDynamic(this, &UConsumeSequenceComponent::HandleHoldStarted);
	Interact->OnHoldCancelled.AddDynamic(this, &UConsumeSequenceComponent::HandleHoldCancelled);
	Interact->OnHoldCompleted.AddDynamic(this, &UConsumeSequenceComponent::HandleHoldCompleted);
}

void UConsumeSequenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Phase != EPhase::None)
	{
		EndSequence(0.f);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InvulnerableTimer);
	}
	RemoveInvulnerability();

	Super::EndPlay(EndPlayReason);
}

UAbilitySystemComponent* UConsumeSequenceComponent::GetOwnerASC() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

// ---------------------------------------------------------------------------------------------
//  Hold events
// ---------------------------------------------------------------------------------------------

void UConsumeSequenceComponent::HandleHoldStarted(AConsumablePickup* Pickup)
{
	if (Phase != EPhase::None)
	{
		return;
	}

	APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwner());
	UAbilitySystemComponent* ASC = GetOwnerASC();
	UWorld* World = GetWorld();
	if (!Player || !ASC || !World || !Player->CameraBoom || !Player->CameraComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConsumeSequence] Needs a PlayerCharacter with an Ability System, camera boom and camera."));
		return;
	}

	// A new sequence takes over from any invulnerability still counting down from the last one.
	World->GetTimerManager().ClearTimer(InvulnerableTimer);
	if (!bHoldingInvulnerable)
	{
		ASC->AddLooseGameplayTag(ConsumableTags::State_Invulnerable.GetTag());
		bHoldingInvulnerable = true;
	}
	ASC->AddLooseGameplayTag(ConsumableTags::State_Consuming.GetTag());

	// Take the camera off the mouse so we can move it ourselves.
	Boom = Player->CameraBoom;
	Cam = Player->CameraComponent;
	BaseRotation = Player->GetControlRotation();
	CameraBaseOffset = Cam->GetRelativeLocation();
	bPrevUsePawnControlRotation = Boom->bUsePawnControlRotation;

	Boom->bUsePawnControlRotation = false;
	Boom->SetUsingAbsoluteRotation(true);
	Boom->SetWorldRotation(BaseRotation);

	// No looking during the sequence (the hold itself already stops walking).
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetIgnoreLookInput(true);
		LockedController = PC;
	}

	bFinishRequested = false;
	bAborting = false;
	CurrentYaw = 0.f;
	Phase = EPhase::SwingToFront;
	PhaseTime = 0.f;
	SetComponentTickEnabled(true);

	// TEMP (testing aid)
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Sequence: started (attacks locked, invulnerable)"));
	}
}

void UConsumeSequenceComponent::HandleHoldCancelled(AConsumablePickup* Pickup)
{
	// Released early (or interrupted): go straight back the way we came. Ignored once the bar has filled.
	if (Phase == EPhase::None || Phase == EPhase::SwingBack || bFinishRequested)
	{
		return;
	}

	bAborting = true;
	const float Distance = FMath::Max(CurrentYaw / 180.f, 0.25f);
	StartReturn(CurrentYaw, 0.f, SwingTime * Distance);
}

void UConsumeSequenceComponent::HandleHoldCompleted(AConsumablePickup* Pickup)
{
	if (Phase == EPhase::None || bAborting)
	{
		return;
	}

	bFinishRequested = true;

	// If the camera is already in front, swing round now. Otherwise Tick does it as soon as it arrives.
	if (Phase == EPhase::Hold)
	{
		if (UCameraComponent* CamPtr = Cam.Get())
		{
			CamPtr->SetRelativeLocation(CameraBaseOffset);
		}
		StartReturn(180.f, 360.f, SwingTime);
	}
}

// ---------------------------------------------------------------------------------------------
//  Camera
// ---------------------------------------------------------------------------------------------

void UConsumeSequenceComponent::SetCameraYaw(float YawOffset)
{
	CurrentYaw = YawOffset;
	if (USpringArmComponent* BoomPtr = Boom.Get())
	{
		BoomPtr->SetWorldRotation(FRotator(BaseRotation.Pitch, BaseRotation.Yaw + YawOffset, 0.f));
	}
}

void UConsumeSequenceComponent::StartReturn(float From, float To, float Duration)
{
	ReturnFrom = From;
	ReturnTo = To;
	ReturnDuration = FMath::Max(Duration, 0.05f);
	Phase = EPhase::SwingBack;
	PhaseTime = 0.f;
}

void UConsumeSequenceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (Phase == EPhase::None)
	{
		SetComponentTickEnabled(false);
		return;
	}

	// If the player dies mid-sequence, give the camera back right away.
	UAbilitySystemComponent* ASC = GetOwnerASC();
	const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(FName("State.Dead"), false);
	if (!ASC || (DeadTag.IsValid() && ASC->HasMatchingGameplayTag(DeadTag)) || !Boom.IsValid() || !Cam.IsValid())
	{
		EndSequence(0.f);
		return;
	}

	PhaseTime += DeltaTime;

	switch (Phase)
	{
	case EPhase::SwingToFront:
	{
		const float Alpha = FMath::Clamp(PhaseTime / SwingTime, 0.f, 1.f);
		SetCameraYaw(180.f * FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f));
		if (Alpha >= 1.f)
		{
			if (bFinishRequested)
			{
				StartReturn(180.f, 360.f, SwingTime); // the bar filled while we were still swinging
			}
			else
			{
				Phase = EPhase::Hold;
				PhaseTime = 0.f;
			}
		}
		break;
	}
	case EPhase::Hold:
	{
		// In front of the player, shaking, for as long as E is held.
		SetCameraYaw(180.f);
		if (UCameraComponent* CamPtr = Cam.Get())
		{
			CamPtr->SetRelativeLocation(CameraBaseOffset + FMath::VRand() * ShakeMagnitude);
		}
		break;
	}
	case EPhase::SwingBack:
	{
		const float Alpha = FMath::Clamp(PhaseTime / ReturnDuration, 0.f, 1.f);
		SetCameraYaw(FMath::Lerp(ReturnFrom, ReturnTo, FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f)));
		if (Alpha >= 1.f)
		{
			// Completed: controls back now, invulnerable a little longer. Released early: nothing left over.
			EndSequence(bAborting ? 0.f : ExtraInvulnerabilityTime);
		}
		break;
	}
	default:
		break;
	}
}

void UConsumeSequenceComponent::EndSequence(float InvulnerableTail)
{
	// Give the camera back to the mouse.
	if (UCameraComponent* CamPtr = Cam.Get())
	{
		CamPtr->SetRelativeLocation(CameraBaseOffset);
	}
	if (USpringArmComponent* BoomPtr = Boom.Get())
	{
		BoomPtr->SetUsingAbsoluteRotation(false);
		BoomPtr->SetRelativeRotation(FRotator::ZeroRotator);
		BoomPtr->bUsePawnControlRotation = bPrevUsePawnControlRotation;
	}

	if (APlayerController* PC = LockedController.Get())
	{
		PC->SetIgnoreLookInput(false);
	}
	LockedController.Reset();

	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		ASC->RemoveLooseGameplayTag(ConsumableTags::State_Consuming.GetTag());
	}

	Phase = EPhase::None;
	PhaseTime = 0.f;
	bFinishRequested = false;
	bAborting = false;
	SetComponentTickEnabled(false);

	if (InvulnerableTail > 0.f && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(InvulnerableTimer, this, &UConsumeSequenceComponent::RemoveInvulnerability,
			InvulnerableTail, false);
	}
	else
	{
		RemoveInvulnerability();
	}

	// TEMP (testing aid)
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan,
			InvulnerableTail > 0.f ? TEXT("Sequence: camera back, controls unlocked (still invulnerable)") : TEXT("Sequence: ended"));
	}
}

void UConsumeSequenceComponent::RemoveInvulnerability()
{
	if (!bHoldingInvulnerable)
	{
		return;
	}
	bHoldingInvulnerable = false;

	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		ASC->RemoveLooseGameplayTag(ConsumableTags::State_Invulnerable.GetTag());
	}

	// TEMP (testing aid)
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Sequence: invulnerability ended"));
	}
}
