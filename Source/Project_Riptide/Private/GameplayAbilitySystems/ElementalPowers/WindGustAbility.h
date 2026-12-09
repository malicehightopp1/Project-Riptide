// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "GameplayTagContainer.h"
#include "NiagaraSystem.h"
#include "WindGustAbility.generated.h"

/**
 * Wind power: an instant blast in a cone in front of the player. Everything
 * inside the cone takes a little damage and is pushed away.
 */

UCLASS()
class UWindGustAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
public:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	/** Played at the player, pointing along the cone. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Effects")
	TObjectPtr<UNiagaraSystem> GustEffect;
	
	/** Damage before PowerDamageMultiplier is applied. Wind is crowd control, so keep it low. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float BaseDamage = 10.f;

	/** The element of this power. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (Categories = "Affinity"))
	FGameplayTag AffinityTag;

	/** How far the gust reaches. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Cone")
	float Range = 600.f;

	/** Half the width of the cone, in degrees (60 = a 120 degree cone). */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Cone", meta = (ClampMin = "5", ClampMax = "180"))
	float HalfAngle = 50.f;

	/** How hard targets are pushed away from you. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Push")
	float PushStrength = 1200.f;

	/** Extra upward push so targets lift off the ground. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Push")
	float LiftStrength = 250.f;

	/** On: the cone points where the camera looks (sideways only). Off: where the character faces. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Aim")
	bool bUseCameraDirection = true;

	/** TEMP (testing aid): draws the cone for a moment so you can see what it covers. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Debug")
	bool bDrawDebugCone = true;
};
