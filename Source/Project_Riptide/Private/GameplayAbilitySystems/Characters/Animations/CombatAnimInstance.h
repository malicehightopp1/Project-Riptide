// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CombatAnimInstance.generated.h"

UCLASS()
class UCombatAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	//----------------------------------------------------------------------------------//
	//                   Locomotion values 
	//----------------------------------------------------------------------------------//
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion") float GroundSpeed = 0.0f; //horizontal speed - drives the blend space
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion") float Direction = 0.0f; //-180 to 180, for strafe blend spaces
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement|Air") bool bIsFalling = false;//in the air at all
	UPROPERTY(BlueprintReadOnly, Category = "Movement|Air") bool bIsJumping = false;//in the air AND going up
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion") float VerticalVelocity = 0.0f; //+ going up, - falling
	
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion") bool bIsInAir = false;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion") bool bIsMoving = false;  //has input AND speed - good for idle <-> move transitions
	
	//----------------------------------------------------------------------------------//
	//                   Strafing (lock-on)
	//----------------------------------------------------------------------------------//
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|Strafe") bool bIsStrafing = false;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|Strafe") float SmoothedDirection = 0.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Strafe") float DirectionInterpSpeed = 6.0f;

private:
	UPROPERTY() TObjectPtr<ACharacter> OwningCharacter;
	UPROPERTY() TObjectPtr<class UCharacterMovementComponent> MovementComponent;
};
