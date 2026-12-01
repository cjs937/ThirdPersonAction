// Fill out your copyright notice in the Description page of Project Settings.

#include "Attributes/NenAttributeSet.h"
#include "Core/NenGameplayTags.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UNenAttributeSet::UNenAttributeSet()
{
	// Gear must start inside its range; real starting values come from the loadout's startup effect.
	InitOutputGear(MinOutputGear);
}

void UNenAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// REPNOTIFY_Always so predicted local changes are still reconciled when the server sends the same value.
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, Energy, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, MaxEnergy, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, EnergyRegen, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, Output, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, MaxOutput, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UNenAttributeSet, OutputGear, COND_None, REPNOTIFY_Always);
}

void UNenAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	NewValue = ClampAttributeValue(Attribute, NewValue);
}

void UNenAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	// Lowering a max must pull the current value down with it.
	if (Attribute == GetMaxHealthAttribute() && GetHealth() > NewValue)
	{
		SetHealth(NewValue);
	}
	else if (Attribute == GetMaxEnergyAttribute() && GetEnergy() > NewValue)
	{
		SetEnergy(NewValue);
	}

	if (Attribute == GetMaxOutputAttribute() || Attribute == GetOutputGearAttribute())
	{
		UpdateDerivedOutput();
	}

	if (Attribute == GetHealthAttribute())
	{
		UpdateDeadTag();
	}
}

void UNenAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayAttribute& Attribute = Data.EvaluatedData.Attribute;

	if (Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = GetIncomingDamage();
		SetIncomingDamage(0.0f);

		if (Damage > 0.0f)
		{
			SetHealth(FMath::Clamp(GetHealth() - Damage, 0.0f, GetMaxHealth()));
		}
		return;
	}

	// Instant effects write the base value, which PreAttributeChange never sees, so clamp it here too.
	if (Attribute == GetHealthAttribute()
		|| Attribute == GetEnergyAttribute()
		|| Attribute == GetOutputAttribute()
		|| Attribute == GetOutputGearAttribute())
	{
		UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
		if (ASC)
		{
			const float Base = ASC->GetNumericAttributeBase(Attribute);
			const float Clamped = ClampAttributeValue(Attribute, Base);
			if (Clamped != Base)
			{
				ASC->SetNumericAttributeBase(Attribute, Clamped);
			}
		}
	}
}

float UNenAttributeSet::ClampAttributeValue(const FGameplayAttribute& Attribute, float NewValue) const
{
	if (Attribute == GetHealthAttribute())
	{
		return FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	if (Attribute == GetEnergyAttribute())
	{
		return FMath::Clamp(NewValue, 0.0f, GetMaxEnergy());
	}
	if (Attribute == GetOutputAttribute())
	{
		return FMath::Clamp(NewValue, 0.0f, GetMaxOutput());
	}
	if (Attribute == GetOutputGearAttribute())
	{
		return FMath::Clamp(FMath::RoundToFloat(NewValue), MinOutputGear, MaxOutputGear);
	}
	return NewValue;
}

void UNenAttributeSet::UpdateDerivedOutput()
{
	SetOutput(GetMaxOutput() * GetOutputGear() / MaxOutputGear);
}

void UNenAttributeSet::UpdateDeadTag()
{
	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (!ASC || !ASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	// Driven by Health itself, so the tag lives exactly as long as Health is 0.
	const int32 DeadCount = GetHealth() <= 0.0f ? 1 : 0;
	ASC->SetLooseGameplayTagCount(NenGameplayTags::Status_Dead, DeadCount, EGameplayTagReplicationState::TagOnly);
}

void UNenAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, Health, OldValue);
}

void UNenAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, MaxHealth, OldValue);
}

void UNenAttributeSet::OnRep_Energy(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, Energy, OldValue);
}

void UNenAttributeSet::OnRep_MaxEnergy(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, MaxEnergy, OldValue);
}

void UNenAttributeSet::OnRep_EnergyRegen(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, EnergyRegen, OldValue);
}

void UNenAttributeSet::OnRep_Output(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, Output, OldValue);
}

void UNenAttributeSet::OnRep_MaxOutput(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, MaxOutput, OldValue);
}

void UNenAttributeSet::OnRep_OutputGear(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UNenAttributeSet, OutputGear, OldValue);
}
