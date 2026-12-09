// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "CombatGameInstance.generated.h"

UENUM()
enum class ECharacterClass : uint8
{
	Warrior,
	Tank,
	Mage,
	Assassin,
	Elementalist
};

UCLASS()
class UCombatGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	UPROPERTY() ECharacterClass SelectedClass = ECharacterClass::Warrior;

	//----------------------------------------------------------------------------------//
	//									Save / Load
	//----------------------------------------------------------------------------------//
	
	//Save loaded by Continue - the player applies it when it spawns, then clears it
	UPROPERTY() TObjectPtr<class URiptideSaveGame> PendingLoad;

	//World progress for this run
	UPROPERTY() TArray<FName> LitShrines;
	UPROPERTY() TArray<FName> DefeatedBosses;

	bool HasSaveGame() const;
	bool ContinueFromSave(); //Main menu Continue
	void StartNewGame();//Main menu New Game -> Start (wipes the save)

	void MarkShrineLit(FName ShrineID) { LitShrines.AddUnique(ShrineID); }
	bool IsShrineLit(FName ShrineID) const { return LitShrines.Contains(ShrineID); }
	void MarkBossDefeated(FName BossID) { DefeatedBosses.AddUnique(BossID); }
	bool IsBossDefeated(FName BossID) const { return DefeatedBosses.Contains(BossID); }
};
