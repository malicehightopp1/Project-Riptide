// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/BaseCharacter.h"

#include "Camera/CameraComponent.h"
#include "CharacterMovement/BaseMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameplayAbilitySystems/Components/MeleeHitBoxComponent.h"
#include "GameplayAbilitySystems/GameplayAbilities/CombatGameplayAbility.h"
#include "GameplayAbilitySystems/Tags/CombatGameplayTags.h"
#include "GameplayAbilitySystems/Widgets/DamageNumberActor.h"

#pragma region Init Setup
// Sets default values
ABaseCharacter::ABaseCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UBaseMovementComponent>(ACharacter::CharacterMovementComponentName))
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	//----------------------------------------------------------------------------------//
	//							Ability system component Setup
	//----------------------------------------------------------------------------------//
	
	//Ability system Component
	CombatAbilitySystemComponent = CreateDefaultSubobject<UCombatAbilitysystemComponent>(TEXT("CombatAbilitySystemComponent"));
	CombatAttributeSet = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("CombatAttributeSet"));
	
	//----------------------------------------------------------------------------------//
	//									Movement Setup
	//----------------------------------------------------------------------------------//
	
	//Character Movement
	//this is setting the character movement to be our custom one
	BaseMovementComponent = CastChecked<UBaseMovementComponent>(GetMovementComponent()); //The castChecked will let you know immediatly if the cast fails instead of failing silently 
	
	//Initial Capsule size
	GetCapsuleComponent()->InitCapsuleSize(CapsuleInitWidth,CapsuleInitHeight);
	
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	
	MeleeHitbox = CreateDefaultSubobject<UMeleeHitBoxComponent>(TEXT("MeleeHitbox"));
	
	//weapons
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh());
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); //the hitbox does the hitting
}

void ABaseCharacter::ApplyEffectToSelf(TSubclassOf<UGameplayEffect> EffectClass, float Level)
{
	if (!EffectClass || !CombatAbilitySystemComponent)
	{
		return;
	}

	FGameplayEffectContextHandle Context = CombatAbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);	

	const FGameplayEffectSpecHandle Spec = CombatAbilitySystemComponent->MakeOutgoingSpec(EffectClass, Level, Context);
	if (Spec.IsValid())
	{
		CombatAbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void ABaseCharacter::OnDeath(AActor* Killer)
{
	if (!CombatAbilitySystemComponent || CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Dead))
	{
		return; //already dead
	}

	CombatAbilitySystemComponent->CancelAllAbilities();
	CombatAbilitySystemComponent->AddLooseGameplayTag(CombatTags::State_Dead);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
}

void ABaseCharacter::ShowDamageNumber(float Amount)
{
	if (!DamageNumberWidget || Amount <= 0.0f)
	{
		return;
	}
	
	const FVector SpawnLocation = GetActorLocation() + FVector(FMath::RandRange(-30.0f, 30.0f), FMath::RandRange(-30.0f, 30.0f), GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 20.0f);
	
	if (ADamageNumberActor* Number = GetWorld()->SpawnActor<ADamageNumberActor>(ADamageNumberActor::StaticClass(), SpawnLocation, FRotator::ZeroRotator))
	{
		Number->Init(Amount, DamageNumberWidgetColor, DamageNumberWidget);
	}
}

void ABaseCharacter::FlashOverlay(class UMaterialInterface* Overlay, float Duration)
{
	if (!Overlay || !GetMesh() || Duration <= 0.0f)
	{
		return;
	}

	GetMesh()->SetOverlayMaterial(Overlay);
	GetWorldTimerManager().SetTimer(OverlayTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (GetMesh()) {GetMesh()->SetOverlayMaterial(nullptr);}}), Duration, false);
}

void ABaseCharacter::ApplyHitStop(float Duration)
{
	if (Duration <= 0.0f)
	{
		return;
	}
	CustomTimeDilation = 0.05f;
	GetWorldTimerManager().SetTimer(HitStopTimer, FTimerDelegate::CreateWeakLambda(this, [this](){CustomTimeDilation = 1.0f;}), Duration, false);
}

// Called when the game starts or when spawned
void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	if (MeleeHitbox)
	{
		MeleeHitbox->SetTraceSource(GetMesh()); //sockets live on the character mesh for now
	}
}
#pragma endregion Init Setup

#pragma region On Possession
void ABaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	InitAbilitySystem();
}

void ABaseCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	
	InitAbilitySystem();
}

void ABaseCharacter::GrantStartupAbilities()
{
	if (!CombatAbilitySystemComponent) return;

	for (const TSubclassOf<UCombatGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}

		//Level 1, no input ID (we use input tags instead), this character as the source
		CombatAbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
	}
}

void ABaseCharacter::InitAbilitySystem()
{
	if (!CombatAbilitySystemComponent) return;

	UE_LOG(LogTemp, Warning, TEXT("InitAbilitySystem called on %s"), *GetName());
	
	//NOTE: this is for initting the abilties and actor info, the owner and the avatar
	CombatAbilitySystemComponent->InitAbilityActorInfo(this, this);

	if (HasAuthority())
	{
		ApplyStartupEffects();
	}
}

