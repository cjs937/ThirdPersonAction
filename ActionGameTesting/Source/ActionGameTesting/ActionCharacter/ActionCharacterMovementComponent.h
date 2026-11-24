// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ActionCharacterTypes.h"
#include "ActionCharacterMovementComponent.generated.h"

class UCurveFloat;

/**
 *  Character movement component for momentum-based action movement.
 *
 *  - Momentum: speed gained above Max Walk Speed (from dashes, slides, launches...) is kept and decays
 *    over time instead of being braked away immediately. Applies on the ground and in the air.
 *  - Sliding: runs inside the normal Walking mode (so step-up, ledges, ramps and floor checks all work),
 *    with its own friction, slope acceleration and steering. Optionally shrinks the capsule using crouch.
 *  - Dashing: uses a constant force root motion source, so dash distance and duration are independent of
 *    animation. Works on the ground and in the air, with cooldown and a limited number of air dashes.
 *  - Diving: a downward dash in the air that blends horizontal momentum with a downward push (never flatter
 *    than a minimum angle). Lasts until landing or StopDive, and can transfer its impact speed into a slide.
 *  - Rotation: faces movement normally, faces the controller (lock-on target) while strafing, faces the
 *    slide velocity while sliding.
 *
 *  Movement state here is not network predicted. It is intended for single player / listen server hosts.
 */
