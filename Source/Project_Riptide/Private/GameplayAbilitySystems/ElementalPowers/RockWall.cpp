// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/RockWall.h"

#include "NiagaraFunctionLibrary.h"
#include "Components/SceneComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/StaticMeshComponent.h"

ARockWall::ARockWall()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);

	// Blocks characters (movement). Everything else passes through.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionObjectType(ECC_WorldDynamic);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Mesh->SetMobility(EComponentMobility::Movable);
}

void ARockWall::InitWall(float InHoldDuration)
{
	HoldDuration = FMath::Max(InHoldDuration, 0.f);
}

void ARockWall::BeginPlay()
{
	Super::BeginPlay();

	// Where the spawner placed us is the ground. Start buried.
	GroundLocation = GetActorLocation();
	if (RiseEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RiseEffect, GroundLocation);
	}
	SetActorLocation(GroundLocation - FVector(0.f, 0.f, RiseDepth));
}

void ARockWall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PhaseTime += DeltaSeconds;

	switch (Phase)
	{
	case EPhase::Rising:
		{
			const float Alpha = RiseTime > KINDA_SMALL_NUMBER ? FMath::Clamp(PhaseTime / RiseTime, 0.f, 1.f) : 1.f;
			const float Eased = 1.f - FMath::Square(1.f - Alpha); // fast start, soft landing
			SetActorLocation(GroundLocation - FVector(0.f, 0.f, RiseDepth * (1.f - Eased)));
			if (Alpha >= 1.f)
			{
				Phase = EPhase::Holding;
				PhaseTime = 0.f;
			}
			break;
		}
	case EPhase::Holding:
		if (PhaseTime >= HoldDuration)
		{
			Phase = EPhase::Sinking;
			PhaseTime = 0.f;
			Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // don't trap anyone while sinking
		}
		break;

	case EPhase::Sinking:
		{
			const float Alpha = SinkTime > KINDA_SMALL_NUMBER ? FMath::Clamp(PhaseTime / SinkTime, 0.f, 1.f) : 1.f;
			SetActorLocation(GroundLocation - FVector(0.f, 0.f, RiseDepth * Alpha));
			if (Alpha >= 1.f)
			{
				Destroy();
			}
			break;
		}
	}
}

