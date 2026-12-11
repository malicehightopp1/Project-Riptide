// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/GameControllers/CombatGameInstance.h"
#include "NiagaraSystem.h"
#include "GameplayAbilitySystems/Weapons/WeaponData.h"
#include "PlayerCharacter.generated.h"

/**
 * 
 */
UCLASS()
class APlayerCharacter : public ABaseCharacter
{
	GENERATED_BODY()
	
public:
	void BeginPlay();
	
	APlayerCharacter(const FObjectInitializer& ObjectInitializer);
	
	//----------------------------------------------------------------------------------//
	//									Camera setup
	//----------------------------------------------------------------------------------//
	
	//Camera Boom
	UPROPERTY(EditDefaultsOnly, Category = "Camera | Boom") TObjectPtr<class USpringArmComponent> CameraBoom;
	UPROPERTY(EditAnywhere, Category = "Camera | Boom") float DefaultTargetArmLength = 450.0f;
	UPROPERTY(EditAnywhere, Category = "Camera | Boom") FVector DefaultCameraOffset = FVector(0.0f, 0.0f, 50.0f);
	UPROPERTY(EditAnywhere, Category = "Camera | Boom") float DefaultCameraLagSpeed = 10.0f;

	//Camera Component
	UPROPERTY(EditDefaultsOnly, Category = "Camera") TObjectPtr<class UCameraComponent> CameraComponent; //for component classes use the TObjectPtr - unreal preferred
	
	//----------------------------------------------------------------------------------//
	//										UI
	//----------------------------------------------------------------------------------//
public:
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<class UPlayerHUDWidget> PlayerHUDClass;
	void ToggleStatsMenu();
protected:
	virtual void OnAbilitySystemInitialized() override;
	
private:
	UPROPERTY() TObjectPtr<UPlayerHUDWidget> PlayerHUD;
	
	//Stats menu
	bool bStatsMenuOpen = false;
	
	//----------------------------------------------------------------------------------//
	//										Classes
	//----------------------------------------------------------------------------------//
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Abilities|Effects") TMap<ECharacterClass, TSubclassOf<UGameplayEffect>> ClassEffects;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<class UStatsMenuWidget> StatsMenuClass;
private:
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* StatsMenuAction;
	void HandleStatsMenuInput(const struct FInputActionValue& InputActionValue);
	
	UPROPERTY() TObjectPtr<UStatsMenuWidget> StatsMenu;
protected:   
	virtual TSubclassOf<UGameplayEffect> GetStatsEffect() const override;
	
	//----------------------------------------------------------------------------------//
	//							Player Progression and xp
	//----------------------------------------------------------------------------------//
public:
	UFUNCTION(BlueprintCallable, Category = "Leveling") bool TrySpendStatPoint(FGameplayAttribute Stat);
	UFUNCTION(BlueprintPure, Category = "Leveling") float GetXPCostForNextLevel() const;
	
	//Stat points you get each time you level up
	UPROPERTY(EditDefaultsOnly, Category = "Leveling") float StatPointsPerLevel = 1.0f;

private:
	void HandleXPChanged(const FOnAttributeChangeData& Data);
	void CheckForLevelUp();
	bool bIsLevelingUp = false; //stops CheckForLevelUp from running inside itself
	
	//----------------------------------------------------------------------------------//
	//							Player movement & input
	//----------------------------------------------------------------------------------//
protected:
	virtual void NotifyControllerChanged() override; //begin play can fail to set the inputs so its better to put it in here
	
private:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;	// Called to bind functionality to input

	//Player movement & look functions
	void HandleLookInput(const struct FInputActionValue& InputActionValue);
	void HandleMoveInput(const struct FInputActionValue& InputActionValue);
	void HandleJumpInput(const struct FInputActionValue& InputActionValue);
	
	//Abilties inputs
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (Categories = "Input")) TMap<TObjectPtr<class UInputAction>, FGameplayTag> AbilityInputActions;

	//Ability input pressed
	void HandleAbilityInputPressed(FGameplayTag InputTag);
	void HandleAbilityInputReleased(FGameplayTag InputTag);
	
	//Getters for movement
	FVector GetRightDirection() const;
	FVector GetLookFWDVector() const;
	FVector GetMoveFWDdirection() const;
	
	//Mapping context
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputMappingContext* PlayerInputMappingContext;
	
	//Input actions
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* LookAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* MoveAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* JumpAction;
	
	//----------------------------------------------------------------------------------//
	//									Consumables
	//----------------------------------------------------------------------------------//
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Consumables") TObjectPtr<class UConsumableInteractComponent> ConsumableInteract;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* InteractAction;
	void HandleInteractPressed(const struct FInputActionValue& InputActionValue);
	void HandleInteractReleased(const struct FInputActionValue& InputActionValue);
	
	//----------------------------------------------------------------------------------//
	//									Lock-on
	//----------------------------------------------------------------------------------//
