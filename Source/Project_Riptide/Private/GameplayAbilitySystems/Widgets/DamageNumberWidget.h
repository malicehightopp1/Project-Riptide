// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DamageNumberWidget.generated.h"

/**
 * 
 */	
UCLASS()
class UDamageNumberWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
    void SetDamage(float Amount, const FLinearColor& Color);
        
protected:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock> DamageText;
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional)) TObjectPtr<class UWidgetAnimation> DamageAnimation;
};
