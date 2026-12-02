// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "NenAbilitySystemComponent.generated.h"

/**
 *  Project ASC. Adds input-tag routing: abilities are found by the input tag stored in their spec's
 *  dynamic source tags when they are granted.
 */
UCLASS(ClassGroup=(Nen), meta=(BlueprintSpawnableComponent))
class ACTIONGAMETESTING_API UNenAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:

	UNenAbilitySystemComponent();

	/** The granted ability spec whose input tag matches, or null */
	FGameplayAbilitySpec* FindAbilitySpecForInputTag(const FGameplayTag& InputTag);

	/**
	 *  Press of an ability input. Forwards the press if the ability is already active, otherwise tries
	 *  to activate it. Returns true if the press was handled (forwarded or activated).
	 */
	bool TryAbilityInputPressed(const FGameplayTag& InputTag);

	/** Release of an ability input. Forwarded to the ability if it is active */
	void AbilityInputReleased(const FGameplayTag& InputTag);

	// UAbilitySystemComponent interface
	virtual void AbilitySpecInputPressed(FGameplayAbilitySpec& Spec) override;
	virtual void AbilitySpecInputReleased(FGameplayAbilitySpec& Spec) override;
};
