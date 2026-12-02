// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/Widgets/ConsumablePromptWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UConsumablePromptWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetHoldProgress(0.f); // start with the bar hidden
}

void UConsumablePromptWidget::SetItemName(const FText& InName)
{
	if (ItemNameText)
	{
		ItemNameText->SetText(InName);
	}
}

void UConsumablePromptWidget::SetHoldProgress(float InProgress)
{
	if (HoldProgressBar)
	{
		const float Clamped = FMath::Clamp(InProgress, 0.f, 1.f);
		HoldProgressBar->SetPercent(Clamped);

		// Hidden (not Collapsed) keeps its space, so the prompt doesn't jump in size when the bar appears.
		HoldProgressBar->SetVisibility(Clamped > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}
