// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class UPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	//Level the Main Menu button loads
	UPROPERTY(EditDefaultsOnly, Category = "Pause Menu") TSoftObjectPtr<UWorld> MainMenuLevel;

	//----------------------------------------------------------------------------------//
	//										Widgets
	//----------------------------------------------------------------------------------//
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> ResumeButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> MainMenuButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<class UButton> SettingsButton; //greyed out until settings exist
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<class UButton> QuitGameButton;

private:
	UFUNCTION() void HandleResumeClicked();
	UFUNCTION() void HandleMainMenuClicked();
	UFUNCTION() void HandleQuitGameClicked();
};
