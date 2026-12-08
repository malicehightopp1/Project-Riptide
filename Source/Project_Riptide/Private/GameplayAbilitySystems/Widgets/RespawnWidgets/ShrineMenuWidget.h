// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "GameplayAbilitySystems/Characters/Player/Respawn/TideShrine.h"
#include "ShrineMenuWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class UShrineMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void Setup(ATideShrine* InShrine, APlayerCharacter* InPlayer);

	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	virtual void NativeOnInitialized() override;

	//----------------------------------------------------------------------------------//
	//										Widgets
	//----------------------------------------------------------------------------------//
	
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock> ShrineNameText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> LevelUpButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> LeaveButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<class UTextBlock> LevelInfoText; //shows level and stat points

private:
	UFUNCTION() void HandleLevelUpClicked();
	UFUNCTION() void HandleLeaveClicked();

	TWeakObjectPtr<APlayerCharacter> Player;
};
