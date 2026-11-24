// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionCharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/RootMotionSource.h"
#include "Components/CapsuleComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/World.h"

const FName UActionCharacterMovementComponent::DashRootMotionName(TEXT("ActionDash"));
const FName UActionCharacterMovementComponent::DiveRootMotionName(TEXT("ActionDive"));

UActionCharacterMovementComponent::UActionCharacterMovementComponent()
{
	// Sliding uses the crouch system to shrink the capsule
	NavAgentProps.bCanCrouch = true;
	SetCrouchedHalfHeight(55.0f);
	MaxWalkSpeedCrouched = 300.0f;

	// Slides must be able to carry the character off ledges
	bCanWalkOffLedgesWhenCrouching = true;

	// Ground movement: fast acceleration, moderate friction (friction controls how quickly velocity turns toward input)
	MaxWalkSpeed = 600.0f;
	MinAnalogWalkSpeed = 20.0f;
	MaxAcceleration = 2400.0f;
	GroundFriction = 6.0f;
	BrakingDecelerationWalking = 1800.0f;

	// Air movement: decent air control and very little air braking so momentum carries through jumps
	JumpZVelocity = 650.0f;
	GravityScale = 1.75f;
	AirControl = 0.5f;
	BrakingDecelerationFalling = 200.0f;

	// Rotation
	RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	bOrientRotationToMovement = true;
	bUseControllerDesiredRotation = false;
}

// -------------------------------------------------------------------------------------------------
// Helpers
// -------------------------------------------------------------------------------------------------

double UActionCharacterMovementComponent::GetWorldTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

bool UActionCharacterMovementComponent::HasTimeElapsedSince(double Timestamp, float Duration) const
{
	return Timestamp < 0.0 || (GetWorldTime() - Timestamp) >= Duration;
}

float UActionCharacterMovementComponent::GetHorizontalSpeed() const
{
	return ProjectToGravityFloor(Velocity).Size();
}

void UActionCharacterMovementComponent::BroadcastMovementEvent(EActionMovementEvent Event, const FVector& WorldDirection, bool bInterrupted)
{
	FActionMovementEventContext Context;
	Context.Event = Event;
	Context.DashDirection = DashDirection;
	Context.WorldDirection = WorldDirection;
	Context.Velocity = Velocity;
	Context.bInterrupted = bInterrupted;

	OnMovementEvent.Broadcast(Context);
}

EActionDashDirection UActionCharacterMovementComponent::ComputeDashDirection(FVector WorldDirection, FRotator FacingRotation, bool bEightWay)
{
	// only the yaw of the facing matters
	const FRotator FacingYaw(0.0f, FacingRotation.Yaw, 0.0f);
	const FVector LocalDirection = FacingYaw.UnrotateVector(WorldDirection);

	if (FVector2D(LocalDirection.X, LocalDirection.Y).IsNearlyZero())
	{
		return EActionDashDirection::Forward;
	}

	// 0 = forward, +90 = right, -90 = left, +/-180 = backward
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(LocalDirection.Y, LocalDirection.X));

	// The enum is ordered clockwise in 45 degree steps starting at Forward.
	// Four-way directions use 90 degree steps mapped onto the even enum entries.
	int32 Index;
	if (bEightWay)
	{
		Index = FMath::RoundToInt(AngleDegrees / 45.0f);
	}
	else
	{
		Index = FMath::RoundToInt(AngleDegrees / 90.0f) * 2;
	}

	// wrap negative (left side) indices into 0..7
	Index = ((Index % 8) + 8) % 8;

	return static_cast<EActionDashDirection>(Index);
}

// -------------------------------------------------------------------------------------------------
// UCharacterMovementComponent interface
// -------------------------------------------------------------------------------------------------

float UActionCharacterMovementComponent::GetMaxSpeed() const
{
	const float BaseMaxSpeed = Super::GetMaxSpeed();

	if (bIsSliding)
	{
		return FMath::Max(BaseMaxSpeed, SlideMaxSpeed);
	}

	if (bEnableMomentum && (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling))
	{
		return FMath::Max(BaseMaxSpeed, MomentumSpeed);
	}

	return BaseMaxSpeed;
}

void UActionCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (bIsSliding && IsMovingOnGround())
	{
		CalcSlideVelocity(DeltaTime);
		return;
	}

	// Momentum is handled by GetMaxSpeed(): the default velocity calculation only brakes speed that is
	// above the max speed, and the max speed follows the current speed minus the momentum decay.
	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}

void UActionCharacterMovementComponent::CalcSlideVelocity(float DeltaTime)
{
	// same early outs as the default velocity calculation
	if (!HasValidData() || HasAnimRootMotion() || DeltaTime < MIN_TICK_TIME || (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy && !bWasSimulatingRootMotion))
	{
		return;
	}

	const FVector VerticalVelocity = Velocity - ProjectToGravityFloor(Velocity);
	FVector HorizontalVelocity = ProjectToGravityFloor(Velocity);

	// Gravity along the floor. Walking keeps velocity horizontal and maps it onto ramps,
	// so only the horizontal part of the downhill acceleration is applied.
	if (CurrentFloor.IsWalkableFloor())
	{
		const FVector FloorNormal = CurrentFloor.HitResult.ImpactNormal;
		const FVector Gravity = -GetGravityDirection() * GetGravityZ();
		const FVector GravityAlongFloor = Gravity - (FloorNormal * FVector::DotProduct(Gravity, FloorNormal));

		HorizontalVelocity += ProjectToGravityFloor(GravityAlongFloor) * SlideGravityScale * DeltaTime;
	}

	// Friction: proportional part plus constant part, never reversing direction
	const float SpeedBeforeFriction = HorizontalVelocity.Size();
	if (SpeedBeforeFriction > UE_KINDA_SMALL_NUMBER)
	{
		const float SpeedLoss = ((SlideFriction * SpeedBeforeFriction) + SlideBrakingDeceleration) * DeltaTime;
		const float SpeedAfterFriction = FMath::Max(SpeedBeforeFriction - SpeedLoss, 0.0f);
		HorizontalVelocity *= SpeedAfterFriction / SpeedBeforeFriction;
	}

	// Steering: bend the velocity toward the sideways part of the input without changing speed
	const float Speed = HorizontalVelocity.Size();
	const FVector InputAcceleration = ProjectToGravityFloor(Acceleration);
	const float MaxAccel = GetMaxAcceleration();

	if (Speed > UE_KINDA_SMALL_NUMBER && SlideSteeringAcceleration > 0.0f && MaxAccel > UE_KINDA_SMALL_NUMBER && !InputAcceleration.IsNearlyZero())
	{
		const FVector VelocityDirection = HorizontalVelocity / Speed;
		const FVector InputDirection = InputAcceleration.GetSafeNormal();
		const float InputStrength = FMath::Clamp(InputAcceleration.Size() / MaxAccel, 0.0f, 1.0f);
		const FVector SidewaysInput = InputDirection - (VelocityDirection * FVector::DotProduct(InputDirection, VelocityDirection));

		const FVector SteeredVelocity = HorizontalVelocity + (SidewaysInput * SlideSteeringAcceleration * InputStrength * DeltaTime);
		HorizontalVelocity = SteeredVelocity.GetSafeNormal() * Speed;
	}

	HorizontalVelocity = HorizontalVelocity.GetClampedToMaxSize(SlideMaxSpeed);

	Velocity = HorizontalVelocity + VerticalVelocity;
}

FRotator UActionCharacterMovementComponent::ComputeOrientToMovementRotation(const FRotator& CurrentRotation, float DeltaTime, FRotator& DeltaRotation) const
{
	if (bIsSliding && bFaceVelocityWhileSliding)
	{
		const FVector HorizontalVelocity = ProjectToGravityFloor(Velocity);
		return HorizontalVelocity.IsNearlyZero() ? CurrentRotation : HorizontalVelocity.GetSafeNormal().Rotation();
	}

	if (bIsDashing && !bIsStrafing && bRotateToDashDirection)
	{
		return DashWorldDirection.Rotation();
	}

	if (bIsDiving && !bIsStrafing)
	{
		// face the horizontal part of the dive. A straight-down dive keeps the current facing.
		const FVector HorizontalDiveDirection = ProjectToGravityFloor(DiveWorldDirection);
		return HorizontalDiveDirection.IsNearlyZero() ? CurrentRotation : HorizontalDiveDirection.GetSafeNormal().Rotation();
	}

	return Super::ComputeOrientToMovementRotation(CurrentRotation, DeltaTime, DeltaRotation);
}

void UActionCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	UpdateMomentum(DeltaSeconds);
	UpdateRotationMode();

	// handles crouch / uncrouch requests (used by slides)
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

void UActionCharacterMovementComponent::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);

	// restore a slide entry velocity that root motion overwrote during this update (see TryStartSlide)
	if (bHasPendingSlideVelocity)
	{
		bHasPendingSlideVelocity = false;

		if (bIsSliding && IsMovingOnGround())
		{
			Velocity = ProjectToGravityFloor(PendingSlideVelocity);
		}
	}

	UpdateDashState();
	UpdateDiveState();
	UpdateSlideState();
}

void UActionCharacterMovementComponent::ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations)
{
	// End the dive before the landing is processed: velocity still holds the dive's impact speed here, and the
	// character's landing handler (run during Super) needs the dive finished before it starts the buffered slide.
	if (bIsDiving)
	{
		FinishDive(true);
	}

	Super::ProcessLanded(Hit, remainingTime, Iterations);
}

void UActionCharacterMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	// A dive only exists while falling. Landings are normally handled in ProcessLanded; this covers every
	// other way of leaving the falling mode (entering water, movement disabled, mode set by code).
	if (bIsDiving && !IsFalling())
	{
		FinishDive(IsMovingOnGround());
	}

	// Note: Super notifies the character, which may start a buffered slide when landing
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	// a slide can only exist on the ground
	if (bIsSliding && !IsMovingOnGround())
	{
		StopSlide(true);
	}

	// dashes only run while walking or falling (e.g. movement disabled on death, entering water)
	if (bIsDashing && !IsMovingOnGround() && !IsFalling())
	{
		FinishDash(true);
	}

	// reset air dashes and dives whenever we reach the ground
	if (IsMovingOnGround())
	{
		AirDashesUsed = 0;
		AirDivesUsed = 0;
	}
}

// -------------------------------------------------------------------------------------------------
// Momentum / rotation
// -------------------------------------------------------------------------------------------------

void UActionCharacterMovementComponent::UpdateMomentum(float DeltaSeconds)
{
	const float BaseMaxSpeed = Super::GetMaxSpeed();

	if (!bEnableMomentum)
	{
		MomentumSpeed = BaseMaxSpeed;
		return;
	}

	// The speed limit follows the current speed minus decay. The default velocity calculation brakes any
	// speed above the limit, so speed above Max Walk Speed decays at exactly the decay rate while the
	// player keeps moving, and drops normally when they let go or turn sharply.
	const float DecayRate = IsFalling() ? AirMomentumDecayRate : GroundMomentumDecayRate;
	const float Ceiling = FMath::Max(BaseMaxSpeed, MaxMomentumSpeed);

	MomentumSpeed = FMath::Clamp(GetHorizontalSpeed() - (DecayRate * DeltaSeconds), BaseMaxSpeed, Ceiling);
}

void UActionCharacterMovementComponent::UpdateRotationMode()
{
	if (!bManageRotationMode)
	{
		return;
	}

	const bool bFaceController = bIsStrafing && !(bIsSliding && bFaceVelocityWhileSliding);

	bOrientRotationToMovement = !bFaceController;
	bUseControllerDesiredRotation = bFaceController;
}

// -------------------------------------------------------------------------------------------------
// Slide
// -------------------------------------------------------------------------------------------------

