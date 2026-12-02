// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Input/NenInputBuffer.h"
#include "NenInputBufferComponent.generated.h"

class UNenAbilitySystemComponent;

/**
 *  Holds ability inputs briefly so presses made during recovery still fire.
 *
 *  Inputs only arrive from local input bindings, so in practice it only does work on the owning client.
 *  Its tick runs before the ASC's tick (tick prerequisite), so buffered inputs are handled before abilities update.
 */
UCLASS(ClassGroup=(Nen), meta=(BlueprintSpawnableComponent))
class ACTIONGAMETESTING_API UNenInputBufferComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNenInputBufferComponent();

	/** Queues a press or release of an ability input tag */
	void BufferInput(FGameplayTag InputTag, bool bPressed);

	/** Input tags currently held down */
	const TSet<FGameplayTag>& GetHeldInputTags() const { return HeldInputTags; }

	// UActorComponent interface
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	/** How long an input waits to be handled before it is dropped, in frames at 60 per second */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Nen|Input", meta=(ClampMin="0"))
	int32 BufferWindowFrames = 8;

private:

	UPROPERTY(Transient)
	TObjectPtr<UNenAbilitySystemComponent> AbilitySystemComponent;

	FNenInputBuffer Buffer;

	TSet<FGameplayTag> HeldInputTags;

	double GetWorldTime() const;
};
