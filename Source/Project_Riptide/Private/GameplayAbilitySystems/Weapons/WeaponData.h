// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableItemData.h"
#include "WeaponData.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class UWeaponData : public UConsumableItemData
{
	GENERATED_BODY()
	
public:
	//----------------------------------------------------------------------------------//
	//									Held
	//----------------------------------------------------------------------------------//
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Held") FName AttachSocket = TEXT("weapon_r");

	//----------------------------------------------------------------------------------//
	//									Hitbox
	//----------------------------------------------------------------------------------//
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hitbox") FName TraceStartSocket = TEXT("TraceStart");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hitbox") FName TraceEndSocket = TEXT("TraceEnd");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hitbox") float TraceRadius = 15.0f;

	//----------------------------------------------------------------------------------//
	//									Moveset
	//----------------------------------------------------------------------------------//
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Moveset") TObjectPtr<UAnimMontage> LightAttack;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Moveset") TArray<TObjectPtr<UAnimMontage>> LightFollowUps;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Moveset") TObjectPtr<UAnimMontage> HeavyAttack;

	//----------------------------------------------------------------------------------//
	//									Stats
	//----------------------------------------------------------------------------------//
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats") float BaseDamage = 20.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats") float AttackSpeed = 1.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats") TSubclassOf<UGameplayEffect> EquipEffect;

	//Pickups send this event -> EquipWeaponAbility equips it
	virtual FGameplayTag GetUseEventTag() const override;
};
