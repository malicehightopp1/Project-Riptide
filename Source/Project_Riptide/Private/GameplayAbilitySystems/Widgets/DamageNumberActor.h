// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DamageNumberWidget.h"
#include "GameFramework/Actor.h"
#include "DamageNumberActor.generated.h"

UCLASS()
class ADamageNumberActor : public AActor
{
	GENERATED_BODY()
	
public:	
	ADamageNumberActor();
	
	void Init(float Amount, const FLinearColor& Color, TSubclassOf<UDamageNumberWidget> WidgetClass);
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UWidgetComponent> WidgetComponent;
	
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber") float RiseSpeed = 80.0f;
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber") float LifeTime = 1.0f;
};