UCLASS(ClassGroup=(Movement), meta=(BlueprintSpawnableComponent))
class ACTIONGAMETESTING_API UActionCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:

	UActionCharacterMovementComponent();

	/** Broadcast when a dash, slide or dive starts or ends */
	UPROPERTY(BlueprintAssignable, Category="Action Movement|Events")
	FActionMovementEventSignature OnMovementEvent;

	// ---------------------------------------------------------------------------------------------
	// Momentum
	// ---------------------------------------------------------------------------------------------

	/** If true, horizontal speed above the normal max speed is kept and decays over time instead of being braked away */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Momentum")
	bool bEnableMomentum = true;

	/** Highest horizontal speed that momentum can keep while walking or falling */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Momentum", meta=(ClampMin="0", Units="cm/s", EditCondition="bEnableMomentum"))
	float MaxMomentumSpeed = 2000.0f;

	/** How fast kept speed decays back toward the normal max speed while on the ground */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Momentum", meta=(ClampMin="0", ForceUnits="cm/s^2", EditCondition="bEnableMomentum"))
	float GroundMomentumDecayRate = 500.0f;

	/** How fast kept speed decays back toward the normal max speed while in the air */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Momentum", meta=(ClampMin="0", ForceUnits="cm/s^2", EditCondition="bEnableMomentum"))
	float AirMomentumDecayRate = 150.0f;

	// ---------------------------------------------------------------------------------------------
	// Slide
	// ---------------------------------------------------------------------------------------------

	/** If false, slides can never start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide")
	bool bCanSlide = true;

	/** Minimum horizontal speed needed to start a slide */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="cm/s"))
	float SlideMinStartSpeed = 350.0f;

	/** The slide ends when horizontal speed drops below this */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="cm/s"))
	float SlideMinSpeed = 150.0f;

	/** Highest horizontal speed reachable while sliding */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="cm/s"))
	float SlideMaxSpeed = 2200.0f;

	/** Speed added in the slide direction when a slide starts (only if the boost cooldown has elapsed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="cm/s"))
	float SlideEntryBoost = 350.0f;

	/** Minimum time between two slide entry boosts. Stops slide spamming from building infinite speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="s"))
	float SlideEntryBoostCooldown = 1.5f;

	/** Minimum time after a slide ends before another slide can start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="s"))
	float SlideCooldown = 0.2f;

	/** Speed-proportional slide friction. Each second, speed is reduced by (Slide Friction x speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0"))
	float SlideFriction = 0.25f;

	/** Constant slide deceleration, applied on top of Slide Friction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", ForceUnits="cm/s^2"))
	float SlideBrakingDeceleration = 250.0f;

	/** Multiplier on gravity along the floor. Higher values make downhill slides accelerate faster and uphill slides stop sooner */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0"))
	float SlideGravityScale = 1.5f;

	/** How strongly movement input turns the slide. Turning never adds speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", ForceUnits="cm/s^2"))
	float SlideSteeringAcceleration = 900.0f;

	/** Maximum slide duration. 0 means no limit (the slide lasts until speed drops below Slide Min Speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide", meta=(ClampMin="0", Units="s"))
	float SlideMaxDuration = 0.0f;

	/**
	 *  If true, the character crouches during a slide so the capsule shrinks and can slide under obstacles.
	 *  The crouched capsule height is Crouched Half Height (Character Movement: Walking).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide")
	bool bSlideUsesCrouchCapsule = true;

	/** If true, the character faces its velocity while sliding (even while strafing / locked on) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide")
	bool bFaceVelocityWhileSliding = true;

	/** If true, a slide request during a dash ends the dash and starts the slide */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Slide")
	bool bCanSlideOutOfDash = true;

	// ---------------------------------------------------------------------------------------------
	// Dash
	// ---------------------------------------------------------------------------------------------

	/** If false, dashes can never start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	bool bCanDash = true;

	/** Distance covered by a dash (exact when Dash Strength Over Time is empty, otherwise scaled by the curve's average value) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", meta=(ClampMin="0", Units="cm"))
	float DashDistance = 650.0f;

	/** How long the dash lasts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", meta=(ClampMin="0.01", Units="s"))
	float DashDuration = 0.22f;

	/** Optional curve that scales dash speed over the dash. X axis is normalized time (0 to 1), Y axis is the speed multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	TObjectPtr<UCurveFloat> DashStrengthOverTime = nullptr;

	/** Time after a dash ends before another dash can start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", meta=(ClampMin="0", Units="s"))
	float DashCooldown = 0.3f;

	/** Number of dashes allowed per airborne period. Resets on landing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", meta=(ClampMin="0"))
	int32 MaxAirDashes = 1;

	/** If true, the dash keeps the character at a constant height. If false, gravity keeps pulling during the dash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	bool bDashIgnoresGravity = true;

	/** Horizontal speed is clamped to this when a dash ends. Values above Max Walk Speed carry into momentum */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", meta=(ClampMin="0", Units="cm/s"))
	float DashExitSpeed = 900.0f;

	/** If true, a dash request during a slide ends the slide and starts the dash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	bool bCanDashOutOfSlide = true;

	/** If true and not strafing, the character instantly turns to face the dash direction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	bool bRotateToDashDirection = true;

	/** If true, dash directions use 8 directions (including diagonals). If false, only Forward / Backward / Left / Right */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash")
	bool bUseEightWayDashDirections = false;

	/** Priority of the dash root motion source relative to other root motion sources */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dash", AdvancedDisplay, meta=(ClampMin="0", ClampMax="65535"))
	int32 DashRootMotionPriority = 500;

	// ---------------------------------------------------------------------------------------------
	// Dive
	// ---------------------------------------------------------------------------------------------

	/** If false, dives can never start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive")
	bool bCanDive = true;

	/**
	 *  Downward speed added when a dive starts, on top of the current horizontal momentum and any existing fall speed.
	 *  The dive direction is the blend of the two: fast horizontal movement gives a shallow dive,
	 *  no horizontal movement gives a straight-down dive.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0", Units="cm/s"))
	float DiveDownwardSpeed = 1800.0f;

	/** Hard cap on how flat the dive can be: it always points at least this many degrees below horizontal */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0", ClampMax="90", Units="deg"))
	float DiveMinAngleBelowHorizontal = 25.0f;

	/** Highest dive speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0", Units="cm/s"))
	float DiveMaxSpeed = 3500.0f;

	/** Number of dives allowed per airborne period. Resets on landing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0"))
	int32 MaxAirDives = 1;

	/** Fraction of the dive's downward speed at impact that is added to the slide's entry speed when a dive lands into a slide. 0 disables it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0"))
	float DiveSlideSpeedTransfer = 0.5f;

	/**
	 *  A dive only turns into a slide on landing if the dot product between the character's forward vector and the
	 *  dive's impact velocity direction (including its downward part) is at least this value.
	 *  Steep, mostly-downward dives fail the check and land normally. 1 = must be moving exactly forward, 0 = up to 90 degrees off.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="-1", ClampMax="1"))
	float DiveSlideMinForwardDot = 0.25f;

	/** Maximum dive duration. 0 means no limit (the dive lasts until landing or release) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", meta=(ClampMin="0", Units="s"))
	float DiveMaxDuration = 0.0f;

	/** If true, a dive request during an air dash ends the dash and starts the dive */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive")
	bool bCanDiveOutOfDash = true;

	/** Priority of the dive root motion source relative to other root motion sources */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Dive", AdvancedDisplay, meta=(ClampMin="0", ClampMax="65535"))
	int32 DiveRootMotionPriority = 500;

	// ---------------------------------------------------------------------------------------------
	// Rotation
	// ---------------------------------------------------------------------------------------------

	/**
	 *  If true, this component sets Orient Rotation To Movement and Use Controller Desired Rotation every update:
	 *  strafing uses the controller rotation, everything else orients to movement.
	 *  Turn this off if you want to control those two flags yourself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action Movement|Rotation")
	bool bManageRotationMode = true;

protected:

	// ---------------------------------------------------------------------------------------------
	// Runtime state (visible in the details panel while playing, for debugging)
	// ---------------------------------------------------------------------------------------------

	/** Current horizontal speed limit including kept momentum */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	float MomentumSpeed = 0.0f;

	/** True while strafing (locked on). Set by the character */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bIsStrafing = false;

	/** True while sliding */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bIsSliding = false;

	/** True if the current slide asked the character to crouch */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bSlideRequestedCrouch = false;

	/** World time the current slide started */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double SlideStartTime = -1.0;

	/** World time the last slide ended. Negative if no slide has happened */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double LastSlideEndTime = -1.0;

	/** World time the last slide entry boost was applied. Negative if none has happened */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double LastSlideBoostTime = -1.0;

	/** True if the slide entry velocity must be re-applied after the current movement update (see TryStartSlide) */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bHasPendingSlideVelocity = false;

	/** Slide entry velocity waiting to be re-applied */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	FVector PendingSlideVelocity = FVector::ZeroVector;

	/** True while dashing */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bIsDashing = false;

	/** ID of the active dash root motion source. 0 when not dashing */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Action Movement|State")
	uint16 DashRootMotionSourceID = 0;

	/** Direction of the current (or last) dash relative to the character's facing */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	EActionDashDirection DashDirection = EActionDashDirection::Forward;

	/** World direction of the current (or last) dash */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	FVector DashWorldDirection = FVector::ForwardVector;

	/** Air dashes used since the character last left the ground */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	int32 AirDashesUsed = 0;

	/** World time the last dash ended. Negative if no dash has happened */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double LastDashEndTime = -1.0;

	/** True while diving */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	bool bIsDiving = false;

	/** ID of the active dive root motion source. 0 when not diving */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Action Movement|State")
	uint16 DiveRootMotionSourceID = 0;

	/** World direction of the current (or last) dive */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	FVector DiveWorldDirection = FVector::DownVector;

	/** World time the current dive started */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double DiveStartTime = -1.0;

	/** Dives used since the character last left the ground */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	int32 AirDivesUsed = 0;

	/** Extra slide entry speed earned by the last dive landing. Only usable on the frame of that landing */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	float DiveLandingSpeedBonus = 0.0f;

	/** World time of the last dive landing. Negative if none */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	double DiveLandingTime = -1.0;

	/** Velocity at the moment of the last dive landing, before the ground flattened it. Used for the slide forward check */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Action Movement|State")
	FVector DiveLandingVelocity = FVector::ZeroVector;

