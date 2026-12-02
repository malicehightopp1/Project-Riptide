// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ElementalProjectile.generated.h"

class UCombatGameplayAbility;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * A projectile fired by a power. It flies straight, damages the first character with an
 * Ability System Component that it touches, and disappears when it hits anything solid.
 *
 * Make a Blueprint child per element (BP_Projectile_Fireball, ...) to set the mesh and effects.
 * Speed is on the Movement component, size on the Collision component, lifetime is "Initial Life Span".
 */

UCLASS()
class AElementalProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	AElementalProjectile();
	
	/** Called by the power ability right after spawning, before the projectile starts to fly. */
	void InitPower(UCombatGameplayAbility* InOwningAbility, float InBaseDamage, FGameplayTag InAffinityTag);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProjectileOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnProjectileStopped(const FHitResult& ImpactResult);

	/** Damages OtherActor (once) if it can be damaged. Returns true if the projectile was used up. */
	bool TryHit(AActor* OtherActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	TWeakObjectPtr<UCombatGameplayAbility> OwningAbility;
	float BaseDamage = 0.f;
	FGameplayTag AffinityTag;
	bool bHandled = false;

};
