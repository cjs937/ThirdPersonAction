// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ActionCharacterTypes.h"
#include "ActionAnimInstance.generated.h"

class AActionCharacter;
class UActionCharacterMovementComponent;

/**
 *  Anim instance that copies the action character's movement state into variables every frame.
 *
 *  Use it as the parent class of an Animation Blueprint (Class Settings > Parent Class) and read these
 *  variables in state machine transitions and blend spaces. Works alongside montages: montages play
 *  through a Slot node, state machines read the variables below.
 */
UCLASS()
class ACTIONGAMETESTING_API UActionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:

	/** Ground speed above which the character counts as moving */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Anim|Settings", meta=(ClampMin="0", Units="cm/s"))
	float MovingSpeedThreshold = 3.0f;

	/** Owning character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|References")
	TObjectPtr<AActionCharacter> ActionCharacter;

	/** Owning character's movement component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|References")
	TObjectPtr<UActionCharacterMovementComponent> ActionMovement;

	/** World space velocity */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	FVector CharacterVelocity = FVector::ZeroVector;

	/** Speed along the ground plane */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	float HorizontalSpeed = 0.0f;

	/** Speed along the up axis (positive is up) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	float VerticalSpeed = 0.0f;

	/** Current speed limit including kept momentum (useful to scale run animations) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	float CurrentMaxSpeed = 0.0f;

	/** Angle in degrees between the facing direction and the movement direction (-180 to 180, positive is right). For strafing blend spaces */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	float MovementDirection = 0.0f;

	/** True if the character is moving faster than Moving Speed Threshold */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	bool bIsMoving = false;

	/** True if there is movement input */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|Movement")
	bool bHasMovementInput = false;

	/** True while in the air */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsInAir = false;

	/** True while crouched (this includes slides that use the crouch capsule) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsCrouching = false;

	/** True while sliding */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsSliding = false;

	/** True while dashing */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsDashing = false;

	/** Direction of the current (or last) dash relative to the character's facing */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	EActionDashDirection DashDirection = EActionDashDirection::Forward;

	/** True while diving (slide pressed in the air) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsDiving = false;

	/** True while locked on to a target */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsLockedOn = false;

	/** True while strafing (facing the target instead of the movement direction) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Action Anim|State")
	bool bIsStrafing = false;

public:

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:

	/** Caches the owning character and movement component */
	void CacheReferences();
};
