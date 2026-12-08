// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/WindGustAbility.h"

#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "NiagaraFunctionLibrary.h"

void UWindGustAbility::ActivateAbility(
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
	if (!Avatar || !World)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Direction of the blast: flat (no up/down), from the camera or from the character.
	FRotator Facing = Avatar->GetActorRotation();
	if (bUseCameraDirection)
	{
		if (const APawn* AvatarPawn = Cast<APawn>(Avatar))
		{
			if (AvatarPawn->GetController())
			{
				Facing.Yaw = AvatarPawn->GetController()->GetControlRotation().Yaw;
			}
		}
	}
	Facing.Pitch = 0.f;
	Facing.Roll = 0.f;

	const FVector Origin = Avatar->GetActorLocation();
	const FVector Forward = Facing.Vector();
	
	if (GustEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, GustEffect, Origin, Facing);
	}

	// Everything with a pawn collision inside a sphere, then keep only what is inside the cone.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WindGust), false, Avatar);
	World->OverlapMultiByObjectType(
		Overlaps, Origin, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), Params);

	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(HalfAngle));
	TSet<AActor*> Handled; // a character has several components that can overlap: hit each only once
	int32 NumHit = 0;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target == Avatar || Handled.Contains(Target))
		{
			continue;
		}
		Handled.Add(Target);

		if (!UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target))
		{
			continue;
		}

		FVector ToTarget = Target->GetActorLocation() - Origin;
		ToTarget.Z = 0.f; // judge the angle on the ground plane
		if (ToTarget.IsNearlyZero())
		{
			ToTarget = Forward; // standing right on top of us counts as in front
		}
		const FVector Direction = ToTarget.GetSafeNormal();

		if (FVector::DotProduct(Forward, Direction) < CosHalfAngle)
		{
			continue; // outside the cone
		}

		ApplyDamageToTarget(Target, BaseDamage, true, AffinityTag);

		if (ACharacter* TargetCharacter = Cast<ACharacter>(Target))
		{
			TargetCharacter->LaunchCharacter(Direction * PushStrength + FVector(0.f, 0.f, LiftStrength), true, true);
		}
		++NumHit;
	}

	// TEMP (testing aid)
	if (bDrawDebugCone)
	{
		DrawDebugCone(World, Origin, Forward, Range, FMath::DegreesToRadians(HalfAngle), FMath::DegreesToRadians(HalfAngle),
			16, FColor::Cyan, false, 0.5f);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, FString::Printf(TEXT("Gust hit %d"), NumHit));
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
