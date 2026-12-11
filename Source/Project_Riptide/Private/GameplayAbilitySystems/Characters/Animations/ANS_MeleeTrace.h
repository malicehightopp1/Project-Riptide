// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "ANS_MeleeTrace.generated.h"

/**
 * 
 */
UCLASS(meta = (DisplayName = "Melee Trace"))
class UANS_MeleeTrace : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	//Per-attack hitbox size. -1 = the weapon's (or component's) radius
	UPROPERTY(EditAnywhere, Category = "Melee") float RadiusOverride = -1.0f;

	//Body-part attacks: bone/socket names on the CHARACTER mesh. Both empty = use the weapon
	UPROPERTY(EditAnywhere, Category = "Melee") FName StartSocketOverride;
	UPROPERTY(EditAnywhere, Category = "Melee") FName EndSocketOverride;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
