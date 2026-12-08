// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Player/Respawn/TideShrine.h"

#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "GameplayAbilitySystems/Widgets/RespawnWidgets/ShrinePromptWidget.h"
#include "Kismet/GameplayStatics.h"

#pragma region Setup
class UShrinePromptWidget;

ATideShrine::ATideShrine()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->InitSphereRadius(200.0f);
	InteractSphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	InteractSphere->SetGenerateOverlapEvents(true);
	SetRootComponent(InteractSphere);
	
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(InteractSphere);

	ShrineLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShrineLight"));
	ShrineLight->SetupAttachment(InteractSphere);
	ShrineLight->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	ShrineLight->SetLightColor(FLinearColor(0.2f, 0.7f, 1.0f)); 
	ShrineLight->SetIntensity(0.0f); 

	PromptWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PromptWidget"));
	PromptWidget->SetupAttachment(InteractSphere);
	PromptWidget->SetRelativeLocation(FVector(0.0f, 0.0f, 160.0f));
	PromptWidget->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PromptWidget->SetVisibility(false); //hidden until the player walks up

	RespawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(InteractSphere);
	RespawnPoint->SetRelativeLocation(FVector(150.0f, 0.0f, 100.0f)); //in front of the shrine, above the floor
}

void ATideShrine::BeginPlay()
{
	Super::BeginPlay();

	InteractSphere->OnComponentBeginOverlap.AddDynamic(this, &ATideShrine::OnSphereBeginOverlap);
	InteractSphere->OnComponentEndOverlap.AddDynamic(this, &ATideShrine::OnSphereEndOverlap);

	
	//set lit before 
	if (const UCombatGameInstance* GI = Cast<UCombatGameInstance>(GetGameInstance()))
	{
		if (GI->IsShrineLit(GetShrineID()))
		{
			bLit = true;
			ShrineLight->SetIntensity(LitLightIntensity);
		}
	}

	RefreshPrompt();
}
#pragma endregion Setup

#pragma region Range
void ATideShrine::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		Player->SetNearbyShrine(this);
		SetPromptVisible(true);
	}
}

void ATideShrine::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		Player->ClearNearbyShrine(this);
		SetPromptVisible(false);
	}
}
#pragma endregion Range

#pragma region Resting
void ATideShrine::Rest(APlayerCharacter* Player)
{
	if (!Player)
	{
		return;
	}

	if (!bLit)
	{
		LightShrine(Player);
	}

	//Die after this = come back here
	Player->SetRespawnPoint(RespawnPoint->GetComponentTransform());

	//Refill stats
	for (const TSubclassOf<UGameplayEffect>& Effect : RestEffects)
	{
		Player->ApplyEffectToSelf(Effect);
	}

	if (RestSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RestSound, GetActorLocation());
	}

	SetPromptVisible(false); //menu is up
	Player->OpenShrineMenu(this);

	Player->SaveProgress(); 
}

void ATideShrine::LightShrine(APlayerCharacter* Player)
{
	bLit = true;
	if (UCombatGameInstance* GI = Cast<UCombatGameInstance>(GetGameInstance()))
	{
		GI->MarkShrineLit(GetShrineID());
	}
	ShrineLight->SetIntensity(LitLightIntensity);

	if (LightSound)
	{
		UGameplayStatics::PlaySound2D(this, LightSound);
	}

	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (PC && ShrineLitBannerClass)
	{
		ShrineLitBanner = CreateWidget<UUserWidget>(PC, ShrineLitBannerClass);
		if (ShrineLitBanner)
		{
			ShrineLitBanner->AddToViewport(10);
			GetWorldTimerManager().SetTimer(BannerTimer, this, &ATideShrine::HideBanner, BannerDuration, false);
		}
	}

	RefreshPrompt(); //"Light Shrine" -> "Rest"
}

void ATideShrine::HideBanner()
{
	if (ShrineLitBanner)
	{
		ShrineLitBanner->RemoveFromParent();
		ShrineLitBanner = nullptr;
	}
}
#pragma endregion Resting

#pragma region Prompt
void ATideShrine::SetPromptVisible(bool bVisible)
{
	if (PromptWidget)
	{
		PromptWidget->SetVisibility(bVisible);
	}
}

void ATideShrine::RefreshPrompt()
{
	if (UShrinePromptWidget* Prompt = Cast<UShrinePromptWidget>(PromptWidget->GetUserWidgetObject()))
	{
		Prompt->SetPrompt(ShrineName, bLit ? LitPromptText : UnlitPromptText);
	}
}
#pragma endregion Prompt

