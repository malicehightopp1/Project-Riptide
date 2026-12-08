// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/RespawnWidgets/DeathScreenWidget.h"

#include "Components/TextBlock.h"

void UDeathScreenWidget::Setup(float InRespawnDelay, float InXPLost)
{
	RespawnDelay = InRespawnDelay;
	TimeShown = 0.0f;
	LastSecondShown = -1;

	if (XPLostText)
	{
		const int32 XPLost = FMath::FloorToInt(InXPLost);
		XPLostText->SetText(XPLost > 0 ? FText::Format(FText::FromString(TEXT("Lost {0} XP")), FText::AsNumber(XPLost)) : FText::GetEmpty());
	}
}

void UDeathScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (TitleText)
	{
		TitleText->SetText(TitleMessage);
	}
	SetRenderOpacity(0.0f); //starts invisible, fades in in NativeTick
}

void UDeathScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	TimeShown += InDeltaTime;

	//Fade the whole screen in
	SetRenderOpacity(FadeInTime > 0.0f ? FMath::Clamp(TimeShown / FadeInTime, 0.0f, 1.0f) : 1.0f);

	//Countdown
	if (CountdownText)
	{
		const int32 SecondsLeft = FMath::Max(FMath::CeilToInt(RespawnDelay - TimeShown), 0);
		if (SecondsLeft != LastSecondShown)
		{
			LastSecondShown = SecondsLeft;
			CountdownText->SetText(FText::Format(FText::FromString(TEXT("Washing ashore in {0}...")), FText::AsNumber(SecondsLeft)));
		}
	}
}