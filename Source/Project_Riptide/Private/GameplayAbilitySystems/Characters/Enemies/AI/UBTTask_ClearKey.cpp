// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/AI/UBTTask_ClearKey.h"

#include "BehaviorTree/BlackboardComponent.h"

EBTNodeResult::Type UUBTTask_ClearKey::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent())
	{
		BB->ClearValue(GetSelectedBlackboardKey());
	}
	return EBTNodeResult::Succeeded;
}