bool UActionCharacterMovementComponent::CanStartSlide() const
{
	if (!bCanSlide || bIsSliding || !HasValidData() || !IsMovingOnGround())
	{
		return false;
	}

	if (UpdatedComponent->IsSimulatingPhysics())
	{
		return false;
	}

	if (bIsDashing && !bCanSlideOutOfDash)
	{
		return false;
	}

	if (!HasTimeElapsedSince(LastSlideEndTime, SlideCooldown))
	{
		return false;
	}

	// A dive only turns into a slide if it was moving forward enough when it hit the ground.
	// The full impact velocity is used, so steep dives fail even with a little forward drift.
	if (IsDiveLandingFrame())
	{
		const FVector ImpactDirection = DiveLandingVelocity.GetSafeNormal();
		if (FVector::DotProduct(UpdatedComponent->GetForwardVector(), ImpactDirection) < DiveSlideMinForwardDot)
		{
			return false;
		}
	}

	// While dashing, the speed check uses the speed the dash will exit with
	const float CurrentSpeed = bIsDashing ? FMath::Min(GetHorizontalSpeed(), DashExitSpeed) : GetHorizontalSpeed();

	// a dive landing this frame adds its transferred impact speed
	return (CurrentSpeed + GetAvailableDiveLandingBonus()) >= SlideMinStartSpeed;
}

bool UActionCharacterMovementComponent::TryStartSlide()
{
	if (!CanStartSlide())
	{
		return false;
	}

	if (bIsDashing)
	{
		FinishDash(true);
	}

	bIsSliding = true;
	SlideStartTime = GetWorldTime();

	// slide in the direction we are already moving
	const FVector VerticalVelocity = Velocity - ProjectToGravityFloor(Velocity);
	const FVector HorizontalVelocity = ProjectToGravityFloor(Velocity);

	FVector SlideDirection = HorizontalVelocity.GetSafeNormal();
	if (SlideDirection.IsNearlyZero())
	{
		SlideDirection = ProjectToGravityFloor(UpdatedComponent->GetForwardVector()).GetSafeNormal();
	}

	float NewSpeed = HorizontalVelocity.Size();

	// Dive landings turn part of their downward impact speed into slide speed. The bonus is consumed here.
	NewSpeed += GetAvailableDiveLandingBonus();
	DiveLandingSpeedBonus = 0.0f;
	DiveLandingTime = -1.0;

	if (SlideEntryBoost > 0.0f && HasTimeElapsedSince(LastSlideBoostTime, SlideEntryBoostCooldown))
	{
		NewSpeed += SlideEntryBoost;
		LastSlideBoostTime = SlideStartTime;
	}

	NewSpeed = FMath::Min(NewSpeed, FMath::Max(SlideMaxSpeed, HorizontalVelocity.Size()));
	Velocity = (SlideDirection * NewSpeed) + VerticalVelocity;

	// When a slide starts from inside a movement update while root motion still overrides velocity (a dive
	// that just landed: its removal only takes effect next update), the rest of this update would overwrite
	// the slide velocity. Store it so UpdateCharacterStateAfterMovement can restore it.
	bHasPendingSlideVelocity = IsMovementInProgress() && CurrentRootMotion.HasOverrideVelocity();
	PendingSlideVelocity = Velocity;

	// Shrink the capsule. The crouch is applied at the start of the next movement update.
	// bWantsToCrouch is set directly (instead of ACharacter::Crouch) so it is also set if the
	// character is still crouched from a previous slide that ended under a low ceiling.
	bSlideRequestedCrouch = false;
	if (bSlideUsesCrouchCapsule && CanEverCrouch())
	{
		bWantsToCrouch = true;
		bSlideRequestedCrouch = true;
	}

	BroadcastMovementEvent(EActionMovementEvent::SlideStart, SlideDirection, false);

	return true;
}

void UActionCharacterMovementComponent::StopSlide(bool bInterrupted)
{
	if (!bIsSliding)
	{
		return;
	}

	bIsSliding = false;
	LastSlideEndTime = GetWorldTime();
	bHasPendingSlideVelocity = false;

	// stand back up. If there is no room, the movement component keeps retrying every update.
	if (bSlideRequestedCrouch)
	{
		bWantsToCrouch = false;
	}
	bSlideRequestedCrouch = false;

	BroadcastMovementEvent(EActionMovementEvent::SlideEnd, ProjectToGravityFloor(Velocity).GetSafeNormal(), bInterrupted);
}

