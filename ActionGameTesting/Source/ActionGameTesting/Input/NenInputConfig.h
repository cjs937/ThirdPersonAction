// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "NenInputConfig.generated.h"

class UInputAction;

USTRUCT(BlueprintType)
struct FNenInputAction
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<const UInputAction> InputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(Categories="Input"))
	FGameplayTag InputTag;
};

/**
 *  Maps ability input actions to input tags. The character binds every entry and sends it to the input buffer.
 *  Move, look, jump, dash, slide and lock-on stay on AActionPlayerController and must not be listed here.
 */
UCLASS(BlueprintType)
class ACTIONGAMETESTING_API UNenInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(TitleProperty="InputTag"))
	TArray<FNenInputAction> AbilityInputActions;
};
