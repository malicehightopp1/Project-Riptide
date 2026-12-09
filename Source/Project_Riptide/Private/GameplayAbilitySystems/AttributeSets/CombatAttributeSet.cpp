// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/AttributeSets/CombatAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "GameplayAbilitySystems/Characters/BaseCharacter.h"
#include "GameplayAbilitySystems/ElementalPowers/ConsumableGameplayTags.h"

UCombatAttributeSet::UCombatAttributeSet()
{
	//Initing all base values
	InitVitality(1.0f);
	InitEndurance(1.0f);
	InitMind(1.0f);
	InitCharacterLevel(1.0f);
	InitWeaponDamageMultiplier(1.0f);
	InitPowerDamageMultiplier(1.0f); 
	
	//Flasks
	InitMaxHealthFlasks(3.0f);
	InitHealthFlasks(3.0f);
	InitMaxManaFlasks(2.0f);
	InitManaFlasks(2.0f);
}

void UCombatAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	//Current values can never go above their max or below 0 - just clamp, never apply mods here
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetHealthFlasksAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealthFlasks());
	}
	else if (Attribute == GetManaFlasksAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxManaFlasks());
	}
}

void UCombatAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	//A max went DOWN (debuff, class swap) -> pull the current value down with it
	//Done here, after the change, so it can't loop back into itself
	auto ClampCurrentToMax = [this](const FGameplayAttribute& CurrentAttr, float CurrentValue, float NewMax)
	{
		if (CurrentValue > NewMax)
		{
			if (UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
			{
				ASC->ApplyModToAttribute(CurrentAttr, EGameplayModOp::Override, NewMax);
			}
		}
	};

	if (Attribute == GetMaxHealthAttribute())
	{
		ClampCurrentToMax(GetHealthAttribute(), GetHealth(), NewValue);
	}
	else if (Attribute == GetMaxStaminaAttribute())
	{
		ClampCurrentToMax(GetStaminaAttribute(), GetStamina(), NewValue);
	}
	else if (Attribute == GetMaxManaAttribute())
	{
		ClampCurrentToMax(GetManaAttribute(), GetMana(), NewValue);
	}
	else if (Attribute == GetMaxHealthFlasksAttribute())
	{
		ClampCurrentToMax(GetHealthFlasksAttribute(), GetHealthFlasks(), NewValue);
	}
	else if (Attribute == GetMaxManaFlasksAttribute())
	{
		ClampCurrentToMax(GetManaFlasksAttribute(), GetManaFlasks(), NewValue);
	}
}

void UCombatAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
	const FGameplayAttribute& Attribute = Data.EvaluatedData.Attribute;
	
	if (Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = GetIncomingDamage();
		SetIncomingDamage(0.0f); //consumes damage and reset it
		
		if (Damage <= 0.0f)
		{
			return;
		}
		// Jose added this for consume affinity invulnerability ---
		if (Data.Target.HasMatchingGameplayTag(ConsumableTags::State_Invulnerable.GetTag()))
		{
			return;
		}
		// --------------------------------------------------------
		const float OldHealth = GetHealth();
		const float NewHealth = FMath::Clamp(OldHealth - Damage, 0.0f, GetMaxHealth());
		SetHealth(NewHealth);
		
		if (ABaseCharacter* Owner = Cast<ABaseCharacter>(GetOwningActor()))
		{
			Owner->ShowDamageNumber(Damage);
			if (NewHealth > 0.0f)
			{
				Owner->OnHitReceived(Data.EffectSpec.GetContext().GetOriginalInstigator(), Damage);
			}
		}
		//Player death called
		if (OldHealth > 0.0f && NewHealth <= 0.0f)
		{
			HandleDeath(Data);
		}
	}
	else if (Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	else if (Attribute == GetStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.0f, GetMaxStamina()));
	}
	else if (Attribute == GetManaAttribute()) //Brandin - this was bugged with max mana but fixed now
	{
		SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
	}
}

float UCombatAttributeSet::GetXPCostForLevel(float CurrentLevel)
{
	return FMath::FloorToFloat(2.0f * FMath::Pow(CurrentLevel, 2.3f) + 84.0f);
}

void UCombatAttributeSet::HandleDeath(const FGameplayEffectModCallbackData& Data)
{
	const FGameplayEffectContextHandle Context = Data.EffectSpec.GetContext();
	AActor* Killer = Context.GetOriginalInstigator();

	//Pay this character's XPReward to whoever killed it
	UAbilitySystemComponent* KillerASC = Context.GetOriginalInstigatorAbilitySystemComponent();
	if (KillerASC && KillerASC != GetOwningAbilitySystemComponent() && KillerASC->HasAttributeSetForAttribute(GetXPAttribute()) && GetXPReward() > 0.0f)
	{
		const float KillerXP = KillerASC->GetNumericAttributeBase(GetXPAttribute());
		KillerASC->SetNumericAttributeBase(GetXPAttribute(), KillerXP + GetXPReward());
	}

	if (ABaseCharacter* OwnerCharacter = Cast<ABaseCharacter>(GetOwningActor()))
	{
		OwnerCharacter->OnDeath(Killer);
	}
}
