// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RockWall.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * A slab of rock that rises out of the ground, blocks characters for a while, then sinks back down.
 * Make a Blueprint child (BP_RockWall), set a mesh, and position the mesh so its BOTTOM sits at the
 * actor's origin (the origin is placed on the ground).
 */

UCLASS()
class ARockWall : public AActor
{
	GENERATED_BODY()
	
public:	
	ARockWall();
	
	/** Called by the ability right after spawning. */
	void InitWall(float InHoldDuration);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** How far below the ground the wall starts, and sinks back to. Make it at least as tall as the wall. */
	UPROPERTY(EditDefaultsOnly, Category = "Wall")
	float RiseDepth = 250.f;

	/** Seconds it takes to rise. */
	UPROPERTY(EditDefaultsOnly, Category = "Wall")
	float RiseTime = 0.25f;

	/** Seconds it takes to sink away at the end. */
	UPROPERTY(EditDefaultsOnly, Category = "Wall")
	float SinkTime = 0.5f;

private:
	enum class EPhase : uint8 { Rising, Holding, Sinking };

	EPhase Phase = EPhase::Rising;
	float PhaseTime = 0.f;
	float HoldDuration = 8.f;
	FVector GroundLocation = FVector::ZeroVector;
};
