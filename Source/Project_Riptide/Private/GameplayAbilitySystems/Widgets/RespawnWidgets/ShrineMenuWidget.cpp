// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/RespawnWidgets/ShrineMenuWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UShrineMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true); //needed to catch Escape

	LevelUpButton->OnClicked.AddDynamic(this, &UShrineMenuWidget::HandleLevelUpClicked);
	LeaveButton->OnClicked.AddDynamic(this, &UShrineMenuWidget::HandleLeaveClicked);
}

void UShrineMenuWidget::Setup(ATideShrine* InShrine, APlayerCharacter* InPlayer)
{
	Player = InPlayer;

	if (ShrineNameText && InShrine)
	{
		ShrineNameText->SetText(InShrine->ShrineName);
	}

	if (LevelInfoText && InPlayer && InPlayer->CombatAttributeSet)
	{
		const int32 Level = FMath::FloorToInt(InPlayer->CombatAttributeSet->GetCharacterLevel());
		const int32 Points = FMath::FloorToInt(InPlayer->CombatAttributeSet->GetStatPoints());
		LevelInfoText->SetText(FText::Format(FText::FromString(TEXT("Level {0}  -  {1} stat points")), FText::AsNumber(Level), FText::AsNumber(Points)));
	}
}

FReply UShrineMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		HandleLeaveClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UShrineMenuWidget::HandleLevelUpClicked()
{
	if (APlayerCharacter* P = Player.Get())
	{
		P->CloseShrineMenu();
		P->ToggleStatsMenu(); 
	}
}

void UShrineMenuWidget::HandleLeaveClicked()
{
	if (APlayerCharacter* P = Player.Get())
	{
		P->CloseShrineMenu();
	}
}