// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/RockWallAbility.h"
#include "GameplayAbilitySystems/ElementalPowers/RockWall.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

void URockWallAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// Native abilities don't call Super: the base version would end the ability right away.

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!Avatar || !World || !WallClass)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Rock Wall: Wall Class is NOT set on the ability"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Direction: flat (no up/down), from the camera or from the character.
	FRotator Facing = Avatar->GetActorRotation();
	APawn* AvatarPawn = Cast<APawn>(Avatar);
	if (bUseCameraDirection && AvatarPawn && AvatarPawn->GetController())
	{
		Facing.Yaw = AvatarPawn->GetController()->GetControlRotation().Yaw;
	}
	Facing.Pitch = 0.f;
	Facing.Roll = 0.f;

	const FVector Forward = Facing.Vector();
	FVector Location = Avatar->GetActorLocation() + Forward * SpawnDistance;

	// Find the ground under that spot so the wall rises from the floor, not from the player's height.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RockWallGround), false, Avatar);
	const FVector TraceStart = Location + FVector(0.f, 0.f, 300.f);
	const FVector TraceEnd = Location - FVector(0.f, 0.f, 1000.f);
	if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		Location = Hit.ImpactPoint;
	}

	const FTransform SpawnTransform(Facing, Location);
	ARockWall* Wall = World->SpawnActorDeferred<ARockWall>(
		WallClass, SpawnTransform, Avatar, AvatarPawn, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Wall)
	{
		Wall->InitWall(HoldDuration);
		Wall->FinishSpawning(SpawnTransform);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
