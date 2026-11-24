// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ActionCharacterTypes.h"
#include "ActionAnimationDriver.generated.h"

class ACharacter;
class UAnimMontage;

/**
 *  Decides how movement events (jump, dash, slide, landing) are shown by the animation system.
 *
 *  The character never plays animations directly. It sends every movement event to its Animation Driver,
 *  so the animation approach can be swapped without touching gameplay code:
 *  - UActionMontageAnimationDriver plays anim montages chosen in the editor.
 *  - For state machines, leave the driver empty (or make a Blueprint driver that only sets anim variables)
 *    and read the character's state from UActionAnimInstance in the Animation Blueprint.
 *
 *  Create a Blueprint subclass and override Handle Movement Event for custom behavior.
 */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, CollapseCategories)
class ACTIONGAMETESTING_API UActionAnimationDriver : public UObject
{
	GENERATED_BODY()

public:

	/** Called by the character for every movement event */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Animation")
	void HandleMovementEvent(ACharacter* Character, const FActionMovementEventContext& Context);
	virtual void HandleMovementEvent_Implementation(ACharacter* Character, const FActionMovementEventContext& Context);
};

/**
 *  Animation driver that plays anim montages for movement events.
 *  Every montage is optional. Events without a montage play nothing.
 */
UCLASS(BlueprintType, Blueprintable, EditInlineNew, meta=(DisplayName="Montage Animation Driver"))
class ACTIONGAMETESTING_API UActionMontageAnimationDriver : public UActionAnimationDriver
{
	GENERATED_BODY()

public:

	/** Montage for a jump from the ground */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Jump")
	FActionMontageSettings JumpMontage;

	/** Montage for a jump in the air (requires Jump Max Count > 1 on the character) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Jump")
	FActionMontageSettings AirJumpMontage;

	/** If true and Air Jump Montage is empty, air jumps play Jump Montage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Jump")
	bool bUseJumpMontageForAirJump = true;

	/** Montage played on landing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Jump")
	FActionMontageSettings LandMontage;

	/** Montages for each dash direction. Directions are relative to the character's facing when the dash starts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Dash")
	TMap<EActionDashDirection, FActionMontageSettings> DashMontages;

	/** If true, a diagonal dash with no montage uses its forward or backward montage instead */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Dash")
	bool bFallBackToCardinalDashMontage = true;

	/** If true, the dash montage is stopped when the dash movement ends. If false, it plays to the end */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Dash")
	bool bStopDashMontageOnDashEnd = false;

	/**
	 *  Montage played while sliding. To hold a pose for the whole slide, loop a section in the montage
	 *  (Montage Sections panel) and set Slide End Section to a section that plays the stand-up.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Slide")
	FActionMontageSettings SlideMontage;

	/** Section of the slide montage to jump to when the slide ends normally. If empty or missing, the montage is stopped */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Slide")
	FName SlideEndSection = NAME_None;

	/** Montage played while diving (slide pressed in the air). Loop a section in it to hold the pose until the dive ends */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Dive")
	FActionMontageSettings DiveMontage;

	/** If true, the dive montage is stopped when the dive ends. When the dive lands into a slide, the slide montage replaces it either way */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montages|Dive")
	bool bStopDiveMontageOnDiveEnd = true;

protected:

	/** Dash montage currently playing, if any */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Montages|State")
	TObjectPtr<UAnimMontage> ActiveDashMontage = nullptr;

	/** Blend out time of the active dash montage */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Montages|State")
	float ActiveDashBlendOutTime = 0.2f;

	/** Slide montage currently playing, if any */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Montages|State")
	TObjectPtr<UAnimMontage> ActiveSlideMontage = nullptr;

	/** Dive montage currently playing, if any */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Montages|State")
	TObjectPtr<UAnimMontage> ActiveDiveMontage = nullptr;

public:

	virtual void HandleMovementEvent_Implementation(ACharacter* Character, const FActionMovementEventContext& Context) override;

	/** Plays a montage on the character's mesh. Returns the montage if it started playing */
	UFUNCTION(BlueprintCallable, Category="Animation")
	static UAnimMontage* PlayMontage(ACharacter* Character, const FActionMontageSettings& Settings);

	/** Stops a montage on the character's mesh if it is playing */
	UFUNCTION(BlueprintCallable, Category="Animation")
	static void StopMontage(ACharacter* Character, UAnimMontage* Montage, float BlendOutTime);

protected:

	/** Finds the montage settings for a dash direction, using the cardinal fallback if enabled */
	const FActionMontageSettings* FindDashMontage(EActionDashDirection Direction) const;

	void HandleDashEnd(ACharacter* Character);
	void HandleSlideEnd(ACharacter* Character, bool bInterrupted);
};
