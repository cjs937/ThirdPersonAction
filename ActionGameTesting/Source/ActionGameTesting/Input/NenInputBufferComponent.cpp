// Fill out your copyright notice in the Description page of Project Settings.

#include "Input/NenInputBufferComponent.h"
#include "Abilities/NenAbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"

UNenInputBufferComponent::UNenInputBufferComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UNenInputBufferComponent::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent = Cast<UNenAbilitySystemComponent>(
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()));

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->PrimaryComponentTick.AddPrerequisite(this, PrimaryComponentTick);
	}
}

void UNenInputBufferComponent::BufferInput(FGameplayTag InputTag, bool bPressed)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	if (bPressed)
	{
		HeldInputTags.Add(InputTag);
	}
	else
	{
		HeldInputTags.Remove(InputTag);
	}

	Buffer.Add(InputTag, bPressed, GetWorldTime());
}

void UNenInputBufferComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!AbilitySystemComponent || Buffer.GetEntries().IsEmpty())
	{
		return;
	}

	UNenAbilitySystemComponent* ASC = AbilitySystemComponent;
	Buffer.Process(GetWorldTime(), BufferWindowFrames,
		[ASC](const FGameplayTag& Tag) { return ASC->TryAbilityInputPressed(Tag); },
		[ASC](const FGameplayTag& Tag) { ASC->AbilityInputReleased(Tag); });
}

double UNenInputBufferComponent::GetWorldTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}
