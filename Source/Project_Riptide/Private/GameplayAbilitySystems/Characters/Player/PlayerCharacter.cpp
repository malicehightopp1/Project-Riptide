// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"

#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameplayAbilitySystems/Characters/Enemies/EnemyCharacter.h"
#include "GameplayAbilitySystems/Components/MeleeHitBoxComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityComponent.h"
#include "GameplayAbilitySystems/Widgets/PlayerHUDWidget.h"
#include "GameplayAbilitySystems/Widgets/StatsMenuWidget.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableInteractComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableGameplayTags.h"
#include "GameplayAbilitySystems/SaveManagers/RiptideSaveGame.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"
#include "GameplayAbilitySystems/Widgets/PauseWidget/PauseMenuWidget.h"
#include "GameplayAbilitySystems/Widgets/RespawnWidgets/DeathScreenWidget.h"
#include "GameplayAbilitySystems/Widgets/RespawnWidgets/ShrineMenuWidget.h"
#include "Kismet/GameplayStatics.h"

APlayerCharacter::APlayerCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) //this super is required because the base class constructor has it as well
{
	//false till we do movement
	PrimaryActorTick.bCanEverTick = true; 
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	//----------------------------------------------------------------------------------//
	//									Player rotation
	//----------------------------------------------------------------------------------//
	
	//Setting rotation settings
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	
	//fixing camera rotation and allowing animations to work properly
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f,720.0f,0.0f);
	
	//----------------------------------------------------------------------------------//
	//									Camera Setup
	//----------------------------------------------------------------------------------//

	//Camera Boom setup
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	
	//Arm Length
	CameraBoom->TargetArmLength = DefaultTargetArmLength;
	CameraBoom->TargetOffset = FVector(DefaultCameraOffset);
	
	//Rotation
	CameraBoom->bUsePawnControlRotation = true;
	
	//Camera Lag
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = DefaultCameraLagSpeed;
	

	//Camera Component setup
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(CameraBoom);
	
	// Consumable Setup
	ConsumableInteract = CreateDefaultSubobject<UConsumableInteractComponent>(TEXT("ConsumableInteract"));
	
	//Jumping setup
	GetCharacterMovement()->JumpZVelocity = 250.0f; //jump height
	GetCharacterMovement()->AirControl = 0.35f;     //how much you can steer mid-air
	JumpMaxHoldTime = 0.2f; 
	
	//----------------------------------------------------------------------------------//
	//									Movement feel
	//----------------------------------------------------------------------------------//'
	
	GetCharacterMovement()->MaxAcceleration = 1500.0f;        
	GetCharacterMovement()->BrakingDecelerationWalking = 1400.0f; 
	GetCharacterMovement()->GroundFriction = 6.0f;             
	GetCharacterMovement()->bUseSeparateBrakingFriction = true;
	GetCharacterMovement()->BrakingFriction = 2.0f;        
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f); 
}

#pragma region Player UI
void APlayerCharacter::ToggleStatsMenu()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !StatsMenuClass)
	{
		return;
	}
	
	//Make the menu the first time it's opened
	if (!StatsMenu)
	{
		StatsMenu = CreateWidget<UStatsMenuWidget>(PC, StatsMenuClass);
	}
	if (!StatsMenu)
	{
		return;
	}
	
	if (bStatsMenuOpen)
	{
		//Close - back to playing
		StatsMenu->RemoveFromParent();
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		PC->SetIgnoreLookInput(false);
		bStatsMenuOpen = false;
	}
	else
	{
		//Open - menu gets focus so it can catch Tab/Escape to close
		StatsMenu->AddToViewport();
		StatsMenu->RefreshMenu();
		
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(StatsMenu->TakeWidget());
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);
		PC->SetIgnoreLookInput(true);
		bStatsMenuOpen = true;
	}
	
	// Jose also added this Region of Code------------
	
	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}
	//------------------------------------------------
}