public:

	// ---------------------------------------------------------------------------------------------
	// Slide API
	// ---------------------------------------------------------------------------------------------

	/** Returns true if a slide could start right now */
	UFUNCTION(BlueprintPure, Category="Action Movement|Slide")
	bool CanStartSlide() const;

	/** Starts a slide if possible. Ends an active dash first if Can Slide Out Of Dash is true. Returns true if the slide started */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Slide")
	bool TryStartSlide();

	/** Ends the current slide. bInterrupted is passed on to the SlideEnd event */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Slide")
	void StopSlide(bool bInterrupted = false);

	/**
	 *  Ends the slide and immediately stands the character up so a jump can happen this frame.
	 *  Returns false (and keeps sliding) if there is no room to stand up.
	 */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Slide")
	bool TryExitSlideForJump();

	UFUNCTION(BlueprintPure, Category="Action Movement|Slide")
	bool IsSliding() const { return bIsSliding; }

	// ---------------------------------------------------------------------------------------------
	// Dash API
	// ---------------------------------------------------------------------------------------------

	/** Returns true if a dash could start right now */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	bool CanStartDash() const;

	/** Starts a dash in the given world direction (projected onto the ground plane). Returns true if the dash started */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Dash")
	bool TryStartDash(FVector WorldDirection);

	/** Ends the current dash early. Horizontal speed is clamped to Dash Exit Speed */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Dash")
	void StopDash();

	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	bool IsDashing() const { return bIsDashing; }

	/** Direction of the current (or last) dash relative to the character's facing */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	EActionDashDirection GetDashDirection() const { return DashDirection; }

	/** World direction of the current (or last) dash */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	FVector GetDashWorldDirection() const { return DashWorldDirection; }

	/** Number of air dashes left before landing */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	int32 GetRemainingAirDashes() const { return FMath::Max(0, MaxAirDashes - AirDashesUsed); }

	/** Converts a world direction into a dash direction relative to the given facing rotation */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dash")
	static EActionDashDirection ComputeDashDirection(FVector WorldDirection, FRotator FacingRotation, bool bEightWay);

	// ---------------------------------------------------------------------------------------------
	// Dive API
	// ---------------------------------------------------------------------------------------------

	/** Returns true if a dive could start right now */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dive")
	bool CanStartDive() const;

	/** Starts a downward dive if possible. Ends an air dash first if Can Dive Out Of Dash is true. Returns true if the dive started */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Dive")
	bool TryStartDive();

	/** Ends the current dive in the air. The dive's velocity is kept and gravity takes over again */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Dive")
	void StopDive();

	UFUNCTION(BlueprintPure, Category="Action Movement|Dive")
	bool IsDiving() const { return bIsDiving; }

	/** World direction of the current (or last) dive */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dive")
	FVector GetDiveWorldDirection() const { return DiveWorldDirection; }

	/** Number of dives left before landing */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dive")
	int32 GetRemainingAirDives() const { return FMath::Max(0, MaxAirDives - AirDivesUsed); }

	/** Computes the dive direction and speed for a velocity. Returns the dive velocity (direction x speed) */
	UFUNCTION(BlueprintPure, Category="Action Movement|Dive")
	FVector ComputeDiveVelocity(FVector CurrentVelocity) const;

	// ---------------------------------------------------------------------------------------------
	// Strafing / momentum API
	// ---------------------------------------------------------------------------------------------

	/** Enables or disables strafing (facing the controller rotation instead of the movement direction) */
	UFUNCTION(BlueprintCallable, Category="Action Movement|Rotation")
	void SetStrafing(bool bNewStrafing) { bIsStrafing = bNewStrafing; }

	UFUNCTION(BlueprintPure, Category="Action Movement|Rotation")
	bool IsStrafing() const { return bIsStrafing; }

	/** Current horizontal speed limit including kept momentum */
	UFUNCTION(BlueprintPure, Category="Action Movement|Momentum")
	float GetMomentumSpeed() const { return MomentumSpeed; }

	/** Current speed along the ground plane */
	UFUNCTION(BlueprintPure, Category="Action Movement|Momentum")
	float GetHorizontalSpeed() const;

	// ---------------------------------------------------------------------------------------------
	// UCharacterMovementComponent interface
	// ---------------------------------------------------------------------------------------------

	virtual float GetMaxSpeed() const override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual FRotator ComputeOrientToMovementRotation(const FRotator& CurrentRotation, float DeltaTime, FRotator& DeltaRotation) const override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateCharacterStateAfterMovement(float DeltaSeconds) override;

