// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Widgets/DamageNumberActor.h"

#include "Components/WidgetComponent.h"

ADamageNumberActor::ADamageNumberActor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	WidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("WidgetComponent"));
	
	RootComponent = WidgetComponent;
	WidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	WidgetComponent->SetDrawAtDesiredSize(true);
	WidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
}

void ADamageNumberActor::Init(float Amount, const FLinearColor& Color,TSubclassOf<UDamageNumberWidget> WidgetClass)
{
	SetLifeSpan(LifeTime);
	
	WidgetComponent->SetWidgetClass(WidgetClass);
	WidgetComponent->InitWidget();
	
	if (UDamageNumberWidget* Widget = Cast<UDamageNumberWidget>(WidgetComponent->GetUserWidgetObject()))
	{
		Widget->SetDamage(Amount, Color);
	}
}

void ADamageNumberActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AddActorWorldOffset(FVector(0.0f, 0.0f, RiseSpeed * DeltaTime));
}

