// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayAbilitySystems/GameControllers/CombatGameInstance.h"
#include "MainMenuWidget.generated.h"

/**
 * Main menu + class select in one widget. A Widget Switcher flips between the two pages.
 */
UCLASS()
class UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Menu") TSoftObjectPtr<UWorld> GameplayLevel;
	
	void SelectClass(ECharacterClass NewClass);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	
	//----------------------------------------------------------------------------------//
	//										Widgets
	//----------------------------------------------------------------------------------//
	
	//Flips pages: 0 = Main, 1 = Class Select
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UWidgetSwitcher> MenuSwitcher;
	
	//Main page
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> PlayButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> ContinueButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> QuitButton;
	
	//Class select page
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> BackButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UButton> StartButton;

private:
	//----------------------------------------------------------------------------------//
	//									Button clicks
	//----------------------------------------------------------------------------------//
	
	UFUNCTION() void HandlePlayClicked();
	UFUNCTION() void HandleQuitClicked();
	UFUNCTION() void HandleBackClicked();
	UFUNCTION() void HandleStartClicked();
	UFUNCTION() void HandleContinueClicked();
	
	//Every class card placed in the menu
	UPROPERTY() TArray<TObjectPtr<class UClassInformationWidget>> ClassCards;
};
