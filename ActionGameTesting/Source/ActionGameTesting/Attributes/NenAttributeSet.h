// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "NenAttributeSet.generated.h"

/**
 *  Core attributes for every Nen character: health, energy, output.
 *
 *  Output is derived: Output = MaxOutput * OutputGear / MaxOutputGear. It is recomputed whenever
 *  MaxOutput or OutputGear changes, so effects should drive OutputGear rather than Output.
 */
UCLASS()
class ACTIONGAMETESTING_API UNenAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:

	/** Output gears are whole numbers in this range (from the attribute spec) */
	static constexpr float MinOutputGear = 1.0f;
	static constexpr float MaxOutputGear = 5.0f;

	UNenAttributeSet();

	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, Health);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, MaxHealth);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, Energy);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, MaxEnergy);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, EnergyRegen);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, Output);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, MaxOutput);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, OutputGear);
	ATTRIBUTE_ACCESSORS_BASIC(UNenAttributeSet, IncomingDamage);

	// UAttributeSet interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

protected:

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Health, Category="Nen|Health")
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MaxHealth, Category="Nen|Health")
	FGameplayAttributeData MaxHealth;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Energy, Category="Nen|Energy")
	FGameplayAttributeData Energy;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MaxEnergy, Category="Nen|Energy")
	FGameplayAttributeData MaxEnergy;

	/** Energy per second, applied by a periodic infinite effect */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_EnergyRegen, Category="Nen|Energy")
	FGameplayAttributeData EnergyRegen;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Output, Category="Nen|Output")
	FGameplayAttributeData Output;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MaxOutput, Category="Nen|Output")
	FGameplayAttributeData MaxOutput;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_OutputGear, Category="Nen|Output")
	FGameplayAttributeData OutputGear;

	/** Meta attribute: damage waiting to be turned into Health loss. Server-only, never replicated */
	UPROPERTY(BlueprintReadOnly, Category="Nen|Meta")
	FGameplayAttributeData IncomingDamage;

	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_Energy(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxEnergy(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_EnergyRegen(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_Output(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxOutput(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_OutputGear(const FGameplayAttributeData& OldValue);

private:

	/** Clamps a value to its attribute's allowed range. Returns NewValue unchanged for unclamped attributes */
	float ClampAttributeValue(const FGameplayAttribute& Attribute, float NewValue) const;

	/** Recomputes the derived Output from MaxOutput and OutputGear */
	void UpdateDerivedOutput();

	/** Keeps Status.Dead in sync with Health. Only the server sets it; the tag replicates */
	void UpdateDeadTag();
};