void ABaseCharacter::ApplyStartupEffects()
{
	if (bStartupEffectsApplied || !CombatAbilitySystemComponent)
	{
		return;
	}
	
	bStartupEffectsApplied = true;

	ApplyEffectToSelf(GetStatsEffect(), StartupEffectLevel); 
	ApplyEffectToSelf(StartupEffects, StartupEffectLevel); 
	ApplyEffectToSelf(RefillVitalsEffect); 
	ApplyEffectToSelf(RegenEffect); 
	
	if (GEngine && CombatAttributeSet)
	{
		GEngine->AddOnScreenDebugMessage(-1, 15.0f, FColor::Green, FString::Printf(TEXT("HP %.0f / %.0f   |   Stamina %.0f / %.0f   |   Mana %.0f / %.0f"),CombatAttributeSet->GetHealth(),  CombatAttributeSet->GetMaxHealth(),CombatAttributeSet->GetStamina(), CombatAttributeSet->GetMaxStamina(),CombatAttributeSet->GetMana(),    CombatAttributeSet->GetMaxMana()));
	}
	
	GrantStartupAbilities();   
	
	EquipWeapon(StartingWeapon);
	OnAbilitySystemInitialized();
}

#pragma endregion On Possession

#pragma region Getters and setters
UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return CombatAbilitySystemComponent;
}
#pragma endregion Getters and setters

#pragma region Hit Reactions
bool ABaseCharacter::IsHeavyHit(float Damage) const
{
	const float MaxHealth = CombatAttributeSet ? CombatAttributeSet->GetMaxHealth() : 0.0f;
	return MaxHealth > 0.0f && Damage >= MaxHealth * HeavyHitPercent;
}

void ABaseCharacter::OnHitReceived(AActor* Attacker, float Damage)
{
	if (!CombatAbilitySystemComponent || CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Dead))
	{
		return;
	}

	FlashOverlay(HitFlashOverlay, HitFlashDuration);
	if (CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_SuperArmor))
	{
		return;
	}

	const bool bHeavy = IsHeavyHit(Damage);

	FVector ToAttacker = Attacker ? (Attacker->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (ToAttacker.IsNearlyZero())
	{
		ToAttacker = GetActorForwardVector();
	}

	const float Push = bHeavy ? HeavyKnockbackStrength : KnockbackStrength;
	if (Push > 0.0f)
	{
		LaunchCharacter(-ToAttacker * Push + FVector(0.0f, 0.0f, bHeavy ? 150.0f : 0.0f), true, false);
	}

	if (MeleeHitbox)
	{
		MeleeHitbox->EndTrace();
	}

	UAnimMontage* Montage = nullptr;
	if (bHeavy && HeavyHitReact)
	{
		Montage = HeavyHitReact;
	}
	else
	{
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(
			FVector::DotProduct(ToAttacker, GetActorRightVector()),
			FVector::DotProduct(ToAttacker, GetActorForwardVector())));

		const TArray<TObjectPtr<UAnimMontage>>* List = &HitReactMontages; //front / default
		if (FMath::Abs(Angle) > 135.0f && !HitReactFromBack.IsEmpty())
		{
			List = &HitReactFromBack;
		}
		else if (Angle > 45.0f && Angle <= 135.0f && !HitReactFromRight.IsEmpty())
		{
			List = &HitReactFromRight;
		}
		else if (Angle < -45.0f && Angle >= -135.0f && !HitReactFromLeft.IsEmpty())
		{
			List = &HitReactFromLeft;
		}

		if (!List->IsEmpty())
		{
			Montage = (*List)[FMath::RandRange(0, List->Num() - 1)];
		}
	}

	//Playing it interrupts whatever montage was running (attack, drink) - that ability ends
	if (Montage)
	{
		PlayAnimMontage(Montage);
	}
}
#pragma endregion Hit Reactions

#pragma region Weapon
UWeaponData* ABaseCharacter::GetCurrentWeapon() const
{
	return CurrentWeapon;
}

void ABaseCharacter::EquipWeapon(UWeaponData* NewWeapon)
{
	//Take off the old weapon's stat effect
	if (CombatAbilitySystemComponent && WeaponEffectHandle.IsValid())
	{
		CombatAbilitySystemComponent->RemoveActiveGameplayEffect(WeaponEffectHandle);
		WeaponEffectHandle.Invalidate();
	}

	CurrentWeapon = NewWeapon;

	//Put it in the hand
	WeaponMesh->SetStaticMesh(NewWeapon ? NewWeapon->WorldMesh.Get() : nullptr);
	if (NewWeapon)
	{
		WeaponMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, NewWeapon->AttachSocket);
	}

	//Swings now trace the weapon
	if (MeleeHitbox)
	{
		if (NewWeapon)
		{
			MeleeHitbox->SetWeapon(WeaponMesh, NewWeapon->TraceStartSocket, NewWeapon->TraceEndSocket, NewWeapon->TraceRadius);
		}
		else
		{
			MeleeHitbox->SetWeapon(nullptr, NAME_None, NAME_None, -1.0f);
		}
	}

	//New weapon's stat effect
	if (NewWeapon && NewWeapon->EquipEffect && CombatAbilitySystemComponent)
	{
		FGameplayEffectContextHandle Context = CombatAbilitySystemComponent->MakeEffectContext();
		Context.AddSourceObject(this);
		const FGameplayEffectSpecHandle Spec = CombatAbilitySystemComponent->MakeOutgoingSpec(NewWeapon->EquipEffect, 1.0f, Context);
		if (Spec.IsValid())
		{
			WeaponEffectHandle = CombatAbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	}
}
#pragma endregion Weapon
