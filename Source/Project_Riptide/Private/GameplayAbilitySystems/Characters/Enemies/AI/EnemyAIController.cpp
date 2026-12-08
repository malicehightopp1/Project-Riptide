// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/AI/EnemyAIController.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "BehaviorTree/BehaviorTree.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayAbilitySystems/Characters/Enemies/EnemyCharacter.h"
#include "Perception/AIPerceptionComponent.h"

//Blackboard key names
namespace EnemyBBKeys
{
	static const FName TargetActor = TEXT("TargetActor");
	static const FName LastKnownLocation = TEXT("LastKnownLocation");
	static const FName HomeLocation = TEXT("HomeLocation");
	static const FName DistanceToTarget = TEXT("DistanceToTarget");
}

AEnemyAIController::AEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;

	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SetPerceptionComponent(*Perception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1500.0f;
	SightConfig->LoseSightRadius = 2000.0f; 
	SightConfig->PeripheralVisionAngleDegrees = 70.0f;
	SightConfig->SetMaxAge(5.0f);
	
	//No team setup yet so see everyone - OnTargetPerceptionUpdated filters to the player
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	Perception->ConfigureSense(*SightConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AEnemyAIController::BeginPlay()
{
	Super::BeginPlay();
	
	
	//Bind here, not in the constructor
	Perception->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyAIController::OnTargetPerceptionUpdated);
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn); //BaseCharacter::PossessedBy runs here -> InitAbilitySystem
	
	UBehaviorTree* TreeToRun = BehaviorTree;
	if (const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(InPawn))
	{
		if (Enemy->BehaviorTree)
		{
			TreeToRun = Enemy->BehaviorTree;
		}
	}

	if (TreeToRun && RunBehaviorTree(TreeToRun) && Blackboard)
	{
		Blackboard->SetValueAsVector(EnemyBBKeys::HomeLocation, InPawn->GetActorLocation());
	}
}

void AEnemyAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Blackboard || !Cast<APlayerCharacter>(Actor))
	{
		return; //only care about the player for now
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		Blackboard->SetValueAsObject(EnemyBBKeys::TargetActor, Actor);
		Blackboard->ClearValue(EnemyBBKeys::LastKnownLocation);
		SetFocus(Actor); //face the player while fighting
	}
	else
	{
		if (GetPawn() && GetPawn()->GetDistanceTo(Actor) < 600.0f)
		{
			return;
		}

		Blackboard->ClearValue(EnemyBBKeys::TargetActor);
		Blackboard->SetValueAsVector(EnemyBBKeys::LastKnownLocation, Stimulus.StimulusLocation);
		ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void AEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Blackboard || !GetPawn()) return;

	//Keep DistanceToTarget fresh - the tree's "In Range?" check reads it
	const AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(EnemyBBKeys::TargetActor));
	Blackboard->SetValueAsFloat(EnemyBBKeys::DistanceToTarget, Target ? GetPawn()->GetDistanceTo(Target) : 99999.0f);
}