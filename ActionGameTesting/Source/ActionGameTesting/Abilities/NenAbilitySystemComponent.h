// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "NenAbilitySystemComponent.generated.h"

/**
 *  Project ASC. Kept as its own class so input-tag routing and other Nen-specific helpers
 *  have a home without touching the engine class.
 */
UCLASS(ClassGroup=(Nen), meta=(BlueprintSpawnableComponent))
class ACTIONGAMETESTING_API UNenAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:

	UNenAbilitySystemComponent();
};
