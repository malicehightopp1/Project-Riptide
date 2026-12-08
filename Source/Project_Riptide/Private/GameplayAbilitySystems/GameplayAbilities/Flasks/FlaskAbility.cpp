// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/Flasks/FlaskAbility.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"

void UFlaskAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	SavedWalkSpeed = 0.0f;
	bRestored = false;

	UE_LOG(LogTemp, Warning, TEXT("[FLASK] %s activated"), *GetName()); //TEMP
	if (!DrinkMontage) { UE_LOG(LogTemp, Error, TEXT("[FLASK] %s has no Drink Montage set"), *GetName()); }
	if (!RestoreEffect) { UE_LOG(LogTemp, Error, TEXT("[FLASK] %s has no Restore Effect set"), *GetName()); }

	//Cost GE takes one charge - no charges left = can't drink
	if (!DrinkMontage || !RestoreEffect || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		SavedWalkSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
		Character->GetCharacterMovement()->MaxWalkSpeed = DrinkWalkSpeed;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, DrinkMontage, 1.0f);
	MontageTask->OnCompleted.AddDynamic(this, &UFlaskAbility::OnDrinkFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &UFlaskAbility::OnDrinkFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &UFlaskAbility::OnDrinkInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &UFlaskAbility::OnDrinkInterrupted);
	MontageTask->ReadyForActivation();

	UAbilityTask_WaitDelay* WaitRestore = UAbilityTask_WaitDelay::WaitDelay(this, RestoreDelay);
	WaitRestore->OnFinish.AddDynamic(this, &UFlaskAbility::OnRestore);
	WaitRestore->ReadyForActivation();
}

void UFlaskAbility::OnRestore()
{
	if (bRestored)
	{
		return;
	}
	bRestored = true;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || !MaxAttribute.IsValid())
	{
		return;
	}

	//e.g. 40% of MaxHealth
	const float Amount = ASC->GetNumericAttribute(MaxAttribute) * RestorePercent;

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(RestoreEffect, GetAbilityLevel());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(CombatTags::Data_Restore, Amount);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void UFlaskAbility::OnDrinkFinished()
{
	OnRestore(); //safety net if RestoreDelay was set longer than the montage
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UFlaskAbility::OnDrinkInterrupted()
{
	//Hit mid-drink: no restore, charge is gone
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UFlaskAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	//Normal walk speed back however the drink ended
	if (SavedWalkSpeed > 0.0f)
	{
		if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
		{
			Character->GetCharacterMovement()->MaxWalkSpeed = SavedWalkSpeed;
		}
		SavedWalkSpeed = 0.0f;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}