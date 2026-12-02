// Fill out your copyright notice in the Description page of Project Settings.

#include "GameplayAbilitySystems/ElementalPowers/AffinityComponent.h"
#include "GameplayAbilitySystems/ElementalPowers/AffinityItemData.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"
#include "GameplayEffect.h"


UAffinityComponent::UAffinityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UAbilitySystemComponent* UAffinityComponent::GetOwnerASC() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

void UAffinityComponent::ApplyEffectClass(UAbilitySystemComponent* ASC, TSubclassOf<UGameplayEffect> EffectClass, const UObject* SourceObject)
{
	if (!ASC || !EffectClass)
	{
		return;
	}

	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddSourceObject(SourceObject);

	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(EffectClass, 1.f, Context);
	if (Spec.IsValid())
	{
		const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		if (Handle.IsValid())
		{
			GrantedEffects.Add(Handle);
		}
	}
}

bool UAffinityComponent::ApplyAffinity(const UAffinityItemData* Affinity)
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (!Affinity || !ASC)
	{
		return false;
	}

	// One affinity at a time: the new one replaces the old one.
	ClearAffinity(false);

	for (const TSubclassOf<UGameplayEffect>& EffectClass : Affinity->PassiveEffects)
	{
		ApplyEffectClass(ASC, EffectClass, Affinity);
	}

	CurrentAffinity = Affinity;
	OnAffinityChanged.Broadcast(CurrentAffinity);

	// TEMP (testing aid): confirms the passive effect really granted the tag.
	if (GEngine)
	{
		const bool bTagActive = Affinity->AffinityTag.IsValid() && ASC->HasMatchingGameplayTag(Affinity->AffinityTag);
		GEngine->AddOnScreenDebugMessage(-1, 5.f, bTagActive ? FColor::Green : FColor::Yellow,
			FString::Printf(TEXT("Affinity applied: %s (%s) - tag active on player: %s"),
				*Affinity->DisplayName.ToString(), *Affinity->AffinityTag.ToString(), bTagActive ? TEXT("Yes") : TEXT("NO")));
	}
	return true;
}

void UAffinityComponent::RemoveCurrentAffinity()
{
	ClearAffinity(true);
}

void UAffinityComponent::ClearAffinity(bool bBroadcast)
{
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		// Remove every active effect that came from an affinity asset. Searching the ability
		// system directly (instead of relying on stored handles) can't miss one.
		FGameplayEffectQuery Query;
		Query.CustomMatchDelegate.BindLambda([](const FActiveGameplayEffect& Effect)
		{
			return Cast<const UAffinityItemData>(Effect.Spec.GetContext().GetSourceObject()) != nullptr;
		});
		const int32 NumRemoved = ASC->RemoveActiveEffects(Query);

		// TEMP (testing aid)
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan,
				FString::Printf(TEXT("Cleared %d previous affinity effect(s)"), NumRemoved));
		}
	}
	GrantedEffects.Reset();

	const bool bHadAffinity = CurrentAffinity != nullptr;
	CurrentAffinity = nullptr;

	if (bBroadcast && bHadAffinity)
	{
		OnAffinityChanged.Broadcast(nullptr);
	}
}

