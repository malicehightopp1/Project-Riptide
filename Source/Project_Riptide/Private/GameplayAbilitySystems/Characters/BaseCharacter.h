// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySystems/AbilitySystemComponent/CombatAbilitysystemComponent.h"
#include "GameplayAbilitySystems/AttributeSets/CombatAttributeSet.h"
#include "GameplayAbilitySystems/Weapons/WeaponData.h"
#include "GameplayAbilitySystems/Widgets/DamageNumberWidget.h"
#include "BaseCharacter.generated.h"

UCLASS()
class ABaseCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter(const FObjectInitializer& ObjectInitializer);// Sets default values for this character's properties

	//----------------------------------------------------------------------------------//
	//									Ability system component
	//----------------------------------------------------------------------------------//
	
	//Ability system component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities") TObjectPtr<UCombatAbilitysystemComponent> CombatAbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities") TObjectPtr<UCombatAttributeSet> CombatAttributeSet;

	UPROPERTY(EditDefaultsOnly, Category = "Abilities") TSubclassOf<UGameplayEffect> StartupEffects;
	UPROPERTY(EditAnywhere, Category = "Abilities") float StartupEffectLevel = 1.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Abilities") TSubclassOf<UGameplayEffect> RefillVitalsEffect;
	UPROPERTY(EditDefaultsOnly, Category = "Abilities") TSubclassOf<UGameplayEffect> RegenEffect;
	
	//Damage Effect
	UPROPERTY(EditDefaultsOnly, Category = "Abilities|Effects") TSubclassOf<UGameplayEffect> DamageEffect;

	//Abilities to start with
	UPROPERTY(EditDefaultsOnly, Category = "Abilities") TArray<TSubclassOf<class UCombatGameplayAbility>> StartupAbilities;
	
	//applying effects
	void ApplyEffectToSelf(TSubclassOf<UGameplayEffect> EffectClass, float Level = 1.0f);
	
	//death stat handling
	virtual void OnDeath(AActor* Killer);
	//----------------------------------------------------------------------------------//
	//									Player movement
	//----------------------------------------------------------------------------------//
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CharacterMovement") class UBaseMovementComponent* BaseMovementComponent;

	//----------------------------------------------------------------------------------//
	//									Basic setup
	//----------------------------------------------------------------------------------//
	
	//Capsule Default Variables
	UPROPERTY(EditDefaultsOnly, Category = "CharacterMovement") float CapsuleInitWidth = 35.0f;
	UPROPERTY(EditDefaultsOnly, Category = "CharacterMovement") float CapsuleInitHeight = 90.0f;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<UDamageNumberWidget> DamageNumberWidget;
	UPROPERTY(EditDefaultsOnly, Category = "UI") FLinearColor DamageNumberWidgetColor = FLinearColor::White;
	
	void ShowDamageNumber(float Amount);

public:
	void FlashOverlay(class UMaterialInterface* Overlay, float Duration);
private:
	FTimerHandle OverlayTimer;
	
	//----------------------------------------------------------------------------------//
	//									Hit reactions
	//----------------------------------------------------------------------------------//
	
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TObjectPtr<UAnimMontage> HeavyHitReact;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TArray<TObjectPtr<UAnimMontage>> HitReactFromBack;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TArray<TObjectPtr<UAnimMontage>> HitReactFromLeft;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TArray<TObjectPtr<UAnimMontage>> HitReactFromRight;
	
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") float HeavyHitPercent = 0.2f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") float KnockbackStrength = 300.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") float HeavyKnockbackStrength = 700.0f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TObjectPtr<UMaterialInterface> HitFlashOverlay;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") float HitFlashDuration = 0.1f;


protected:
	bool IsHeavyHit(float Damage) const;
public:
	virtual void OnHitReceived(AActor* Attacker, float Damage);
	
public:
	//Combo ability
	UPROPERTY(EditDefaultsOnly, Category = "Combat") TArray<TObjectPtr<UAnimMontage>> HitReactMontages;
	void ApplyHitStop(float Duration);
	
private:
	FTimerHandle HitStopTimer;
	
protected:
	virtual void BeginPlay() override; // Called when the game starts or when spawned
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	
	//Startup abilities
	void GrantStartupAbilities();
	
	//Ability setup
	void InitAbilitySystem();
	void ApplyStartupEffects();
	bool bStartupEffectsApplied = false;
	
	virtual void OnAbilitySystemInitialized() {}
	
	virtual TSubclassOf<UGameplayEffect> GetStatsEffect() const { return nullptr; }
	
public:	
	virtual  UAbilitySystemComponent* GetAbilitySystemComponent() const override; //grabbing the ability system component for any child of this class
	
	//----------------------------------------------------------------------------------//
	//									Hitbox
	//----------------------------------------------------------------------------------//
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat") TObjectPtr<class UMeleeHitBoxComponent> MeleeHitbox;
	
	//----------------------------------------------------------------------------------//
	//									Weapon
	//----------------------------------------------------------------------------------//
	
public:
	UFUNCTION(BlueprintCallable, Category = "Weapon") void EquipWeapon(UWeaponData* NewWeapon);
	UFUNCTION(BlueprintPure, Category = "Weapon") UWeaponData* GetCurrentWeapon() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon") TObjectPtr<UStaticMeshComponent> WeaponMesh;
	
	UPROPERTY(EditDefaultsOnly, Category = "Weapon") TObjectPtr<UWeaponData> StartingWeapon;
private:
	UPROPERTY() TObjectPtr<UWeaponData> CurrentWeapon;
	FActiveGameplayEffectHandle WeaponEffectHandle;
};
