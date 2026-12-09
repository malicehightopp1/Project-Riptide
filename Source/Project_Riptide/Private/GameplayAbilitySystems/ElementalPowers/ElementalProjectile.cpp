// Fill out your copyright notice in the Description page of Project Settings.

#include "GameplayAbilitySystems/ElementalPowers/ElementalProjectile.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "NiagaraFunctionLibrary.h"

AElementalProjectile::AElementalProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 5.f; // cleans itself up if it never hits anything

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(20.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);       // characters: overlap, then damage
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);  // walls and floors stop it
	Collision->SetGenerateOverlapEvents(true);
	SetRootComponent(Collision);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 1800.f;
	Movement->MaxSpeed = 1800.f;
	Movement->ProjectileGravityScale = 0.f; // flies straight
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
}

void AElementalProjectile::InitPower(UCombatGameplayAbility* InOwningAbility, float InBaseDamage, FGameplayTag InAffinityTag)
{
	OwningAbility = InOwningAbility;
	BaseDamage = InBaseDamage;
	AffinityTag = InAffinityTag;
}

void AElementalProjectile::BeginPlay()
{
	Super::BeginPlay();

	Collision->OnComponentBeginOverlap.AddDynamic(this, &AElementalProjectile::OnProjectileOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AElementalProjectile::OnProjectileStopped);

	// Something may already be inside the projectile when it spawns (point-blank shots),
	// and that overlap happened before we were listening, so check once by hand.
	TArray<AActor*> Overlapping;
	Collision->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		if (TryHit(Actor))
		{
			break;
		}
	}
}

void AElementalProjectile::PlayImpactEffect(const FVector& Location)
{
	if (ImpactEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactEffect, Location, GetActorRotation());
	}
}

void AElementalProjectile::OnProjectileOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryHit(OtherActor);
}

void AElementalProjectile::OnProjectileStopped(const FHitResult& ImpactResult)
{
	// Hit a wall or the floor.
	PlayImpactEffect(ImpactResult.ImpactPoint);
	Destroy();
}

bool AElementalProjectile::TryHit(AActor* OtherActor)
{
	if (bHandled || !OtherActor || OtherActor == this || OtherActor == GetInstigator())
	{
		return false;
	}
	
	//Brandin - added this so the range ai enemies when they shoot it shoots through other ai enemies to hit the player - just a safety
	const APawn* Shooter = GetInstigator();
	if (Shooter && Shooter->IsA<APlayerCharacter>() == OtherActor->IsA<APlayerCharacter>())
	{
		return false;
	}

	// Only things with an Ability System Component can be damaged. Anything else is flown through.
	if (!UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OtherActor))
	{
		return false;
	}

	bHandled = true; // a character has a capsule and a mesh that can both overlap: only damage once

	// Skip the damage if the power was removed while the projectile was in flight.
	UCombatGameplayAbility* Ability = OwningAbility.Get();
	const FGameplayAbilityActorInfo* Info = Ability ? Ability->GetCurrentActorInfo() : nullptr;
	const UAbilitySystemComponent* AttackerASC = Info ? Info->AbilitySystemComponent.Get() : nullptr;
	const bool bAbilityStillGranted = AttackerASC && AttackerASC->FindAbilitySpecFromHandle(Ability->GetCurrentAbilitySpecHandle());

	if (bAbilityStillGranted)
	{
		// true = power damage (uses PowerDamageMultiplier); the affinity tag gives the existing +25% bonus.
		Ability->ApplyDamageToTarget(OtherActor, BaseDamage, true, AffinityTag);
	}

	PlayImpactEffect(GetActorLocation());
	Destroy();
	return true;
}