void APlayerCharacter::OnAbilitySystemInitialized()
{
	Super::OnAbilitySystemInitialized();
	CombatAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetXPAttribute()).AddUObject(this, &APlayerCharacter::HandleXPChanged);

	LoadProgress(); //Continue -> restore level, stats, affinity, shrine

	//Only the local player gets a HUD, and only once
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !PlayerHUDClass || PlayerHUD)
	{
		return;
	}

	PlayerHUD = CreateWidget<UPlayerHUDWidget>(PC, PlayerHUDClass);
	if (PlayerHUD)
	{
		PlayerHUD->AddToViewport();
		PlayerHUD->InitFromAbilitySystem(GetAbilitySystemComponent());
	}
}
#pragma endregion 

#pragma region Player Progression

float APlayerCharacter::GetXPCostForNextLevel() const
{
	if (!CombatAttributeSet)
	{
		return 0.0f;
	}
	return UCombatAttributeSet::GetXPCostForLevel(CombatAttributeSet->GetCharacterLevel());
}

void APlayerCharacter::HandleXPChanged(const FOnAttributeChangeData& Data)
{
	CheckForLevelUp();
}

void APlayerCharacter::CheckForLevelUp()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || bIsLevelingUp)
	{
		return;
	}
	bIsLevelingUp = true; //changing XP below fires HandleXPChanged again - this ignores it
	
	const FGameplayAttribute XPAttr = UCombatAttributeSet::GetXPAttribute();
	const FGameplayAttribute LevelAttr = UCombatAttributeSet::GetCharacterLevelAttribute();
	const FGameplayAttribute PointsAttr = UCombatAttributeSet::GetStatPointsAttribute();
	
	float XP = ASC->GetNumericAttributeBase(XPAttr);
	float Cost = GetXPCostForNextLevel();
	bool bLeveledUp = false;
	
	//Keep leveling while there's enough XP (a big kill can give more than one level)
	while (Cost > 0.0f && XP >= Cost)
	{
		XP -= Cost;
		ASC->SetNumericAttributeBase(LevelAttr, ASC->GetNumericAttributeBase(LevelAttr) + 1.0f);
		ASC->SetNumericAttributeBase(PointsAttr, ASC->GetNumericAttributeBase(PointsAttr) + StatPointsPerLevel);
		Cost = GetXPCostForNextLevel(); //new level = new cost
		bLeveledUp = true;
	}
	
	//Leftover XP carries over
	if (bLeveledUp)
	{
		ASC->SetNumericAttributeBase(XPAttr, XP);
	}
	
	bIsLevelingUp = false;
	
	//If the menu is open, show the new numbers
	if (bLeveledUp && bStatsMenuOpen && StatsMenu)
	{
		StatsMenu->RefreshMenu();
	}
}
#pragma endregion

#pragma region Player Gameplay Effects
void APlayerCharacter::HandleStatsMenuInput(const struct FInputActionValue& InputActionValue)
{
	ToggleStatsMenu();
}

TSubclassOf<UGameplayEffect> APlayerCharacter::GetStatsEffect() const
{
	//Warrior by default, so PIE straight into the open-world map still works
	ECharacterClass ChosenClass = ECharacterClass::Warrior;
	if (const UCombatGameInstance* GI = Cast<UCombatGameInstance>(GetGameInstance()))
	{
		ChosenClass = GI->SelectedClass;
	}

	const TSubclassOf<UGameplayEffect>* ClassEffect = ClassEffects.Find(ChosenClass);
	return ClassEffect ? *ClassEffect : nullptr;
}

