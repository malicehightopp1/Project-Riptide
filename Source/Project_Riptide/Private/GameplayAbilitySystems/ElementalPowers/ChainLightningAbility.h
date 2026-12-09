// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "GameplayTagContainer.h"
#include "NiagaraSystem.h"
#include "ChainLightningAbility.generated.h"

/**
 * Lightning power: an instant bolt that hits the nearest target in front of the player, then
 * jumps to other targets close to it. Each jump does less damage.
 */


UCLASS()
class UChainLightningAbility : public UCombatGameplayAbility
{
	GENERATED_BODY()
	
public:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	/** A beam played from one point to the next. Needs a vector User parameter named "BeamEnd". */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Effects")
	TObjectPtr<UNiagaraSystem> BoltEffect;

	/** Played on every enemy the bolt hits. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Effects")
	TObjectPtr<UNiagaraSystem> HitEffect;
	
	/** Damage of the first hit, before PowerDamageMultiplier. */
	UPROPERTY(EditDefaultsOnly, Category = "Power")
	float BaseDamage = 20.f;

	/** The element of this power. */
	UPROPERTY(EditDefaultsOnly, Category = "Power", meta = (Categories = "Affinity"))
	FGameplayTag AffinityTag;

	/** How far ahead the first target can be. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Targeting")
	float Range = 1200.f;

	/** Half the width of the cone the first target must be in, in degrees. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Targeting", meta = (ClampMin = "5", ClampMax = "180"))
	float HalfAngle = 40.f;

	/** How many extra targets the bolt can jump to after the first. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Chain", meta = (ClampMin = "0"))
	int32 MaxJumps = 3;

	/** How far from the last target the bolt can jump. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Chain")
	float JumpRadius = 500.f;

	/** Each jump does this fraction of the previous hit (0.8 = 20% less each time). */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Chain", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float DamageFalloff = 0.8f;

	/** On: the cone points where the camera looks (sideways only). Off: where the character faces. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Aim")
	bool bUseCameraDirection = true;

	/** TEMP (testing aid): draws the bolt as lines so you can see it. */
	UPROPERTY(EditDefaultsOnly, Category = "Power|Debug")
	bool bDrawDebugBolt = true;
};
