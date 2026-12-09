// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameplayAbilities/BaseAttacks/MeleeAttackAbility.h"

#include "AIController.h"
#include "EngineUtils.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/Characters/Enemies/EnemyCharacter.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"

class APlayerCharacter;
class AAIController;

void UMeleeAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	//Fresh combo every time the ability starts
	ComboIndex = 0;
	LastChainTime = -100.0f;
	CurrentSwingTask = nullptr;
	ResolveMoveset(); //weapon's montages/damage, or this ability's own

	//No montage or can't pay the cost -> stop right away
	if (!ActiveFirstSwing || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	//Listen for the hitbox saying "I hit something" - stays alive across every swing of the combo
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, CombatTags::Event_Melee_Hit, nullptr, /*OnlyTriggerOnce*/ false, /*OnlyMatchExact*/ true);
	WaitHit->EventReceived.AddDynamic(this, &UMeleeAttackAbility::OnHitEvent);
	WaitHit->ReadyForActivation();

	PlaySwing(ActiveFirstSwing);
}

void UMeleeAttackAbility::ResolveMoveset()
{
	ActiveFirstSwing = AttackMontage;
	ActiveFollowUps = ComboFollowUps;
	ActiveDamage = BaseDamage;
	ActivePlayRate = PlayRate;

	if (!bUseEquippedWeapon)
	{
		return;
	}

	const ABaseCharacter* Character = Cast<ABaseCharacter>(GetAvatarActorFromActorInfo());
	const UWeaponData* Weapon = Character ? Character->GetCurrentWeapon() : nullptr;
	if (Weapon && Weapon->LightAttack)
	{
		ActiveFirstSwing = Weapon->LightAttack;
		ActiveFollowUps = Weapon->LightFollowUps;
		ActiveDamage = Weapon->BaseDamage;
		ActivePlayRate = Weapon->AttackSpeed;
	}
}

#pragma region Combo
void UMeleeAttackAbility::PlaySwing(UAnimMontage* Montage)
{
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

	//Every swing (first and follow-ups) re-aims and steps in
	AimAndLunge();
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

	if (!CommitAbilityCost(Handle, ActorInfo, ActivationInfo))
	{
		return;
	}

	UAnimMontage* NextSwing = ComboFollowUps[ComboIndex];
	++ComboIndex;
	LastChainTime = Now;
	PlaySwing(NextSwing);
}
#pragma endregion Combo

#pragma region Aim And Lunge
static AActor* FindMeleeSoftTarget(const ACharacter* Attacker, const FVector& LookDirection, float Range)
{
	AActor* Best = nullptr;
	float BestDistance = Range;

	for (TActorIterator<AEnemyCharacter> It(Attacker->GetWorld()); It; ++It)
	{
		const UAbilitySystemComponent* EnemyASC = It->GetAbilitySystemComponent();
		if (!EnemyASC || EnemyASC->HasMatchingGameplayTag(CombatTags::State_Dead))
		{
			continue;
		}

		const FVector ToEnemy = It->GetActorLocation() - Attacker->GetActorLocation();
		const float Distance = ToEnemy.Size2D();
		if (Distance > BestDistance || FVector::DotProduct(LookDirection, ToEnemy.GetSafeNormal2D()) < 0.3f)
		{
			continue; //too far, or not in front (about a 145 degree cone)
		}

		BestDistance = Distance;
		Best = *It;
	}
	return Best;
}

void UMeleeAttackAbility::AimAndLunge()
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		return;
	}

	//Where the player is pushing the stick (zero if nothing)
	const FVector StickDirection = Character->GetLastMovementInputVector().GetSafeNormal2D();

	AActor* Target = nullptr;
	if (const APlayerCharacter* Player = Cast<APlayerCharacter>(Character))
	{
		Target = Player->GetLockedTarget();
		if (!Target && SoftTargetRange > 0.0f)
		{
			const FVector Look = StickDirection.IsNearlyZero() ? Character->GetActorForwardVector().GetSafeNormal2D() : StickDirection;
			Target = FindMeleeSoftTarget(Character, Look, SoftTargetRange);
		}
	}
	else if (const AAIController* AI = Cast<AAIController>(Character->GetController()))
	{
		Target = AI->GetFocusActor();
	}

	FVector Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	if (bAimSwings)
	{
		if (Target)
		{
			Direction = (Target->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
		}
		else if (!StickDirection.IsNearlyZero())
		{
			Direction = StickDirection;
		}
		Character->SetActorRotation(FRotator(0.0f, Direction.Rotation().Yaw, 0.0f));
	}

	float Distance = LungeDistance;
	if (Target)
	{
		const float Gap = FVector::Dist2D(Target->GetActorLocation(), Character->GetActorLocation()) - LungeStopDistance;
		Distance = FMath::Clamp(Gap, 0.0f, LungeDistance);
	}

	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	if (!Movement || Distance <= 1.0f || LungeDuration <= 0.0f)
	{
		return;
	}

	Movement->RemoveRootMotionSource(TEXT("AttackLunge")); //a fast combo replaces the last lunge instead of stacking

	TSharedPtr<FRootMotionSource_ConstantForce> Lunge = MakeShared<FRootMotionSource_ConstantForce>();
	Lunge->InstanceName = TEXT("AttackLunge");
	Lunge->AccumulateMode = ERootMotionAccumulateMode::Additive; //adds on top of the animation's own motion
	Lunge->Priority = 4;
	Lunge->Force = Direction * (Distance / LungeDuration);
	Lunge->Duration = LungeDuration;
	Lunge->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate); //keep gravity
	Lunge->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Lunge->FinishVelocityParams.ClampVelocity = 0.0f; //stop clean at the end of the step
	Movement->ApplyRootMotionSource(Lunge);
}
#pragma endregion Aim And Lunge

#pragma region Hit
void UMeleeAttackAbility::OnHitEvent(FGameplayEventData Payload)
{
	AActor* Target = const_cast<AActor*>(Payload.Target.Get());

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
			PC->ClientStartCameraShake(HitCameraShake, 1.0f + 0.5f * ComboIndex); //hit 1 = x1, hit 2 = x1.5, finisher = x2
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