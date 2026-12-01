// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NenAbilityData.generated.h"

/**
 *  Describes one ability as data.
 *
 *  Empty stub: UHT needs the class to exist for UNenLoadout's Abilities array.
 *  Spec 04 adds the fields (AbilityClass, InputTag, frame data, costs, effects, tags).
 */
UCLASS(BlueprintType)
class ACTIONGAMETESTING_API UNenAbilityData : public UPrimaryDataAsset
{
	GENERATED_BODY()
};
