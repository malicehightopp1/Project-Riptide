// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "DodgeAbility.generated.h"


UCLASS()
class UDodgeAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
protected:
    UPROPERTY(EditDefaultsOnly, Category = "Dodge") TObjectPtr<UAnimMontage> DodgeMontage;
    UPROPERTY(EditDefaultsOnly, Category = "Dodge") float DodgeSpeed = 1400.0f;//how far it goes
    UPROPERTY(EditDefaultsOnly, Category = "Dodge") float DodgeDuration = 0.35f; //How long the i-frames last
    UPROPERTY(EditDefaultsOnly, Category = "Dodge") float ExitSpeed = 400.0f;//speed kept after so it doesn't stop dead
    
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    
private:
    UFUNCTION() void OnDodgeFinished();
};
