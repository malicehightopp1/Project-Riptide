// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "UBTTask_ClearKey.generated.h"

/**
 * 
 */
UCLASS(meta = (DisplayName = "Clear Blackboard Key"))
class UUBTTask_ClearKey : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UUBTTask_ClearKey() { NodeName = TEXT("Clear Blackboard Key"); }

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

};
