// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "RockWallAbility.generated.h"

class ARockWall;

/**
 * Earth power: a rock wall rises from the ground in front of the player.
 * Make a Blueprint child (GA_Earth_RockWall) and set the Input Tag (e.g. Input.Power).
 */

UCLASS()
class URockWallAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
public:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	/** The wall to raise (a Blueprint child of RockWall). */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	TSubclassOf<ARockWall> WallClass;

	/** How far in front of the player the wall appears. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float SpawnDistance = 250.f;

	/** How long the wall stays up before sinking, in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float HoldDuration = 8.f;

	/** On: the wall goes where the camera is looking (sideways only). Off: where the character faces. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	bool bUseCameraDirection = true;
};
