// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "BehaviorTree/BTTaskNode.h"
#include "UBTTask_ActivateAbilityByTag.generated.h"

/**
 * 
 */
UCLASS(meta = (DisplayName = "Activate Ability By Tag"))
class UUBTTask_ActivateAbilityByTag : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UUBTTask_ActivateAbilityByTag();

	//it picks one at random each time - could just be a random weight in blurprint
	UPROPERTY(EditAnywhere, Category = "Ability", meta = (Categories = "Ability")) FGameplayTagContainer AbilityTags;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

private:
	FGameplayAbilitySpecHandle ActiveHandle;
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;
};
