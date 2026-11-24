// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ActionCharacterTypes.h"
#include "ActionCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UActionCharacterMovementComponent;
class UActionAnimationDriver;

/**
 *  Third person action character with momentum movement, jumping, directional dashes, slides and lock-on strafing.
 *
 *  Input is handled by AActionPlayerController, which calls the Do* functions below. The same functions can be
 *  called from UI or Blueprints. Movement physics live in UActionCharacterMovementComponent.
 *
 *  Animation: every movement event is sent to the Animation Driver (choose "Montage Animation Driver" in the
 *  details panel to play montages) and broadcast through On Movement Event. Animation Blueprints can read
 *  the full movement state through UActionAnimInstance.
 */
UCLASS(Abstract)
class ACTIONGAMETESTING_API AActionCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCameraComponent> FollowCamera;

public:

	AActionCharacter(const FObjectInitializer& ObjectInitializer);

	/** Broadcast for every movement event: jump, air jump, land, dash start/end, slide start/end */
	UPROPERTY(BlueprintAssignable, Category="Action|Events")
	FActionMovementEventSignature OnMovementEvent;

protected:

	// ---------------------------------------------------------------------------------------------
	// Animation
	// ---------------------------------------------------------------------------------------------

	/**
	 *  Decides how movement events are animated. Pick "Montage Animation Driver" to play montages,
	 *  or leave empty when an Animation Blueprint state machine handles everything.
	 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Action|Animation")
	TObjectPtr<UActionAnimationDriver> AnimationDriver;

	// ---------------------------------------------------------------------------------------------
	// Jump
	// ---------------------------------------------------------------------------------------------

	/** Time after walking off a ledge during which a ground jump is still allowed. 0 disables coyote time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Jump", meta=(ClampMin="0", Units="s"))
	float CoyoteTime = 0.12f;

	/** A jump pressed this long before landing is performed on landing. 0 disables jump buffering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Jump", meta=(ClampMin="0", Units="s"))
	float JumpBufferTime = 0.12f;

	/** If true, jumping during a slide ends the slide and jumps (keeping the slide's speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Jump")
	bool bCanJumpOutOfSlide = true;

	/** If true, jumping during a dash ends the dash and jumps. If false, jump input is ignored while dashing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Jump")
	bool bCanJumpOutOfDash = true;

	// ---------------------------------------------------------------------------------------------
	// Slide
	// ---------------------------------------------------------------------------------------------

	/** If true, the slide lasts while the slide input is held. If false, pressing slide starts it and pressing again ends it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Slide")
	bool bSlideRequiresHeldInput = true;

	/**
	 *  Pressing slide in the air starts a dive (see the movement component's Dive settings), which turns into a slide on landing.
	 *  If a dive is not possible (disabled or already used), this setting decides whether the press still starts a slide on landing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Slide")
	bool bBufferSlideWhileAirborne = true;

	// ---------------------------------------------------------------------------------------------
	// Dash
	// ---------------------------------------------------------------------------------------------

	/** Dash direction when dash is pressed with no movement input while not locked on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Dash")
	EActionNoInputDashBehavior NoInputDashBehavior = EActionNoInputDashBehavior::Forward;

	/** Dash direction when dash is pressed with no movement input while locked on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Dash")
	EActionNoInputDashBehavior NoInputDashBehaviorLockedOn = EActionNoInputDashBehavior::Backward;

	// ---------------------------------------------------------------------------------------------
	// Lock On
	// ---------------------------------------------------------------------------------------------

	/** If true, the character strafes (keeps facing the target) while locked on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action|Lock On")
	bool bStrafeWhileLockedOn = true;

	// ---------------------------------------------------------------------------------------------
	// Runtime state (visible in the details panel while playing, for debugging)
	// ---------------------------------------------------------------------------------------------

	/** Actor currently locked on to. Set by the player controller */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	TObjectPtr<AActor> LockOnTarget;

	/** True while the jump input is held */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	bool bJumpInputHeld = false;

	/** World time of the last unconsumed jump press. Negative when there is none */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	double LastJumpPressTime = -1.0;

	/** True while a buffered jump is waiting to be performed */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	bool bBufferedJumpPending = false;

	/** World time the character last left the ground. Negative if it has not */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	double LastLeftGroundTime = -1.0;

	/** True if the character walked off a ledge and has not used its coyote jump yet */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	bool bCoyoteJumpAvailable = false;

	/** True while the slide input is held */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	bool bSlideInputHeld = false;

	/** True if a slide was requested in the air and should start on landing */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action|State")
	bool bSlideBuffered = false;

