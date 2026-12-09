// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/BaseAttacks/MeleeAttackAbility.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"

void UMeleeAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	//Fresh combo every time the ability starts
	ComboIndex = 0;
	LastChainTime = -100.0f;
	CurrentSwingTask = nullptr;

	//No montage or can't pay the cost -> stop right away
	if (!AttackMontage || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	//Listen for the hitbox saying "I hit something" - stays alive across every swing of the combo
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, CombatTags::Event_Melee_Hit, nullptr, /*OnlyTriggerOnce*/ false, /*OnlyMatchExact*/ true);
	WaitHit->EventReceived.AddDynamic(this, &UMeleeAttackAbility::OnHitEvent);
	WaitHit->ReadyForActivation();

	PlaySwing(AttackMontage);
}

#pragma region Combo
void UMeleeAttackAbility::PlaySwing(UAnimMontage* Montage)
{
	//Detach the old swing first - when the new montage takes over, the old one reports "interrupted",
	//and we don't want that to end the whole ability
	if (CurrentSwingTask)
	{
		CurrentSwingTask->OnCompleted.RemoveAll(this);
		CurrentSwingTask->OnBlendOut.RemoveAll(this);
		CurrentSwingTask->OnInterrupted.RemoveAll(this);
		CurrentSwingTask->OnCancelled.RemoveAll(this);
		CurrentSwingTask->EndTask();
		CurrentSwingTask = nullptr;
	}

	//The new montage blends in using its own Blend In time (set on the montage asset)
	UAbilityTask_PlayMontageAndWait* SwingTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage, PlayRate);
	SwingTask->OnCompleted.AddDynamic(this, &UMeleeAttackAbility::OnMontageFinished);
	SwingTask->OnBlendOut.AddDynamic(this, &UMeleeAttackAbility::OnMontageFinished);
	SwingTask->OnInterrupted.AddDynamic(this, &UMeleeAttackAbility::OnMontageCancelled);
	SwingTask->OnCancelled.AddDynamic(this, &UMeleeAttackAbility::OnMontageCancelled);
	SwingTask->ReadyForActivation();
	CurrentSwingTask = SwingTask;
}

void UMeleeAttackAbility::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || !ASC->HasMatchingGameplayTag(CombatTags::State_ComboWindow))
	{
		return; //only while a Combo Window is open
	}

	//No follow-up left (finisher), or we just chained
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (!ComboFollowUps.IsValidIndex(ComboIndex) || !ComboFollowUps[ComboIndex] || Now - LastChainTime < MinTimeBetweenChains)
	{
		return;
	}

	//Every follow-up costs stamina (if this ability has a cost) - out of stamina = combo ends
	if (!CommitAbilityCost(Handle, ActorInfo, ActivationInfo))
	{
		return;
	}

	//Cancel the rest of this swing and blend straight into the next one
	UAnimMontage* NextSwing = ComboFollowUps[ComboIndex];
	++ComboIndex;
	LastChainTime = Now;
	PlaySwing(NextSwing);
}
#pragma endregion Combo

#pragma region Hit
void UMeleeAttackAbility::OnHitEvent(FGameplayEventData Payload)
{
	AActor* Target = const_cast<AActor*>(Payload.Target.Get());

	//Later hits in the combo hit harder (ComboIndex 0 = first swing)
	if (!ApplyDamageToTarget(Target, BaseDamage * (1.0f + ComboStepBonus * ComboIndex)))
	{
		return; //friendly, dead or dodging - no hit feel either
	}

	//Freeze both fighters for a split second + shake the camera
	ABaseCharacter* Attacker = Cast<ABaseCharacter>(GetAvatarActorFromActorInfo());
	if (Attacker)
	{
		Attacker->ApplyHitStop(HitStopDuration);
	}
	if (ABaseCharacter* Victim = Cast<ABaseCharacter>(Target))
	{
		Victim->ApplyHitStop(HitStopDuration);
	}
	if (Attacker && HitCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(Attacker->GetController()))
		{
			PC->ClientStartCameraShake(HitCameraShake);
		}
	}
}
#pragma endregion Hit

#pragma region Ending
void UMeleeAttackAbility::OnMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UMeleeAttackAbility::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
#pragma endregion Ending