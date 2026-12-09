// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/GameControllers/CombatGameInstance.h"

#include "GameplayAbilitySystems/SaveManagers/RiptideSaveGame.h"
#include "Kismet/GameplayStatics.h"

bool UCombatGameInstance::HasSaveGame() const
{
	return UGameplayStatics::DoesSaveGameExist(RiptideSave::SlotName, 0);
}

bool UCombatGameInstance::ContinueFromSave()
{
	URiptideSaveGame* Save = Cast<URiptideSaveGame>(UGameplayStatics::LoadGameFromSlot(RiptideSave::SlotName, 0));
	if (!Save)
	{
		return false;
	}

	//World progress goes live now, player stats get applied when the player spawns
	SelectedClass = Save->SelectedClass;
	LitShrines = Save->LitShrines;
	DefeatedBosses = Save->DefeatedBosses;
	PendingLoad = Save;
	return true;
}

void UCombatGameInstance::StartNewGame()
{
	UGameplayStatics::DeleteGameInSlot(RiptideSave::SlotName, 0);
	LitShrines.Reset();
	DefeatedBosses.Reset();
	PendingLoad = nullptr;
	//SelectedClass is kept - class select already set it
}