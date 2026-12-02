// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActionCharacter/ActionCharacter.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "NenCharacter.generated.h"

class UAbilitySystemComponent;
class UNenAbilitySystemComponent;
class UNenAttributeSet;
class UNenLoadout;
class UNenInputConfig;
class UNenInputBufferComponent;
class UGameplayEffect;

/**
 *  Action character with the Gameplay Ability System added.
 *
 *  Owns and wires the ASC, the attribute set and the loadout. Movement, camera, lock-on and
 *  animation all stay in AActionCharacter.
 */
UCLASS(Abstract)
class ACTIONGAMETESTING_API ANenCharacter : public AActionCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:

	ANenCharacter(const FObjectInitializer& ObjectInitializer);

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category="Nen|Abilities")
	UNenAbilitySystemComponent* GetNenAbilitySystemComponent() const { return AbilitySystemComponent; }

	UFUNCTION(BlueprintPure, Category="Nen|Attributes")
	UNenAttributeSet* GetAttributeSet() const { return AttributeSet; }

	UFUNCTION(BlueprintPure, Category="Nen|Input")
	UNenInputBufferComponent* GetInputBuffer() const { return InputBuffer; }

	// APawn interface
	virtual void PossessedBy(AController* NewController) override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:

	/** Abilities and starting effects granted to this character on the server */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Nen|Abilities")
	TObjectPtr<UNenLoadout> Loadout;

	/** Ability input actions bound by this character and sent to the input buffer */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Nen|Input")
	TObjectPtr<UNenInputConfig> InputConfig;

	void OnAbilityInputPressed(FGameplayTag InputTag);
	void OnAbilityInputReleased(FGameplayTag InputTag);

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Nen|Abilities", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UNenAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Nen|Attributes", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UNenAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Nen|Input", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UNenInputBufferComponent> InputBuffer;

	/** Set once the loadout has been applied, so re-possession doesn't stack effects */
	bool bLoadoutApplied = false;

	/** Server only: grants the loadout's abilities and applies its startup and regen effects */
	void ApplyLoadout();

	void ApplyEffectToSelf(TSubclassOf<UGameplayEffect> EffectClass);
};
