// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ChainLightningAbility.h"

#include "AbilitySystemGlobals.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

namespace
{
	/** Nearest actor with an Ability System Component around Center, skipping Ignored. Returns null if none. */
	AActor* FindNearestDamageable(UWorld* World, const FVector& Center, float Radius,
		const TSet<AActor*>& Ignored, AActor* Avatar,
		TFunctionRef<bool(const AActor*)> Filter)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(ChainLightning), false, Avatar);
		World->OverlapMultiByObjectType(
			Overlaps, Center, FQuat::Identity,
			FCollisionObjectQueryParams(ECC_Pawn),
			FCollisionShape::MakeSphere(Radius), Params);

		AActor* Best = nullptr;
		float BestDistSq = TNumericLimits<float>::Max();
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Candidate = Overlap.GetActor();
			if (!Candidate || Candidate == Avatar || Ignored.Contains(Candidate))
			{
				continue;
			}
			if (!UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Candidate) || !Filter(Candidate))
			{
				continue;
			}
			const float DistSq = FVector::DistSquared(Center, Candidate->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Candidate;
			}
		}
		return Best;
	}
}

void UChainLightningAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// Native abilities don't call Super: the base version would end the ability right away.

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!Avatar || !World)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Direction of the cone: flat (no up/down), from the camera or from the character.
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
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

	// First target: nearest one inside the cone. Looked for BEFORE paying, so no target = no mana spent.
	TSet<AActor*> Hit;
	AActor* First = FindNearestDamageable(World, Origin, Range, Hit, Avatar,
		[&](const AActor* Candidate)
		{
			FVector ToTarget = Candidate->GetActorLocation() - Origin;
			ToTarget.Z = 0.f;
			return !ToTarget.IsNearlyZero() && FVector::DotProduct(Forward, ToTarget.GetSafeNormal()) >= CosHalfAngle;
		});

	if (!First)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Silver, TEXT("Lightning: no target in front"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// The chain: hit the first target, then keep jumping to the nearest un-hit target near the last one.
	float Damage = BaseDamage;
	FVector BoltStart = Origin + FVector(0.f, 0.f, 50.f);
	AActor* Current = First;

	for (int32 Jump = 0; Current && Jump <= MaxJumps; ++Jump)
	{
		Hit.Add(Current);
		ApplyDamageToTarget(Current, Damage, true, AffinityTag);

		const FVector TargetPoint = Current->GetActorLocation();
		if (BoltEffect)
		{
			if (UNiagaraComponent* Bolt = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, BoltEffect, BoltStart))
			{
				Bolt->SetVariableVec3(TEXT("BeamEnd"), TargetPoint);
			}
		}
		
		if (HitEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, HitEffect, TargetPoint);
		}
		
		if (bDrawDebugBolt)
		{
			DrawDebugLine(World, BoltStart, TargetPoint, FColor::Yellow, false, 0.4f, 0, 6.f);
		}

		BoltStart = TargetPoint;
		Damage *= DamageFalloff;
		Current = FindNearestDamageable(World, TargetPoint, JumpRadius, Hit, Avatar,
			[](const AActor*) { return true; });
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, FString::Printf(TEXT("Lightning hit %d"), Hit.Num())); // TEMP
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}