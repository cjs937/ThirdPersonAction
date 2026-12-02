// Fill out your copyright notice in the Description page of Project Settings.

#include "Abilities/NenAbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"

namespace
{
	/** Prediction key of the running instance, so replicated input events reach the right activation */
	FPredictionKey GetActivationPredictionKey(const FGameplayAbilitySpec& Spec)
	{
		const UGameplayAbility* Instance = Spec.GetPrimaryInstance();
		return Instance ? Instance->GetCurrentActivationInfo().GetActivationPredictionKey() : FPredictionKey();
	}
}

UNenAbilitySystemComponent::UNenAbilitySystemComponent()
{
}

FGameplayAbilitySpec* UNenAbilitySystemComponent::FindAbilitySpecForInputTag(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return nullptr;
	}

	for (FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
	{
		if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			return &Spec;
		}
	}
	return nullptr;
}

bool UNenAbilitySystemComponent::TryAbilityInputPressed(const FGameplayTag& InputTag)
{
	FGameplayAbilitySpec* Spec = FindAbilitySpecForInputTag(InputTag);
	if (!Spec)
	{
		return false;
	}

	if (Spec->IsActive())
	{
		AbilitySpecInputPressed(*Spec);
		return true;
	}

	// Marked pressed before activating so the ability sees its input as held on its first frame.
	Spec->InputPressed = true;
	const bool bActivated = TryActivateAbility(Spec->Handle);
	if (!bActivated)
	{
		Spec->InputPressed = false;
	}
	return bActivated;
}

void UNenAbilitySystemComponent::AbilityInputReleased(const FGameplayTag& InputTag)
{
	if (FGameplayAbilitySpec* Spec = FindAbilitySpecForInputTag(InputTag))
	{
		AbilitySpecInputReleased(*Spec);
	}
}

void UNenAbilitySystemComponent::AbilitySpecInputPressed(FGameplayAbilitySpec& Spec)
{
	Super::AbilitySpecInputPressed(Spec);

	// The engine only pipes input to the instance. Invoking the replicated event is what wakes
	// WaitInputPress tasks (same approach as Lyra).
	if (Spec.IsActive())
	{
		InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, Spec.Handle, GetActivationPredictionKey(Spec));
	}
}

void UNenAbilitySystemComponent::AbilitySpecInputReleased(FGameplayAbilitySpec& Spec)
{
	Super::AbilitySpecInputReleased(Spec);

	if (Spec.IsActive())
	{
		InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, Spec.Handle, GetActivationPredictionKey(Spec));
	}
}
