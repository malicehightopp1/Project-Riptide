// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShrinePromptWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class UShrinePromptWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void SetPrompt(const FText& InShrineName, const FText& InAction);

protected:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock> ShrineNameText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock> ActionText;
};