bool APlayerCharacter::TrySpendStatPoint(FGameplayAttribute Stat)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}
	
	//Only the three spendable stats
	const bool bIsSpendableStat = Stat == UCombatAttributeSet::GetVitalityAttribute() || Stat == UCombatAttributeSet::GetEnduranceAttribute() || Stat == UCombatAttributeSet::GetMindAttribute();
	if (!bIsSpendableStat)
	{
		return false;
	}
	
	//Need at least 1 point
	const float Points = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetStatPointsAttribute());
	if (Points < 1.0f)
	{
		return false;
	}
	
	//-1 point, +1 stat
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetStatPointsAttribute(), Points - 1.0f);
	ASC->SetNumericAttributeBase(Stat, ASC->GetNumericAttributeBase(Stat) + 1.0f);
	return true;
}
#pragma endregion

#pragma region Player Locomotion/Input Actions

void APlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);

		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(PlayerInputMappingContext, 0);
		}
	}
}

void APlayerCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		//Player Look
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleLookInput);
		
		//Player Move
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleMoveInput);

		//Player Jump
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::HandleJumpInput);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		
		//Make sure exists first
		if (StatsMenuAction)
		{
			EnhancedInputComponent->BindAction(StatsMenuAction, ETriggerEvent::Started, this, &APlayerCharacter::HandleStatsMenuInput);
			UE_LOG(LogTemp,Warning,TEXT("Stats menu action has been binded"))
		}

		// Jose Added this Region of Code-----------------------------------------------
		
		//Consumable hold-to-interact
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started,   this, &APlayerCharacter::HandleInteractPressed);
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &APlayerCharacter::HandleInteractReleased);
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Canceled,  this, &APlayerCharacter::HandleInteractReleased);
		}
		//------------------------------------------------------------------------------
		
		UE_LOG(LogTemp, Warning, TEXT("Input Actions Have been binded!"))
		
		//For input binding of the abilties
		for (const TPair<TObjectPtr<UInputAction>, FGameplayTag>& AbilityInput : AbilityInputActions)
		{
			if (!AbilityInput.Key)
			{
				continue;
			}
			EnhancedInputComponent->BindAction(AbilityInput.Key.Get(), ETriggerEvent::Started,   this, &APlayerCharacter::HandleAbilityInputPressed,  AbilityInput.Value);
			EnhancedInputComponent->BindAction(AbilityInput.Key.Get(), ETriggerEvent::Completed, this, &APlayerCharacter::HandleAbilityInputReleased, AbilityInput.Value);
		}
		
		//Player lock on to enemies
		if (LockOnAction)
		{
			EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Started, this, &APlayerCharacter::HandleLockOnInput);
		}
		
		//Player pause action
		if (PauseAction)
		{
			EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &APlayerCharacter::HandlePauseInput);
		}
	}
}
void APlayerCharacter::HandleAbilityInputPressed(FGameplayTag InputTag)
{
	// Jose Added this to know when the player is in the Consuming state ---
	if (CombatAbilitySystemComponent && CombatAbilitySystemComponent->HasMatchingGameplayTag(ConsumableTags::State_Consuming.GetTag()))
	{
		return;
	}
	//----------------------------------------------------------------------
	if (bStatsMenuOpen)
	{
		return;
	}
	if (CombatAbilitySystemComponent)
	{
		CombatAbilitySystemComponent->AbilityInputTagPressed(InputTag);
	}
}

void APlayerCharacter::HandleAbilityInputReleased(FGameplayTag InputTag)
{
	if (CombatAbilitySystemComponent)
	{
		CombatAbilitySystemComponent->AbilityInputTagReleased(InputTag);
	}
}

// Jose also added this Region of Code---------------------------------

void APlayerCharacter::HandleInteractPressed(const struct FInputActionValue& InputActionValue)
{
	// Jose Added this to know when the player is in the Consuming state ---
	if (CombatAbilitySystemComponent && CombatAbilitySystemComponent->HasMatchingGameplayTag(ConsumableTags::State_Consuming.GetTag()))
	{
		return;
	}
	//----------------------------------------------------------------------
	
	if (bStatsMenuOpen || bShrineMenuOpen)
	{
		return;
	}

	if (ATideShrine* Shrine = NearbyShrine.Get())
	{
		Shrine->Rest(this);
		return;
	}

	if (ConsumableInteract)
	{
		ConsumableInteract->BeginHold();
	}
}