bool UActionCharacterMovementComponent::TryExitSlideForJump()
{
	if (!bIsSliding)
	{
		return true;
	}

	// Jumping is not allowed while crouched, so stand up right now instead of waiting for the next update
	if (bSlideRequestedCrouch && IsCrouching())
	{
		UnCrouch(false);

		// no room to stand up, keep sliding
		if (IsCrouching())
		{
			return false;
		}
	}

	StopSlide(true);
	return true;
}

void UActionCharacterMovementComponent::UpdateSlideState()
{
	if (!bIsSliding)
	{
		return;
	}

	const bool bTooSlow = GetHorizontalSpeed() < SlideMinSpeed;
	const bool bTimedOut = SlideMaxDuration > 0.0f && (GetWorldTime() - SlideStartTime) >= SlideMaxDuration;

	if (!IsMovingOnGround())
	{
		StopSlide(true);
	}
	else if (bTooSlow || bTimedOut)
	{
		StopSlide(false);
	}
}

// -------------------------------------------------------------------------------------------------
// Dash
// -------------------------------------------------------------------------------------------------

bool UActionCharacterMovementComponent::CanStartDash() const
{
	if (!bCanDash || bIsDashing || !HasValidData() || DashDistance <= 0.0f || DashDuration <= 0.0f)
	{
		return false;
	}

	if (UpdatedComponent->IsSimulatingPhysics())
	{
		return false;
	}

	// only from walking or falling (not swimming, flying, custom or none)
	if (!IsMovingOnGround() && !IsFalling())
	{
		return false;
	}

	if (bIsSliding && !bCanDashOutOfSlide)
	{
		return false;
	}

	if (IsFalling() && AirDashesUsed >= MaxAirDashes)
	{
		return false;
	}

	return HasTimeElapsedSince(LastDashEndTime, DashCooldown);
}

bool UActionCharacterMovementComponent::TryStartDash(FVector WorldDirection)
{
	if (!CanStartDash())
	{
		return false;
	}

	const FVector Direction = ProjectToGravityFloor(WorldDirection).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		return false;
	}

	// build the dash root motion
	TSharedPtr<FRootMotionSource_ConstantForce> DashSource = MakeShared<FRootMotionSource_ConstantForce>();
	DashSource->InstanceName = DashRootMotionName;
	DashSource->AccumulateMode = ERootMotionAccumulateMode::Override;
	DashSource->Priority = static_cast<uint16>(FMath::Clamp(DashRootMotionPriority, 0, 65535));
	DashSource->Duration = DashDuration;
	DashSource->Force = Direction * (DashDistance / DashDuration);
	DashSource->StrengthOverTime = DashStrengthOverTime;

	// we handle the exit velocity ourselves in FinishDash
	DashSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;

	if (!bDashIgnoresGravity)
	{
		// keep the vertical velocity from gravity instead of overriding it
		DashSource->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	}

	// a dash cancels a slide or a dive
	if (bIsSliding)
	{
		StopSlide(true);
	}

	if (bIsDiving)
	{
		FinishDive(false);
	}

	const uint16 NewSourceID = ApplyRootMotionSource(DashSource);
	if (NewSourceID == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		return false;
	}

	if (IsFalling())
	{
		++AirDashesUsed;
	}

	bIsDashing = true;
	DashRootMotionSourceID = NewSourceID;
	DashWorldDirection = Direction;

	// face the dash direction instantly when not strafing
	if (!bIsStrafing && bRotateToDashDirection && CharacterOwner)
	{
		CharacterOwner->SetActorRotation(Direction.Rotation());
	}

	DashDirection = ComputeDashDirection(Direction, UpdatedComponent->GetComponentRotation(), bUseEightWayDashDirections);

	BroadcastMovementEvent(EActionMovementEvent::DashStart, Direction, false);

	return true;
}

void UActionCharacterMovementComponent::StopDash()
{
	if (bIsDashing)
	{
		FinishDash(true);
	}
}

