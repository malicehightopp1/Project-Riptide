// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/AI/BTTask_FindRetreatLocation.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_FindRetreatLocation::UBTTask_FindRetreatLocation()
{
	NodeName = TEXT("Find Retreat Location");
}

EBTNodeResult::Type UBTTask_FindRetreatLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	const AAIController* AI = OwnerComp.GetAIOwner();
	const APawn* Pawn = AI ? AI->GetPawn() : nullptr;
	const AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(TargetKeyName)) : nullptr;
	if (!Pawn || !Target)
	{
		return EBTNodeResult::Failed;
	}

	//Away from the target, with some sideways randomness so it doesn't always back up in a straight line
	FVector Away = (Pawn->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
	Away = Away.RotateAngleAxis(FMath::RandRange(-40.0f, 40.0f), FVector::UpVector);
	const FVector Desired = Pawn->GetActorLocation() + Away * RetreatDistance;

	//Snap onto the navmesh so Move To can actually get there
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
	FNavLocation NavLocation;
	if (!NavSys || !NavSys->ProjectPointToNavigation(Desired, NavLocation, FVector(300.0f, 300.0f, 500.0f)))
	{
		return EBTNodeResult::Failed; //cornered - the tree falls through to shooting
	}

	BB->SetValueAsVector(ResultKeyName, NavLocation.Location);
	return EBTNodeResult::Succeeded;
}