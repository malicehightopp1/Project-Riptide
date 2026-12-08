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

void ABaseCharacter::PlayHitReact()
{
	if (HitReactMontages.IsEmpty() || !CombatAbilitySystemComponent)
	{
		return;
	}
	//Dead, or bosses/heavy swings that can't be staggered
	if (CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_Dead) || CombatAbilitySystemComponent->HasMatchingGameplayTag(CombatTags::State_SuperArmor))
	{
		return;
	}
	if (MeleeHitbox)
	{
		MeleeHitbox->EndTrace(); //getting hit cancels your swing
	}
	PlayAnimMontage(HitReactMontages[FMath::RandRange(0, HitReactMontages.Num() - 1)]);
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
	
	OnAbilitySystemInitialized();
}

#pragma endregion On Possession

#pragma region Getters and setters
UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return CombatAbilitySystemComponent;
}
#pragma endregion Getters and setters