void APlayerCharacter::HandleInteractReleased(const struct FInputActionValue& InputActionValue)
{
	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}
}

//----------------------------------------------------------------------

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	RespawnPoint = GetActorTransform();
	
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		//Set input mode on spawn pretty much
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->AddMappingContext(PlayerInputMappingContext, 0);
			}
		}
	}
}

#pragma region Lockon
void APlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AController* PC = GetController();
	AEnemyCharacter* Target = LockedTarget.Get();
	const UAbilitySystemComponent* TargetASC = Target ? Target->GetAbilitySystemComponent() : nullptr;

	//Target died, despawned or got too far -> unlock
	if (!PC || !TargetASC || TargetASC->HasMatchingGameplayTag(CombatTags::State_Dead) || GetDistanceTo(Target) > LockOnRange * 1.25f)
	{
		SetLockedTarget(nullptr);
		return;
	}

	FRotator LookAt = (Target->GetActorLocation() - CameraComponent->GetComponentLocation()).Rotation();
	LookAt.Pitch += LockOnPitch;
	PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), LookAt, DeltaSeconds, LockOnInterpSpeed));
}

void APlayerCharacter::HandleLockOnInput(const struct FInputActionValue& InputActionValue)
{
	SetLockedTarget(LockedTarget.IsValid() ? nullptr : FindLockOnTarget()); //press again to unlock
}

void APlayerCharacter::SetLockedTarget(class AEnemyCharacter* NewTarget)
{
	if (LockedTarget.IsValid())
	{
		LockedTarget->SetLockOnMarkerVisible(false);
	}
	LockedTarget = NewTarget;

	const bool bLocked = NewTarget != nullptr;
	if (bLocked)
	{
		NewTarget->SetLockOnMarkerVisible(true);
	}

	//Locked: face the target and strafe. Unlocked: turn toward where you run
	GetCharacterMovement()->bOrientRotationToMovement = !bLocked;
	GetCharacterMovement()->bUseControllerDesiredRotation = bLocked;
	SetActorTickEnabled(bLocked);
}

void APlayerCharacter::OnDeath(AActor* Killer)
{
	if (!CombatAbilitySystemComponent || CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Dead))
	{
		return;
	}
	Super::OnDeath(Killer); //cancels abilities, adds State.Dead, stops movement

	SetLockedTarget(nullptr);
	CloseShrineMenu();
	if (MeleeHitbox)
	{
		MeleeHitbox->EndTrace();
	}
	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}

	//Unspent XP is lost - remember how much for the death screen
	float XPLost = 0.0f;
	if (bLoseXPOnDeath)
	{
		XPLost = CombatAbilitySystemComponent->GetNumericAttributeBase(UCombatAttributeSet::GetXPAttribute());
		CombatAbilitySystemComponent->SetNumericAttributeBase(UCombatAttributeSet::GetXPAttribute(), 0.0f);
	}

	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage, 1.0, DeathStartSection);
		
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			Anim->Montage_SetNextSection(DeathStartSection, DeathLoopSection, DeathMontage); 
			Anim->Montage_SetNextSection(DeathLoopSection, DeathLoopSection, DeathMontage); 
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);

		//Hide the bars, show the death screen
		if (PlayerHUD)
		{
			PlayerHUD->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (DeathScreenClass)
		{
			DeathScreen = CreateWidget<UDeathScreenWidget>(PC, DeathScreenClass);
			if (DeathScreen)
			{
				DeathScreen->Setup(RespawnDelay, XPLost);
				DeathScreen->AddToViewport(5);
			}
		}
	}

	GetWorldTimerManager().SetTimer(RespawnTimer, this, &APlayerCharacter::Respawn, RespawnDelay, false);
}

