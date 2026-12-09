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

	//it picks one at random each time
	UPROPERTY(EditAnywhere, Category = "Ability") FGameplayTagContainer AbilityTags;

	//Ask the player for a token first - fails (so the tree waits) when too many enemies are already attacking
	UPROPERTY(EditAnywhere, Category = "Attack Tokens") bool bRequiresAttackToken = true;
	UPROPERTY(EditAnywhere, Category = "Attack Tokens") FName TargetKeyName = TEXT("TargetActor");

	//Flash this overlay for TelegraphTime seconds before the attack starts (0 = no telegraph)
	UPROPERTY(EditAnywhere, Category = "Telegraph") TObjectPtr<UMaterialInterface> TelegraphOverlay;
	UPROPERTY(EditAnywhere, Category = "Telegraph") float TelegraphTime = 0.0f;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

private:
	EBTNodeResult::Type ActivateChosenAbility();
	void ReleaseToken();

	FGameplayAbilitySpecHandle ActiveHandle;
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;
	TWeakObjectPtr<AActor> CachedPawn;
	TWeakObjectPtr<class APlayerCharacter> TokenOwner; //who we borrowed the token from
	float TelegraphRemaining = 0.0f;
	bool bTelegraphing = false;
};
