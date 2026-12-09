// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/AI/UBTTask_ActivateAbilityByTag.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"

UUBTTask_ActivateAbilityByTag::UUBTTask_ActivateAbilityByTag()
{
	NodeName = TEXT("Activate Ability By Tag");
	bNotifyTick = true;
	bCreateNodeInstance = true; //each enemy gets its own copy, so the state below isn't shared
}

EBTNodeResult::Type UUBTTask_ActivateAbilityByTag::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* AI = OwnerComp.GetAIOwner();
	APawn* Pawn = AI ? AI->GetPawn() : nullptr;
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);
	if (!Pawn || !ASC || AbilityTags.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[BT ATTACK] %s: no pawn/ASC or no Ability Tags on the node"), *GetNameSafe(Pawn)); //TEMP
		return EBTNodeResult::Failed;
	}
	CachedASC = ASC;
	CachedPawn = Pawn;
	bTelegraphing = false;

	UE_LOG(LogTemp, Warning, TEXT("[BT ATTACK] %s: task started"), *GetNameSafe(Pawn)); //TEMP

	//Pick one tag at random and find the granted ability with it
	TArray<FGameplayTag> Tags;
	AbilityTags.GetGameplayTagArray(Tags);
	const FGameplayTag Chosen = Tags[FMath::RandRange(0, Tags.Num() - 1)];

	ActiveHandle = FGameplayAbilitySpecHandle();
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->GetAssetTags().HasTagExact(Chosen))
		{
			const UGameplayAbility* AbilityToCheck = Spec.GetPrimaryInstance() ? Spec.GetPrimaryInstance() : Spec.Ability.Get();
			if (!AbilityToCheck->CanActivateAbility(Spec.Handle, ASC->AbilityActorInfo.Get()))
			{
				UE_LOG(LogTemp, Warning, TEXT("[BT ATTACK] %s: %s is on cooldown or blocked"), *GetNameSafe(Pawn), *GetNameSafe(Spec.Ability)); //TEMP
				return EBTNodeResult::Failed;
			}
			ActiveHandle = Spec.Handle;
			break;
		}
	}
	if (!ActiveHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[BT ATTACK] %s: no granted ability has asset tag %s"), *GetNameSafe(Pawn), *Chosen.ToString()); //TEMP
		return EBTNodeResult::Failed;
	}

	if (bRequiresAttackToken)
	{
		const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
		APlayerCharacter* Player = BB ? Cast<APlayerCharacter>(BB->GetValueAsObject(TargetKeyName)) : nullptr;
		if (Player)
		{
			if (!Player->TryReserveAttackToken(Pawn))
			{
				UE_LOG(LogTemp, Warning, TEXT("[BT ATTACK] %s: no token - others are attacking"), *GetNameSafe(Pawn)); //TEMP
				return EBTNodeResult::Failed;
			}
			TokenOwner = Player;
		}
	}

	if (TelegraphTime > 0.0f)
	{
		if (ABaseCharacter* Character = Cast<ABaseCharacter>(Pawn))
		{
			Character->FlashOverlay(TelegraphOverlay, TelegraphTime);
		}
		TelegraphRemaining = TelegraphTime;
		bTelegraphing = true;
		return EBTNodeResult::InProgress;
	}

	return ActivateChosenAbility();
}

EBTNodeResult::Type UUBTTask_ActivateAbilityByTag::ActivateChosenAbility()
{
	UAbilitySystemComponent* ASC = CachedASC.Get();
	if (!ASC || !ASC->TryActivateAbility(ActiveHandle))
	{
		ReleaseToken();
		return EBTNodeResult::Failed;
	}

	const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(ActiveHandle);
	if (Spec && Spec->IsActive())
	{
		return EBTNodeResult::InProgress;
	}

	ReleaseToken();
	return EBTNodeResult::Succeeded;
}

void UUBTTask_ActivateAbilityByTag::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	if (bTelegraphing)
	{
		TelegraphRemaining -= DeltaSeconds;
		if (TelegraphRemaining > 0.0f)
		{
			return;
		}
		bTelegraphing = false;

		const EBTNodeResult::Type Result = ActivateChosenAbility();
		if (Result != EBTNodeResult::InProgress)
		{
			FinishLatentTask(OwnerComp, Result);
		}
		return;
	}

	const FGameplayAbilitySpec* Spec = CachedASC.IsValid() ? CachedASC->FindAbilitySpecFromHandle(ActiveHandle) : nullptr;
	if (!Spec || !Spec->IsActive())
	{
		ReleaseToken();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type UUBTTask_ActivateAbilityByTag::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	bTelegraphing = false;
	ReleaseToken();
	return EBTNodeResult::Aborted;
}

void UUBTTask_ActivateAbilityByTag::ReleaseToken()
{
	if (APlayerCharacter* Player = TokenOwner.Get())
	{
		if (AActor* Pawn = CachedPawn.Get())
		{
			Player->ReleaseAttackToken(Pawn);
		}
	}
	TokenOwner.Reset();
}

FString UUBTTask_ActivateAbilityByTag::GetStaticDescription() const
{
	return FString::Printf(TEXT("Activate: %s%s%s"), *AbilityTags.ToStringSimple(),bRequiresAttackToken ? TEXT("\nNeeds attack token") : TEXT(""),TelegraphTime > 0.0f ? *FString::Printf(TEXT("\nTelegraph %.2fs"), TelegraphTime) : TEXT(""));
}