public:
	
	virtual void Tick(float DeltaSeconds) override;
	
	UFUNCTION(BlueprintPure, Category = "LockOn") bool IsLockedOn() const { return LockedTarget.IsValid(); }
	AActor* GetLockedTarget() const;
private:
	
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* LockOnAction;
	UPROPERTY(EditDefaultsOnly, Category = "LockOn") float LockOnRange = 1500.0f;
	UPROPERTY(EditDefaultsOnly, Category = "LockOn") float LockOnInterpSpeed = 10.0f;
	UPROPERTY(EditDefaultsOnly, Category = "LockOn") float LockOnPitch = -15.0f; //tilt camera down a bit
	
	TWeakObjectPtr<class AEnemyCharacter> LockedTarget;
	
	void HandleLockOnInput(const struct FInputActionValue& InputActionValue);
	class AEnemyCharacter* FindLockOnTarget() const;
	void SetLockedTarget(class AEnemyCharacter* NewTarget);
	
	//----------------------------------------------------------------------------------//
	//									Death & Respawn
	//----------------------------------------------------------------------------------//
public: 
	virtual void OnDeath(AActor* Killer) override;
	//Shrines (checkpoints) call this
	UFUNCTION(BlueprintCallable, Category = "Death") void SetRespawnPoint(const FTransform& NewPoint) { RespawnPoint = NewPoint; }
private:
	UPROPERTY(EditDefaultsOnly, Category = "Death") TObjectPtr<UAnimMontage> DeathMontage; //turn off Auto Blend Out so the body stays down
	UPROPERTY(EditDefaultsOnly, Category = "Death") FName DeathStartSection = TEXT("Start");
	UPROPERTY(EditDefaultsOnly, Category = "Death") FName DeathLoopSection = TEXT("Loop");
	
	UPROPERTY(EditDefaultsOnly, Category = "Death") TSubclassOf<class UDeathScreenWidget> DeathScreenClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Death") float RespawnDelay = 4.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Death") bool bLoseXPOnDeath = true; //souls-style tension
	
	UPROPERTY() TObjectPtr<class UDeathScreenWidget> DeathScreen;
	
	FTransform RespawnPoint;
	FTimerHandle RespawnTimer;
	
	void Respawn();
	
	//----------------------------------------------------------------------------------//
	//									Shrines
	//----------------------------------------------------------------------------------//
public:
	void SetNearbyShrine(class ATideShrine* Shrine);
	void ClearNearbyShrine(class ATideShrine* Shrine);
	void OpenShrineMenu(class ATideShrine* Shrine);
	void CloseShrineMenu();
	bool IsShrineMenuOpen() const { return bShrineMenuOpen; }
private:
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<class UShrineMenuWidget> ShrineMenuClass;
	UPROPERTY() TObjectPtr<class UShrineMenuWidget> ShrineMenu;
	TWeakObjectPtr<class ATideShrine> NearbyShrine;
	bool bShrineMenuOpen = false;
	
	//----------------------------------------------------------------------------------//
	//									Pause
	//----------------------------------------------------------------------------------//
public:
	
	void OpenPauseMenu();
	void ClosePauseMenu();
private:
	UPROPERTY(EditDefaultsOnly, Category = "Input") class UInputAction* PauseAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<class UPauseMenuWidget> PauseMenuClass;
	UPROPERTY() TObjectPtr<class UPauseMenuWidget> PauseMenu;
	
	bool bPauseMenuOpen = false;
	void HandlePauseInput(const struct FInputActionValue& InputActionValue);
	
	//----------------------------------------------------------------------------------//
	//									Save / Load
	//----------------------------------------------------------------------------------//
public:
	//Shrines call this on rest
	void SaveProgress();
private:
	void LoadProgress();
	
	//----------------------------------------------------------------------------------//
	//									Attack tokens
	//----------------------------------------------------------------------------------//
public:
	//Enemies ask before attacking - only MaxAttackers can attack at once
	bool TryReserveAttackToken(AActor* Attacker);
	void ReleaseAttackToken(AActor* Attacker);
private:
	UPROPERTY(EditDefaultsOnly, Category = "Combat") int32 MaxAttackers = 2;
	TArray<TWeakObjectPtr<AActor>> AttackTokenHolders;
	
	//----------------------------------------------------------------------------------//
	//									Getting hit
	//----------------------------------------------------------------------------------//
public:
	virtual void OnHitReceived(AActor* Attacker, float Damage) override;
private:
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TSubclassOf<class UCameraShakeBase> HurtCameraShake;
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Hit React") TSubclassOf<class UCameraShakeBase> HeavyHurtCameraShake;
};
