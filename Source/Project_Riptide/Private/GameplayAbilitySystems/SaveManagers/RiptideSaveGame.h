// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayAbilitySystems/GameControllers/CombatGameInstance.h"
#include "RiptideSaveGame.generated.h"

//One save slot for the whole game
namespace RiptideSave
{
	static const TCHAR* const SlotName = TEXT("RiptideSave");
}

UCLASS()
class URiptideSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY() ECharacterClass SelectedClass = ECharacterClass::Warrior;

	//Progression base values
	UPROPERTY() float CharacterLevel = 1.0f;
	UPROPERTY() float XP = 0.0f;
	UPROPERTY() float StatPoints = 0.0f;
	UPROPERTY() float Vitality = 1.0f;
	UPROPERTY() float Endurance = 1.0f;
	UPROPERTY() float Mind = 1.0f;
	UPROPERTY() FSoftObjectPath WeaponAsset;

	//Current affinity data asset 
	UPROPERTY() FSoftObjectPath AffinityAsset;

	//Where Continue puts you - the last shrine you rested at
	UPROPERTY() FTransform RespawnTransform;
	UPROPERTY() bool bHasRespawnPoint = false;

	//World progress
	UPROPERTY() TArray<FName> LitShrines;
	UPROPERTY() TArray<FName> DefeatedBosses;
};
