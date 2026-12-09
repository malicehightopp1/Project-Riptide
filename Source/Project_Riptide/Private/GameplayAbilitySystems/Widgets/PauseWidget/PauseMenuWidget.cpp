// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/PauseWidget/PauseMenuWidget.h"

#include "Components/Button.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"

#pragma region Setup
void UPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true); //needed to catch Escape

	ResumeButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleResumeClicked);
	MainMenuButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleMainMenuClicked);

	if (QuitGameButton)
	{
		QuitGameButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::HandleQuitGameClicked);
	}
	if (SettingsButton)
	{
		SettingsButton->SetIsEnabled(false); //no settings menu yet
	}
}

void UPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	//Controller players start on Resume
	if (ResumeButton)
	{
		ResumeButton->SetKeyboardFocus();
	}
}
#pragma endregion Setup

#pragma region Input
FReply UPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::Gamepad_Special_Right || Key == EKeys::Gamepad_FaceButton_Right)
	{
		HandleResumeClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
#pragma endregion Input

#pragma region Buttons
void UPauseMenuWidget::HandleResumeClicked()
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->ClosePauseMenu();
	}
}

void UPauseMenuWidget::HandleMainMenuClicked()
{
	if (MainMenuLevel.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("No Main Menu Level set in WBP_PauseMenu Class Defaults!"));
		return;
	}

	UGameplayStatics::SetGamePaused(this, false); //don't carry the pause into the next level
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

void UPauseMenuWidget::HandleQuitGameClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
#pragma endregion Buttons