// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActionCharacterTypes.generated.h"

class UAnimMontage;

/**
 *  Direction of a dash relative to the direction the character was facing when the dash started.
 *  The enum order is clockwise starting at Forward so it can be computed from an angle.
 */
UENUM(BlueprintType)
enum class EActionDashDirection : uint8
{
	Forward,
	ForwardRight,
	Right,
	BackwardRight,
	Backward,
	BackwardLeft,
	Left,
	ForwardLeft
};

/** What a dash should do when it is requested without any movement input */
UENUM(BlueprintType)
enum class EActionNoInputDashBehavior : uint8
{
	/** Dash in the direction the character is facing */
	Forward,

	/** Dash away from the direction the character is facing (backstep) */
	Backward,

	/** Do not dash */
	None
};

/** Movement events that are reported to gameplay code and to the animation layer */
UENUM(BlueprintType)
enum class EActionMovementEvent : uint8
{
	/** Jump performed from the ground (or during coyote time) */
	Jump,

	/** Additional jump performed in the air (requires Jump Max Count > 1 on the character) */
	AirJump,

	/** Character landed on walkable ground after falling */
	Land,

	DashStart,
	DashEnd,

	SlideStart,
	SlideEnd,

	/** Downward dive started in the air (slide pressed while airborne) */
	DiveStart,

	/** Dive ended. bInterrupted is false when it ended by landing, true when released or cancelled */
	DiveEnd
};

/** Information about a movement event */
USTRUCT(BlueprintType)
struct FActionMovementEventContext
{
	GENERATED_BODY()

	/** Which event happened */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement Event")
	EActionMovementEvent Event = EActionMovementEvent::Jump;

	/** Dash direction relative to the character's facing. Only meaningful for DashStart and DashEnd */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement Event")
	EActionDashDirection DashDirection = EActionDashDirection::Forward;

	/** World space direction of the dash, slide or dive. For jump and land events, the direction of horizontal movement */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement Event")
	FVector WorldDirection = FVector::ZeroVector;

	/** Character velocity at the moment the event happened */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement Event")
	FVector Velocity = FVector::ZeroVector;

	/** For DashEnd, SlideEnd and DiveEnd: true if the action was cut short (released, cancelled by another action, or left its required ground/air state) instead of finishing normally */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement Event")
	bool bInterrupted = false;
};

/** Settings used to play an anim montage */
USTRUCT(BlueprintType)
struct FActionMontageSettings
{
	GENERATED_BODY()

	/** Montage to play. Leave empty to play nothing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	/** Play rate of the montage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage", meta=(ClampMin="0.01", UIMin="0.01"))
	float PlayRate = 1.0f;

	/** Time in the montage to start playing from. Ignored if Start Section is set */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage", meta=(ClampMin="0", Units="s"))
	float StartTime = 0.0f;

	/** Optional montage section to start playing from */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage")
	FName StartSection = NAME_None;

	/** Blend out time used when code stops this montage early */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage", meta=(ClampMin="0", Units="s"))
	float StopBlendOutTime = 0.2f;

	/**
	 *  If true, every playing montage is stopped when this one starts.
	 *  If false, only montages in the same slot group are interrupted (normal montage behavior).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage")
	bool bStopAllMontages = false;

	bool HasMontage() const { return Montage != nullptr; }
};

/** Broadcast whenever the character performs a movement action (jump, dash, slide, landing) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FActionMovementEventSignature, const FActionMovementEventContext&, Context);