void UActionCharacterMovementComponent::UpdateDashState()
{
	if (!bIsDashing)
	{
		return;
	}

	// the root motion source is flagged Finished after its last movement update
	const TSharedPtr<FRootMotionSource> DashSource = GetRootMotionSourceByID(DashRootMotionSourceID);
	if (!DashSource.IsValid()
		|| DashSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)
		|| DashSource->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval))
	{
		FinishDash(false);
	}
}

void UActionCharacterMovementComponent::FinishDash(bool bInterrupted)
{
	if (!bIsDashing)
	{
		return;
	}

	bIsDashing = false;

	// removal is deferred by the engine until the next movement update, before velocity is computed
	RemoveRootMotionSourceByID(DashRootMotionSourceID);
	DashRootMotionSourceID = 0;

	LastDashEndTime = GetWorldTime();

	// clamp horizontal exit speed. Anything above Max Walk Speed is kept as momentum.
	const FVector VerticalVelocity = Velocity - ProjectToGravityFloor(Velocity);
	const FVector HorizontalVelocity = ProjectToGravityFloor(Velocity).GetClampedToMaxSize(DashExitSpeed);
	Velocity = HorizontalVelocity + VerticalVelocity;

	BroadcastMovementEvent(EActionMovementEvent::DashEnd, DashWorldDirection, bInterrupted);
}

// -------------------------------------------------------------------------------------------------
// Dive
// -------------------------------------------------------------------------------------------------

FVector UActionCharacterMovementComponent::ComputeDiveVelocity(FVector CurrentVelocity) const
{
	const FVector DownDirection = GetGravityDirection();

	// keep horizontal momentum and any existing fall speed (upward speed is discarded)
	const FVector HorizontalVelocity = ProjectToGravityFloor(CurrentVelocity);
	const float HorizontalSpeed = HorizontalVelocity.Size();
	const float CurrentFallSpeed = FMath::Max(static_cast<float>(FVector::DotProduct(CurrentVelocity, DownDirection)), 0.0f);
	const float DownSpeed = CurrentFallSpeed + FMath::Max(DiveDownwardSpeed, 0.0f);

	const float Speed = FMath::Min(FMath::Sqrt((HorizontalSpeed * HorizontalSpeed) + (DownSpeed * DownSpeed)), FMath::Max(DiveMaxSpeed, 0.0f));
	if (Speed <= UE_KINDA_SMALL_NUMBER)
	{
		return FVector::ZeroVector;
	}

	// Blend of horizontal momentum and the downward push, expressed as an angle below horizontal.
	// The hard cap keeps the dive from getting flatter than DiveMinAngleBelowHorizontal.
	const float MinAngleRadians = FMath::DegreesToRadians(FMath::Clamp(DiveMinAngleBelowHorizontal, 0.0f, 90.0f));

	float AngleRadians = UE_HALF_PI;
	FVector HorizontalDirection = FVector::ZeroVector;
	if (HorizontalSpeed > UE_KINDA_SMALL_NUMBER)
	{
		HorizontalDirection = HorizontalVelocity / HorizontalSpeed;
		AngleRadians = FMath::Max(FMath::Atan2(DownSpeed, HorizontalSpeed), MinAngleRadians);
	}

	const FVector Direction = (HorizontalDirection * FMath::Cos(AngleRadians)) + (DownDirection * FMath::Sin(AngleRadians));

	return Direction.GetSafeNormal() * Speed;
}

bool UActionCharacterMovementComponent::CanStartDive() const
{
	if (!bCanDive || bIsDiving || !HasValidData() || DiveDownwardSpeed <= 0.0f || DiveMaxSpeed <= 0.0f)
	{
		return false;
	}

	if (UpdatedComponent->IsSimulatingPhysics())
	{
		return false;
	}

	// dives only happen in the air
	if (!IsFalling() || bIsSliding)
	{
		return false;
	}

	if (bIsDashing && !bCanDiveOutOfDash)
	{
		return false;
	}

	return AirDivesUsed < MaxAirDives;
}

