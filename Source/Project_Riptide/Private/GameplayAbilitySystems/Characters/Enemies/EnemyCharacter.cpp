// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Enemies/EnemyCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayAbilitySystems/Components/MeleeHitBoxComponent.h"
#include "GameplayAbilitySystems/Widgets/PlayerHUDWidget.h"

AEnemyCharacter::AEnemyCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned; //placed AND spawned enemies get a brain

	//Turn with the controller, so SetFocus makes it face the player
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 350.0f;
	
	//Health bar UI
	HealthBarWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidget"));
	HealthBarWidget->SetupAttachment(RootComponent);
	HealthBarWidget->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	HealthBarWidget->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarWidget->SetDrawSize(FVector2D(120.0f, 12.0f));
	
	//Lock on UI 
	LockOnMarker = CreateDefaultSubobject<UWidgetComponent>(TEXT("LockOnMarker"));
	LockOnMarker->SetupAttachment(RootComponent);
	LockOnMarker->SetWidgetSpace(EWidgetSpace::Screen);
	LockOnMarker->SetDrawSize(FVector2D(32.0f, 32.0f));
	LockOnMarker->SetVisibility(false);
}

void AEnemyCharacter::SetLockOnMarkerVisible(bool bVisible)
{
	if (LockOnMarker)
	{
		LockOnMarker->SetVisibility(bVisible);
	}
}

TSubclassOf<UGameplayEffect> AEnemyCharacter::GetStatsEffect() const
{
	return EnemyStatsEffect;
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UPlayerHUDWidget* HealthBar = Cast<UPlayerHUDWidget>(HealthBarWidget->GetUserWidgetObject()))
	{
		HealthBar->InitFromAbilitySystem(GetAbilitySystemComponent());
	}
}

void AEnemyCharacter::OnDeath(AActor* Killer)
{
	UE_LOG(LogTemp, Warning, TEXT("[DEATH] EnemyCharacter::OnDeath on %s"), *GetName());
	Super::OnDeath(Killer); 

	if (HealthBarWidget)
	{
		HealthBarWidget->SetVisibility(false);
	}

	if (MeleeHitbox)
	{
		MeleeHitbox->EndTrace();//swing that was mid-trace can't keep hitting after death
	}

	//Stop the AI and stop blocking the player
	DetachFromControllerPendingDestroy();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	//Ragdoll the body
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);

	SetLifeSpan(CorpseLifeSpan);
}
