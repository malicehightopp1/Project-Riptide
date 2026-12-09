// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilitySystems/Characters/Animations/ANS_GrantTag.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

static UAbilitySystemComponent* FindGrantTagASC(USkeletalMeshComponent* MeshComp)
{
	return MeshComp ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(MeshComp->GetOwner()) : nullptr;
}

void UANS_GrantTag::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	UAbilitySystemComponent* ASC = FindGrantTagASC(MeshComp);
	if (ASC && Tag.IsValid())
	{
		ASC->AddLooseGameplayTag(Tag);
	}
}

void UANS_GrantTag::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	UAbilitySystemComponent* ASC = FindGrantTagASC(MeshComp);
	if (ASC && Tag.IsValid())
	{
		ASC->RemoveLooseGameplayTag(Tag);
	}
}

FString UANS_GrantTag::GetNotifyName_Implementation() const
{
	return Tag.IsValid() ? Tag.ToString() : TEXT("Grant Tag"); //shows the tag name on the timeline
}