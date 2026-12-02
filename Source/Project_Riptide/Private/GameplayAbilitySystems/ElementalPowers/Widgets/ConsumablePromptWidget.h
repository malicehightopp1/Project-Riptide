// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ConsumablePromptWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 * 
 */
UCLASS(Abstract)
class UConsumablePromptWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Consumable")
	void SetItemName (const FText& InName);
	
	/** 0 to 1. The bar is hidden at 0 and appears once the player starts holding. */
	UFUNCTION(BlueprintCallable, Category = "Consumable")
	void SetHoldProgress(float InProgress);

protected:
	virtual void NativeConstruct() override;

	/** Bound by name to the widgets of the same name in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HoldProgressBar;
};