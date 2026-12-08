// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DeathScreenWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class UDeathScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
    void Setup(float InRespawnDelay, float InXPLost);
    
protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    
    //----------------------------------------------------------------------------------//
    //									Settings
    //----------------------------------------------------------------------------------//
    UPROPERTY(EditDefaultsOnly, Category = "Death Screen") FText TitleMessage = FText::FromString(TEXT("SWEPT AWAY"));
    UPROPERTY(EditDefaultsOnly, Category = "Death Screen") float FadeInTime = 1.5f;
    
    //----------------------------------------------------------------------------------//
    //									Widgets
    //----------------------------------------------------------------------------------//
    UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock> TitleText;
    UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<class UTextBlock> XPLostText; 
    UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<class UTextBlock> CountdownText;
    
private:
    float TimeShown = 0.0f;
    float RespawnDelay = 4.0f;
    int32 LastSecondShown = -1; //only update the countdown text when the number changes
};