protected:

	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;
	virtual void ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations) override;

	/** Velocity update used instead of the default walking one while sliding */
	void CalcSlideVelocity(float DeltaTime);

	/** Recomputes MomentumSpeed from the current velocity */
	void UpdateMomentum(float DeltaSeconds);

	/** Sets the rotation flags for the current state (see bManageRotationMode) */
	void UpdateRotationMode();

	/** Ends the dash once its root motion source has finished */
	void UpdateDashState();

	/** Ends the slide if it should no longer continue */
	void UpdateSlideState();

	/** Shared dash shutdown */
	void FinishDash(bool bInterrupted);

	/** Ends the dive if its root motion source is gone or it ran out of time */
	void UpdateDiveState();

	/** Shared dive shutdown. bLanded records the impact speed for the slide speed transfer */
	void FinishDive(bool bLanded);

	/** True during the frame a dive landed */
	bool IsDiveLandingFrame() const;

	/** Slide entry speed bonus from a dive landing this frame (0 if none) */
	float GetAvailableDiveLandingBonus() const;

	/** Builds an event context and broadcasts it */
	void BroadcastMovementEvent(EActionMovementEvent Event, const FVector& WorldDirection, bool bInterrupted);

	/** Current world time, or 0 if there is no world */
	double GetWorldTime() const;

	/** Returns true if Duration seconds have passed since Timestamp (or Timestamp is negative, meaning never) */
	bool HasTimeElapsedSince(double Timestamp, float Duration) const;

	/** Name used for the dash root motion source */
	static const FName DashRootMotionName;

	/** Name used for the dive root motion source */
	static const FName DiveRootMotionName;
};
