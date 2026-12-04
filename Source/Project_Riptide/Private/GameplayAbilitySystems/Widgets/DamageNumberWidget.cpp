// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/DamageNumberWidget.h"

#include "Components/TextBlock.h"

void UDamageNumberWidget::SetDamage(float Amount, const FLinearColor& Color)
{
	if (DamageText)
	{
		DamageText->SetText(FText::AsNumber(FMath::RoundToInt(Amount)));
		DamageText->SetColorAndOpacity(FSlateColor(Color));
	}
	
	if (DamageAnimation)
	{
		PlayAnimation(DamageAnimation);
	}
}
