// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/ElementalPowers/ConsumablePickup.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableItemData.h"
#include "GameplayAbilitySystems/ElementalPowers/Widgets/ConsumablePromptWidget.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableGameplayTags.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

AConsumablePickup::AConsumablePickup()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->InitSphereRadius(150.f);
	InteractSphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	InteractSphere->SetGenerateOverlapEvents(true);
	SetRootComponent(InteractSphere);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(InteractSphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PromptWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PromptWidget"));
	PromptWidget->SetupAttachment(InteractSphere);
	PromptWidget->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	PromptWidget->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PromptWidget->SetVisibility(false); // hidden until the player walks up
}

void AConsumablePickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Lets you see the right mesh in the editor as soon as ItemData is assigned.
	if (ItemData && ItemData->WorldMesh)
	{
		Mesh->SetStaticMesh(ItemData->WorldMesh);
	}
}

void AConsumablePickup::BeginPlay()
{
	Super::BeginPlay();

	InteractSphere->OnComponentBeginOverlap.AddDynamic(this, &AConsumablePickup::OnSphereBeginOverlap);
	InteractSphere->OnComponentEndOverlap.AddDynamic(this, &AConsumablePickup::OnSphereEndOverlap);

	RefreshPrompt();

	// If the player already stands inside the sphere when the level starts,
	// the begin-overlap event has already happened, so check once by hand.
	TArray<AActor*> Overlapping;
	InteractSphere->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		APawn* Pawn = Cast<APawn>(Actor);
		if (Pawn && Pawn->IsPlayerControlled())
		{
			SetPlayerInRange(Pawn);
			break;
		}
	}
}

bool AConsumablePickup::IsPlayerInRange() const
{
	return PlayerInRange.IsValid();
}

APawn* AConsumablePickup::GetPlayerInRange() const
{
	return PlayerInRange.Get();
}

void AConsumablePickup::SetHoldProgress(float Progress)
{
	if (UConsumablePromptWidget* Prompt = GetPrompt())
	{
		Prompt->SetHoldProgress(Progress);
	}
}

bool AConsumablePickup::Consume(AActor* Consumer)
{
	// TEMP (testing aid): always say what we're about to do
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Cyan,
			FString::Printf(TEXT("Consume called. Item: %s | class: %s | event tag: %s"),
				*GetNameSafe(ItemData),
				ItemData ? *ItemData->GetClass()->GetName() : TEXT("none"),
				ItemData ? *ItemData->GetUseEventTag().ToString() : TEXT("none")));
	}
	
	if (!Consumer || !ItemData)
	{
		return false;
	}

	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Consumer);
	const FGameplayTag EventTag = ItemData->GetUseEventTag();
	if (!ASC || !EventTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Consumable] %s can't be consumed: no Ability System Component, or %s has no use-event tag."),
			*GetName(), *GetNameSafe(ItemData));

		// TEMP (testing aid)
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Red,
				FString::Printf(TEXT("Can't consume %s: Item Data must be an AffinityConsumableData asset, and the player needs an Ability System Component."), *GetNameSafe(ItemData)));
		}
		return false;
	}

	FGameplayEventData Payload;
	Payload.EventTag = EventTag;
	Payload.Instigator = Consumer;
	Payload.Target = Consumer;
	Payload.OptionalObject = ItemData;

	// Returns how many abilities activated. 0 means nothing handled it (ability not granted,
	// trigger not set, or blocked, e.g. the player is dead), so the pickup stays in the world.
	const int32 NumActivated = ASC->HandleGameplayEvent(EventTag, &Payload);
	if (NumActivated <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Consumable] Nothing handled event %s for %s."), *EventTag.ToString(), *GetNameSafe(ItemData));

		// TEMP (testing aid)
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Red,
				TEXT("Consume failed: no ability handled the event. Is GA_ConsumeAffinity in the player's Startup Abilities, with its trigger tag set?"));
		}
		return false;
	}

	Destroy();
	return true;
}

void AConsumablePickup::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		SetPlayerInRange(Pawn);
	}
}

void AConsumablePickup::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	// A character can overlap with more than one component (capsule, mesh).
	// Only count the player as gone once none of their components touch the sphere.
	if (OtherActor && OtherActor == PlayerInRange.Get() && !InteractSphere->IsOverlappingActor(OtherActor))
	{
		SetPlayerInRange(nullptr);
	}
}

void AConsumablePickup::SetPlayerInRange(APawn* NewPlayer)
{
	APawn* OldPlayer = PlayerInRange.Get();
	if (OldPlayer == NewPlayer)
	{
		return;
	}

	PlayerInRange = NewPlayer;

	if (NewPlayer)
	{
		RefreshPrompt();
		PromptWidget->SetVisibility(true);
		OnPlayerEnteredRange.Broadcast(NewPlayer);
	}
	else
	{
		PromptWidget->SetVisibility(false);
		OnPlayerLeftRange.Broadcast(OldPlayer);
	}
}

UConsumablePromptWidget* AConsumablePickup::GetPrompt() const
{
	return Cast<UConsumablePromptWidget>(PromptWidget->GetUserWidgetObject());
}

void AConsumablePickup::RefreshPrompt()
{
	if (UConsumablePromptWidget* Prompt = Cast<UConsumablePromptWidget>(PromptWidget->GetUserWidgetObject()))
	{
		Prompt->SetItemName(ItemData ? ItemData->DisplayName : FText::GetEmpty());
	}
}