bool UActionCharacterMovementComponent::TryStartDive()
{
	if (!CanStartDive())
	{
		return false;
	}

	// end the air dash first so the dive starts from the dash's exit velocity
	if (bIsDashing)
	{
		FinishDash(true);
	}

	const FVector DiveVelocity = ComputeDiveVelocity(Velocity);
	const float DiveSpeed = DiveVelocity.Size();
	if (DiveSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// constant velocity until landing or release; gravity is ignored while it is active
	TSharedPtr<FRootMotionSource_ConstantForce> DiveSource = MakeShared<FRootMotionSource_ConstantForce>();
	DiveSource->InstanceName = DiveRootMotionName;
	DiveSource->AccumulateMode = ERootMotionAccumulateMode::Override;
	DiveSource->Priority = static_cast<uint16>(FMath::Clamp(DiveRootMotionPriority, 0, 65535));
	DiveSource->Duration = -1.0f; // infinite, removed in FinishDive
	DiveSource->Force = DiveVelocity;
	DiveSource->StrengthOverTime = nullptr;

	// releasing or landing keeps the dive velocity
	DiveSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;

	const uint16 NewSourceID = ApplyRootMotionSource(DiveSource);
	if (NewSourceID == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		return false;
	}

	++AirDivesUsed;

	bIsDiving = true;
	DiveRootMotionSourceID = NewSourceID;
	DiveWorldDirection = DiveVelocity / DiveSpeed;
	DiveStartTime = GetWorldTime();
	DiveLandingSpeedBonus = 0.0f;
	DiveLandingTime = -1.0;

	// match the root motion right away, in case the dive is released before the next movement update
	Velocity = DiveVelocity;

	BroadcastMovementEvent(EActionMovementEvent::DiveStart, DiveWorldDirection, false);

	return true;
}

void UActionCharacterMovementComponent::StopDive()
{
	if (bIsDiving)
	{
		FinishDive(false);
	}
}

void UActionCharacterMovementComponent::UpdateDiveState()
{
	if (!bIsDiving)
	{
		return;
	}

	const TSharedPtr<FRootMotionSource> DiveSource = GetRootMotionSourceByID(DiveRootMotionSourceID);
	const bool bSourceGone = !DiveSource.IsValid()
		|| DiveSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)
		|| DiveSource->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval);

	const bool bTimedOut = DiveMaxDuration > 0.0f && (GetWorldTime() - DiveStartTime) >= DiveMaxDuration;

	if (bSourceGone || bTimedOut)
	{
		FinishDive(false);
	}
}

void UActionCharacterMovementComponent::FinishDive(bool bLanded)
{
	if (!bIsDiving)
	{
		return;
	}

	bIsDiving = false;

	// removal is deferred by the engine until the next movement update; the velocity is kept
	RemoveRootMotionSourceByID(DiveRootMotionSourceID);
	DiveRootMotionSourceID = 0;

	if (bLanded)
	{
		// remember the impact speed so a slide started on this landing can use it
		const float ImpactDownSpeed = FMath::Max(static_cast<float>(FVector::DotProduct(Velocity, GetGravityDirection())), 0.0f);
		DiveLandingSpeedBonus = ImpactDownSpeed * FMath::Max(DiveSlideSpeedTransfer, 0.0f);
		DiveLandingTime = GetWorldTime();
		DiveLandingVelocity = Velocity;
	}
	else
	{
		DiveLandingSpeedBonus = 0.0f;
		DiveLandingTime = -1.0;
		DiveLandingVelocity = FVector::ZeroVector;
	}

	BroadcastMovementEvent(EActionMovementEvent::DiveEnd, DiveWorldDirection, !bLanded);
}

bool UActionCharacterMovementComponent::IsDiveLandingFrame() const
{
	return DiveLandingTime >= 0.0 && DiveLandingTime == GetWorldTime();
}

float UActionCharacterMovementComponent::GetAvailableDiveLandingBonus() const
{
	// only valid during the frame of the landing that produced it
	return IsDiveLandingFrame() ? DiveLandingSpeedBonus : 0.0f;
}
