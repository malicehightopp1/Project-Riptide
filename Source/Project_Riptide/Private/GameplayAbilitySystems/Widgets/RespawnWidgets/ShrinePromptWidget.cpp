// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/RespawnWidgets/ShrinePromptWidget.h"

#include "Components/TextBlock.h"

void UShrinePromptWidget::SetPrompt(const FText& InShrineName, const FText& InAction)
{
	if (ShrineNameText)
	{
		ShrineNameText->SetText(InShrineName);
	}
	if (ActionText)
	{
		ActionText->SetText(FText::Format(FText::FromString(TEXT("[E]  {0}")), InAction));
	}
}
