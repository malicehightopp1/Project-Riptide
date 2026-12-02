// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "GameplayTagContainer.h"
#include "ProjectilePowerAbility.generated.h"

class AElementalProjectile;

/**
 * A power that fires one projectile where the camera is aiming (Fireball, Water Bolt, Rock Throw...).
 * Make a Blueprint child per power (GA_Fire_Fireball, ...) and fill in the settings below.
 *
 * Remember to set the Input Tag (e.g. Input.Power): the ability system finds the power by that tag.
 */

UCLASS()
class UProjectilePowerAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
public:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	/** The projectile to fire (a Blueprint child of ElementalProjectile). */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	TSubclassOf<AElementalProjectile> ProjectileClass;

	/** Damage before PowerDamageMultiplier is applied. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float BaseDamage = 25.f;

	/** The element of this power. A player who owns this affinity tag gets the existing damage bonus. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (Categories = "Affinity"))
	FGameplayTag AffinityTag;

	/** Where the projectile starts, relative to the character: X forward, Y right, Z up. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FVector SpawnOffset = FVector(60.f, 0.f, 50.f);

	/** How far ahead of the camera the aim point is searched for. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float AimRange = 5000.f;
	
	/** On: aim where the camera looks. Off: fire straight ahead of the way the character faces. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	bool bAimWithCamera = false;
	
	/** Turns the character to face the camera direction when the power fires. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	bool bFaceCameraOnFire = true;
};
