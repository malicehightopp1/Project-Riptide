// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayAbilitySystems/Characters/Player/PlayerCharacter.h"
#include "TideShrine.generated.h"

UCLASS()
class ATideShrine : public AActor
{
	GENERATED_BODY()

public:
	ATideShrine();

	void Rest(APlayerCharacter* Player);

	void SetPromptVisible(bool bVisible);

	UFUNCTION(BlueprintPure, Category = "Shrine") bool IsLit() const { return bLit; }

	UPROPERTY(EditAnywhere, Category = "Shrine") FName ShrineID;
	FName GetShrineID() const { return ShrineID.IsNone() ? GetFName() : ShrineID; }
	
	//----------------------------------------------------------------------------------//
	//									Settings
	//----------------------------------------------------------------------------------//
	UPROPERTY(EditAnywhere, Category = "Shrine") FText ShrineName = FText::FromString(TEXT("Tide Shrine"));
	
	UPROPERTY(EditDefaultsOnly, Category = "Shrine") TArray<TSubclassOf<class UGameplayEffect>> RestEffects;

	UPROPERTY(EditDefaultsOnly, Category = "Shrine|UI") FText UnlitPromptText = FText::FromString(TEXT("Light Shrine"));
	UPROPERTY(EditDefaultsOnly, Category = "Shrine|UI") FText LitPromptText = FText::FromString(TEXT("Rest"));

	UPROPERTY(EditDefaultsOnly, Category = "Shrine|UI") TSubclassOf<UUserWidget> ShrineLitBannerClass;
	UPROPERTY(EditDefaultsOnly, Category = "Shrine|UI") float BannerDuration = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Shrine|Feel") TObjectPtr<USoundBase> LightSound;
	UPROPERTY(EditDefaultsOnly, Category = "Shrine|Feel") TObjectPtr<USoundBase> RestSound;
	UPROPERTY(EditDefaultsOnly, Category = "Shrine|Feel") float LitLightIntensity = 8000.0f;

protected:
	virtual void BeginPlay() override;

	//----------------------------------------------------------------------------------//
	//									Components
	//----------------------------------------------------------------------------------//
	
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<class USphereComponent> InteractSphere;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Mesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<class UPointLightComponent> ShrineLight;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<class UWidgetComponent> PromptWidget;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<class UArrowComponent> RespawnPoint;

private:
	UFUNCTION() void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION() void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void LightShrine(APlayerCharacter* Player);
	void RefreshPrompt();
	void HideBanner();

	bool bLit = false;
	
	UPROPERTY() TObjectPtr<UUserWidget> ShrineLitBanner;
	FTimerHandle BannerTimer;
};