void APlayerCharacter::Respawn()
{
	if (DeathScreen)
	{
		DeathScreen->RemoveFromParent();
		DeathScreen = nullptr;
	}
	if (PlayerHUD)
	{
		PlayerHUD->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	StopAnimMontage();

	SetActorLocationAndRotation(RespawnPoint.GetLocation(), RespawnPoint.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	CombatAbilitySystemComponent->RemoveLooseGameplayTag(CombatTags::State_Dead);
	ApplyEffectToSelf(RefillVitalsEffect); //full HP/stamina/mana

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		EnableInput(PC);
		PC->SetControlRotation(RespawnPoint.Rotator());
	}
}

class AEnemyCharacter* APlayerCharacter::FindLockOnTarget() const
{
	AEnemyCharacter* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	const FVector CamLocation = CameraComponent->GetComponentLocation();
	const FVector CamForward = CameraComponent->GetForwardVector().GetSafeNormal2D();

	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		AEnemyCharacter* Enemy = *It;
		const UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
		if (!EnemyASC || EnemyASC->HasMatchingGameplayTag(CombatTags::State_Dead))
		{
			continue;
		}

		const float Distance = GetDistanceTo(Enemy);
		const float Facing = FVector::DotProduct(CamForward, (Enemy->GetActorLocation() - CamLocation).GetSafeNormal2D());
		if (Distance > LockOnRange || Facing < 0.5f)
		{
			continue; //too far, or not in front of the camera
		}

		//Close to screen center beats close to you
		const float Score = Distance * (2.0f - Facing);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Enemy;
		}
	}
	return Best;
}

#pragma endregion Lockon
void APlayerCharacter::HandleLookInput(const struct FInputActionValue& InputActionValue)
{
	if (LockedTarget.IsValid()) return;
	
	FVector2D InputAction = InputActionValue.Get<FVector2D>(); //grabbing the input value from the mouse and right stick (Look input)
	
	//Adding rotation using the above vector
	AddControllerYawInput(InputAction.X);
	AddControllerPitchInput(InputAction.Y);
}

void APlayerCharacter::HandleMoveInput(const struct FInputActionValue& InputActionValue)
{
	FVector2D InputAction = InputActionValue.Get<FVector2D>(); //grabs the X and Y values which represent movement directions
	
	if (InputAction.SizeSquared() > 1.0f)
	{
		InputAction.Normalize();
	}
	
	//This handles all movement and allows the player to move diagnally
	AddMovementInput(GetMoveFWDdirection()* InputAction.Y + GetRightDirection() * InputAction.X);
}

void APlayerCharacter::HandleJumpInput(const struct FInputActionValue& InputActionValue)
{
	// Jose Added this to know when the player is in the Consuming state ---
	if (CombatAbilitySystemComponent && CombatAbilitySystemComponent->HasMatchingGameplayTag(ConsumableTags::State_Consuming.GetTag()))
	{
		return;
	}
	// ---------------------------------------------------------------------
	
	if (CombatAbilitySystemComponent && (CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Attacking) || CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Drinking)))
	{
		return; //finish the attack/drink first
	}
	Jump(); //We don't need a "HandleJumpInput" technically we could just call jump, but for consistency we will use it 
}
#pragma endregion Player Locomotion/Input Actions

#pragma region Getters

//----------------------------------------------------------------------------------//
//									Locomotion Getters
//----------------------------------------------------------------------------------//

FVector APlayerCharacter::GetRightDirection() const
{
	return CameraComponent->GetRightVector();
}

FVector APlayerCharacter::GetLookFWDVector() const
{
	return CameraComponent->GetForwardVector();
}

FVector APlayerCharacter::GetMoveFWDdirection() const
{
	return FVector::CrossProduct(GetRightDirection(), FVector::UpVector);
}
#pragma endregion Getters

