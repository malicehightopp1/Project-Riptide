// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/LocomotionAbilities/DodgeAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "GameFramework/Character.h"
#include "GameFramework/RootMotionSource.h"

void UDodgeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());

	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	}
	Character->SetActorRotation(FRotator(0.0f, Direction.Rotation().Yaw, 0.0f));

	if (DodgeMontage)
	{
		Character->PlayAnimMontage(DodgeMontage); //cancels an attack mid-swing - stylish dodge-cancels
	}

	UAbilityTask_ApplyRootMotionConstantForce* Dash = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(this, NAME_None, Direction, DodgeSpeed, DodgeDuration,false, nullptr,ERootMotionFinishVelocityMode::ClampVelocity, FVector::ZeroVector, ExitSpeed,true);
	Dash->OnFinish.AddDynamic(this, &UDodgeAbility::OnDodgeFinished);
	Dash->ReadyForActivation();
}

void UDodgeAbility::OnDodgeFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}