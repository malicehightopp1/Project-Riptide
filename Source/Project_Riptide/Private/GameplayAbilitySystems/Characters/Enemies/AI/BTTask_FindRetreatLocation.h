// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_FindRetreatLocation.generated.h"

/**
 * 
 */
UCLASS(meta = (DisplayName = "Find Retreat Location"))
class UBTTask_FindRetreatLocation : public UBTTaskNode
{
	GENERATED_BODY()
	
	
public:
	UBTTask_FindRetreatLocation();

	//How far to back away
	UPROPERTY(EditAnywhere, Category = "Retreat") float RetreatDistance = 600.0f;
	//Blackboard key names
	UPROPERTY(EditAnywhere, Category = "Retreat") FName TargetKeyName = TEXT("TargetActor");
	UPROPERTY(EditAnywhere, Category = "Retreat") FName ResultKeyName = TEXT("RetreatLocation");

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
