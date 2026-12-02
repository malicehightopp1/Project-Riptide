// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/AI/UBTTask_ActivateAbilityByTag.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AIController.h"

UUBTTask_ActivateAbilityByTag::UUBTTask_ActivateAbilityByTag()
{
	NodeName = TEXT("Activate Ability By Tag");
	bNotifyTick = true;
	bCreateNodeInstance = true; //each enemy gets its own copy, so ActiveHandle isn't shared between enemies
}

EBTNodeResult::Type UUBTTask_ActivateAbilityByTag::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* AI = OwnerComp.GetAIOwner();
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AI ? AI->GetPawn() : nullptr);
	if (!ASC || AbilityTags.IsEmpty())
	{
		return EBTNodeResult::Failed;
	}
	CachedASC = ASC;

	TArray<FGameplayTag> Tags;
	AbilityTags.GetGameplayTagArray(Tags);
	const FGameplayTag Chosen = Tags[FMath::RandRange(0, Tags.Num() - 1)];//Pick one tag at random

	//Find the granted ability with that asset tag
	ActiveHandle = FGameplayAbilitySpecHandle();
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->GetAssetTags().HasTagExact(Chosen))
		{
			ActiveHandle = Spec.Handle;
			break;
		}
	}

	if (!ActiveHandle.IsValid() || !ASC->TryActivateAbility(ActiveHandle))
	{
		return EBTNodeResult::Failed; //not granted, on cooldown, blocked by a tag
	}

	//Wait for it to finish
	const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(ActiveHandle);
	return (Spec && Spec->IsActive()) ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
}

void UUBTTask_ActivateAbilityByTag::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	const FGameplayAbilitySpec* Spec = CachedASC.IsValid() ? CachedASC->FindAbilitySpecFromHandle(ActiveHandle) : nullptr;
	if (!Spec || !Spec->IsActive())
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded); //the attack ended
	}
}

EBTNodeResult::Type UUBTTask_ActivateAbilityByTag::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	//Tree changed its mind stop the attack
	if (CachedASC.IsValid() && ActiveHandle.IsValid())
	{
		CachedASC->CancelAbilityHandle(ActiveHandle);
	}
	return EBTNodeResult::Aborted;
}

FString UUBTTask_ActivateAbilityByTag::GetStaticDescription() const
{
	return FString::Printf(TEXT("Activate: %s"), *AbilityTags.ToStringSimple());
}