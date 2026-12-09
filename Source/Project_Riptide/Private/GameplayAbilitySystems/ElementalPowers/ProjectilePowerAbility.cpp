// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ProjectilePowerAbility.h"
#include "GameplayAbilitySystems/ElementalPowers/ElementalProjectile.h"

#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "NiagaraFunctionLibrary.h"

void UProjectilePowerAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// Native abilities don't call Super: the base version would end the ability right away.

	// Pays the cost and starts the cooldown (if this ability has them set). Fails if it can't.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!Avatar || !World || !ProjectileClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Powers] %s can't fire: no avatar, or Projectile Class isn't set."), *GetNameSafe(this));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APawn* AvatarPawn = Cast<APawn>(Avatar);

	// Turn the character to the camera's heading first (yaw only, so it doesn't tilt).
	if (bFaceCameraOnFire && AvatarPawn && AvatarPawn->GetController())
	{
		FRotator Facing = Avatar->GetActorRotation();
		Facing.Yaw = AvatarPawn->GetController()->GetControlRotation().Yaw;
		Avatar->SetActorRotation(Facing);
	}

	const FVector SpawnLocation = Avatar->GetActorLocation() + Avatar->GetActorRotation().RotateVector(SpawnOffset);
	FRotator SpawnRotation = Avatar->GetActorRotation();

	if (bAimWithCamera)
	{
		FVector EyeLocation = Avatar->GetActorLocation();
		FRotator AimRotation = Avatar->GetActorRotation();
		if (AvatarPawn && AvatarPawn->GetController())
		{
			AvatarPawn->GetController()->GetPlayerViewPoint(EyeLocation, AimRotation);
		}

		FVector AimTarget = EyeLocation + AimRotation.Vector() * AimRange;
		FHitResult Hit;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PowerAim), false, Avatar);
		if (World->LineTraceSingleByChannel(Hit, EyeLocation, AimTarget, ECC_Visibility, QueryParams))
		{
			AimTarget = Hit.ImpactPoint;
		}
		SpawnRotation = (AimTarget - SpawnLocation).Rotation();
	}

	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);
	
	if (CastEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, CastEffect, SpawnLocation, SpawnRotation);
	}

	// Deferred spawn: lets us hand over the damage details before the projectile starts to fly.
	AElementalProjectile* Projectile = World->SpawnActorDeferred<AElementalProjectile>(
		ProjectileClass, SpawnTransform, Avatar, AvatarPawn, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Projectile)
	{
		Projectile->InitPower(this, BaseDamage, AffinityTag);
		Projectile->FinishSpawning(SpawnTransform);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