public:

	// ---------------------------------------------------------------------------------------------
	// Actions (called by the player controller, UI or Blueprints)
	// ---------------------------------------------------------------------------------------------

	/** Moves relative to the controller's yaw. Right and Forward are in the -1 to 1 range */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual void DoMove(float Right, float Forward);

	/** Jump pressed */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual void DoJumpStart();

	/** Jump released */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual void DoJumpEnd();

	/** Dash toward a world direction. A zero direction uses the No Input Dash Behavior settings. Returns true if the dash started */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual bool DoDash(FVector WorldDirection);

	/** Slide pressed */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual void DoSlideStart();

	/** Slide released */
	UFUNCTION(BlueprintCallable, Category="Action|Input")
	virtual void DoSlideEnd();

	// ---------------------------------------------------------------------------------------------
	// Lock on
	// ---------------------------------------------------------------------------------------------

	/** Sets the lock-on target (nullptr to clear). Called by the player controller */
	UFUNCTION(BlueprintCallable, Category="Action|Lock On")
	virtual void SetLockOnTarget(AActor* NewTarget);

	UFUNCTION(BlueprintPure, Category="Action|Lock On")
	AActor* GetLockOnTarget() const { return LockOnTarget; }

	UFUNCTION(BlueprintPure, Category="Action|Lock On")
	bool IsLockedOn() const;

	// ---------------------------------------------------------------------------------------------
	// State
	// ---------------------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category="Action|State")
	UActionCharacterMovementComponent* GetActionMovement() const;

	UFUNCTION(BlueprintPure, Category="Action|State")
	bool IsSliding() const;

	UFUNCTION(BlueprintPure, Category="Action|State")
	bool IsDashing() const;

	UFUNCTION(BlueprintPure, Category="Action|State")
	EActionDashDirection GetDashDirection() const;

	UFUNCTION(BlueprintPure, Category="Action|State")
	bool IsDiving() const;

	UFUNCTION(BlueprintPure, Category="Action|Animation")
	UActionAnimationDriver* GetAnimationDriver() const { return AnimationDriver; }

	/** Replaces the animation driver at runtime (for example to switch from montages to a state machine driver) */
	UFUNCTION(BlueprintCallable, Category="Action|Animation")
	void SetAnimationDriver(UActionAnimationDriver* NewDriver);

	/** Broadcasts a movement event and forwards it to the animation driver */
	UFUNCTION(BlueprintCallable, Category="Action|Events")
	void BroadcastMovementEvent(const FActionMovementEventContext& Context);

	/** Returns CameraBoom subobject */
	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject */
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	// ---------------------------------------------------------------------------------------------
	// ACharacter interface
	// ---------------------------------------------------------------------------------------------

	virtual void PostInitializeComponents() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual bool CanJumpWhileFalling() const override;

protected:

	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnJumped_Implementation() override;

	/** Receives dash and slide events from the movement component */
	UFUNCTION()
	void HandleMovementComponentEvent(const FActionMovementEventContext& Context);

	/** Performs buffered jump / slide requests after landing */
	void HandleBufferedActionsOnLanding();

	/** Builds a context for events raised by the character itself (jump, land) */
	FActionMovementEventContext MakeEventContext(EActionMovementEvent Event) const;

	/** Current world time, or 0 if there is no world */
	double GetWorldTime() const;
};