#pragma region Shrines
void APlayerCharacter::SetNearbyShrine(ATideShrine* Shrine)
{
	NearbyShrine = Shrine;
}

void APlayerCharacter::ClearNearbyShrine(ATideShrine* Shrine)
{
	if (NearbyShrine.Get() == Shrine)
	{
		NearbyShrine.Reset(); //only forget it if it's the one we're standing at
	}
}

void APlayerCharacter::OpenShrineMenu(ATideShrine* Shrine)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !ShrineMenuClass || bShrineMenuOpen)
	{
		return;
	}

	if (!ShrineMenu)
	{
		ShrineMenu = CreateWidget<UShrineMenuWidget>(PC, ShrineMenuClass);
	}
	if (!ShrineMenu)
	{
		return;
	}

	SetLockedTarget(nullptr);
	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}
	GetCharacterMovement()->StopMovementImmediately();

	ShrineMenu->Setup(Shrine, this);
	ShrineMenu->AddToViewport();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ShrineMenu->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
	bShrineMenuOpen = true;
}

void APlayerCharacter::CloseShrineMenu()
{
	if (!bShrineMenuOpen)
	{
		return;
	}
	bShrineMenuOpen = false;

	if (ShrineMenu)
	{
		ShrineMenu->RemoveFromParent();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	if (ATideShrine* Shrine = NearbyShrine.Get())
	{
		Shrine->SetPromptVisible(true);
	}
}
#pragma endregion Shrines

#pragma region Pause
void APlayerCharacter::HandlePauseInput(const FInputActionValue& InputActionValue)
{
	//Escape closes whatever menu is already open before it pauses
	if (bStatsMenuOpen)
	{
		ToggleStatsMenu();
		return;
	}
	if (bShrineMenuOpen)
	{
		CloseShrineMenu();
		return;
	}
	if (bPauseMenuOpen)
	{
		ClosePauseMenu();
		return;
	}
	OpenPauseMenu();
}

void APlayerCharacter::OpenPauseMenu()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PauseMenuClass || bPauseMenuOpen)
	{
		return;
	}

	//Make the menu the first time it's opened
	if (!PauseMenu)
	{
		PauseMenu = CreateWidget<UPauseMenuWidget>(PC, PauseMenuClass);
	}
	if (!PauseMenu)
	{
		return;
	}

	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}

	PauseMenu->AddToViewport(20); //above the HUD, banners and death screen

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PauseMenu->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);

	UGameplayStatics::SetGamePaused(this, true); //freezes enemies, timers, abilities
	bPauseMenuOpen = true;
}

void APlayerCharacter::ClosePauseMenu()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	bPauseMenuOpen = false;

	if (PauseMenu)
	{
		PauseMenu->RemoveFromParent();
	}

	UGameplayStatics::SetGamePaused(this, false);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}
#pragma endregion Pause

#pragma region Save Load
void APlayerCharacter::SaveProgress()
{
	UCombatGameInstance* GI = Cast<UCombatGameInstance>(GetGameInstance());
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	URiptideSaveGame* Save = Cast<URiptideSaveGame>(UGameplayStatics::CreateSaveGameObject(URiptideSaveGame::StaticClass()));
	if (!GI || !ASC || !Save)
	{
		return;
	}

	Save->SelectedClass = GI->SelectedClass;

	Save->CharacterLevel = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetCharacterLevelAttribute());
	Save->XP = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetXPAttribute());
	Save->StatPoints = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetStatPointsAttribute());
	Save->Vitality = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetVitalityAttribute());
	Save->Endurance = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetEnduranceAttribute());
	Save->Mind = ASC->GetNumericAttributeBase(UCombatAttributeSet::GetMindAttribute());

	if (const UAffinityComponent* Affinity = FindComponentByClass<UAffinityComponent>())
	{
		Save->AffinityAsset = FSoftObjectPath(Affinity->GetCurrentAffinityData()); //null = empty path
	}

	Save->RespawnTransform = RespawnPoint;
	Save->bHasRespawnPoint = true;
	Save->LitShrines = GI->LitShrines;
	Save->DefeatedBosses = GI->DefeatedBosses;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, RiptideSave::SlotName, 0);
	UE_LOG(LogTemp, Log, TEXT("[SAVE] %s"), bSaved ? TEXT("Game saved") : TEXT("SAVE FAILED"));
}

