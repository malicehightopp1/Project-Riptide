// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/BaseAttacks/MeleeAttackAbility.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"

void UMeleeAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	QueuedComboIndex = 0; //fresh combo every time the ability starts

	//No montage or can't pay the cost -> stop right away
	if (!AttackMontage || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	//Listen for the hitbox saying "I hit something"
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, CombatTags::Event_Melee_Hit, nullptr, /*OnlyTriggerOnce*/ false, /*OnlyMatchExact*/ true);
	WaitHit->EventReceived.AddDynamic(this, &UMeleeAttackAbility::OnHitEvent);
	WaitHit->ReadyForActivation();

	//Play the swing - the Melee Trace notify inside the montage turns the hitbox on and off
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, AttackMontage, PlayRate);
	MontageTask->OnCompleted.AddDynamic(this, &UMeleeAttackAbility::OnMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &UMeleeAttackAbility::OnMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &UMeleeAttackAbility::OnMontageCancelled);
	MontageTask->OnCancelled.AddDynamic(this, &UMeleeAttackAbility::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

#pragma region Combo
int32 UMeleeAttackAbility::GetCurrentComboIndex() const
{
	UAnimInstance* Anim = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	return Anim ? ComboSections.Find(Anim->Montage_GetCurrentSection(AttackMontage)) : INDEX_NONE;
}

void UMeleeAttackAbility::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	UAnimInstance* Anim = ActorInfo ? ActorInfo->GetAnimInstance() : nullptr;
	if (!ASC || !Anim || !ASC->HasMatchingGameplayTag(CombatTags::State_ComboWindow))
	{
		return; //only listen while the Combo Window notify is open
	}

	const int32 Current = GetCurrentComboIndex();
	const int32 Next = Current + 1;
	if (Current == INDEX_NONE || !ComboSections.IsValidIndex(Next) || QueuedComboIndex >= Next)
	{
		return; //last hit already, or next hit already queued
	}

	//Every extra swing costs stamina - out of stamina = combo ends
	if (!CommitAbilityCost(Handle, ActorInfo, ActivationInfo))
	{
		return;
	}

	//When this section ends, flow into the next one instead of stopping
	Anim->Montage_SetNextSection(ComboSections[Current], ComboSections[Next], AttackMontage);
	QueuedComboIndex = Next;
}
#pragma endregion Combo

#pragma region Hit
void UMeleeAttackAbility::OnHitEvent(FGameplayEventData Payload)
{
	AActor* Target = const_cast<AActor*>(Payload.Target.Get());

	//Later hits in the combo hit harder
	const int32 Step = FMath::Max(GetCurrentComboIndex(), 0);
	if (!ApplyDamageToTarget(Target, BaseDamage * (1.0f + ComboStepBonus * Step)))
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