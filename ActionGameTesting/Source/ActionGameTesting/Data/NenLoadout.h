// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/NenAbilityData.h"
#include "NenLoadout.generated.h"

class UGameplayEffect;

/**
 *  Everything a character starts with: its abilities and the effects that set its starting attributes.
 *  Granted on the server when the character is possessed.
 */
UCLASS(BlueprintType)
class ACTIONGAMETESTING_API UNenLoadout : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	/** Abilities granted on spawn. Each one's input tag is stored on its spec for the input buffer */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abilities")
	TArray<TObjectPtr<UNenAbilityData>> Abilities;

	/** Instant effect that sets the starting attribute values */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Attributes")
	TSubclassOf<UGameplayEffect> StartupAttributesEffect;

	/** Periodic infinite effect that adds EnergyRegen to Energy */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Attributes")
	TSubclassOf<UGameplayEffect> EnergyRegenEffect;
};