void APlayerCharacter::LoadProgress()
{
	UCombatGameInstance* GI = Cast<UCombatGameInstance>(GetGameInstance());
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!GI || !GI->PendingLoad || !ASC)
	{
		return; //New Game, or PIE straight into the level
	}
	const URiptideSaveGame* Save = GI->PendingLoad;

	//Writing Level and XP shouldn't trigger level-ups halfway through
	bIsLevelingUp = true;
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetCharacterLevelAttribute(), Save->CharacterLevel);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetXPAttribute(), Save->XP);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetStatPointsAttribute(), Save->StatPoints);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetVitalityAttribute(), Save->Vitality);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetEnduranceAttribute(), Save->Endurance);
	ASC->SetNumericAttributeBase(UCombatAttributeSet::GetMindAttribute(), Save->Mind);
	bIsLevelingUp = false;

	//Stats may have raised max HP/stamina/mana
	ApplyEffectToSelf(RefillVitalsEffect);

	//Affinity back = powers back (PowerComponent listens for this)
	if (UAffinityComponent* Affinity = FindComponentByClass<UAffinityComponent>())
	{
		if (const UAffinityItemData* AffinityData = Cast<UAffinityItemData>(Save->AffinityAsset.TryLoad()))
		{
			Affinity->ApplyAffinity(AffinityData);
		}
	}

	//Wake up at the last shrine
	if (Save->bHasRespawnPoint)
	{
		RespawnPoint = Save->RespawnTransform;
		SetActorLocationAndRotation(RespawnPoint.GetLocation(), RespawnPoint.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* PC = GetController())
		{
			PC->SetControlRotation(RespawnPoint.Rotator());
		}
	}

	GI->PendingLoad = nullptr; //applied - don't apply it again
}
#pragma endregion Save Load

#pragma region Attack Tokens
bool APlayerCharacter::TryReserveAttackToken(AActor* Attacker)
{
	if (!Attacker)
	{
		return false;
	}

	//Forget enemies that died or despawned while holding a token
	AttackTokenHolders.RemoveAll([](const TWeakObjectPtr<AActor>& Holder)
	{
		const ABaseCharacter* Enemy = Cast<ABaseCharacter>(Holder.Get());
		return !Enemy || !Enemy->CombatAbilitySystemComponent || Enemy->CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Dead);
	});

	const TWeakObjectPtr<AActor> Key(Attacker);
	if (AttackTokenHolders.Contains(Key))
	{
		return true; //already has one
	}
	if (AttackTokenHolders.Num() >= MaxAttackers)
	{
		return false; //wait your turn
	}

	AttackTokenHolders.Add(Key);
	return true;
}

void APlayerCharacter::ReleaseAttackToken(AActor* Attacker)
{
	AttackTokenHolders.Remove(TWeakObjectPtr<AActor>(Attacker));
}

void APlayerCharacter::OnHitReceived(AActor* Attacker, float Damage)
{
	Super::OnHitReceived(Attacker, Damage); 

	if (ConsumableInteract)
	{
		ConsumableInteract->CancelHold();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		const TSubclassOf<UCameraShakeBase> Shake = (IsHeavyHit(Damage) && HeavyHurtCameraShake) ? HeavyHurtCameraShake : HurtCameraShake;
		if (Shake)
		{
			PC->ClientStartCameraShake(Shake);
		}
	}
}
#pragma endregion Attack Tokens
