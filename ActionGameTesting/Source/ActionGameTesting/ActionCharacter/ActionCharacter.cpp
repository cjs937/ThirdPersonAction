// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionCharacter.h"
#include "ActionCharacter/ActionCharacterMovementComponent.h"
#include "ActionCharacter/ActionAnimationDriver.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"

AActionCharacter::AActionCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UActionCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// The controller rotation only drives the camera. The movement component decides how the character turns.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Holding jump for up to this long gives a higher jump
	JumpMaxHoldTime = 0.2f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.0f;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: the skeletal mesh, anim blueprint and animation driver are set in the Blueprint subclass
}

void AActionCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		MoveComp->OnMovementEvent.AddUniqueDynamic(this, &AActionCharacter::HandleMovementComponentEvent);
	}
}

// -------------------------------------------------------------------------------------------------
// Helpers
// -------------------------------------------------------------------------------------------------

double AActionCharacter::GetWorldTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

UActionCharacterMovementComponent* AActionCharacter::GetActionMovement() const
{
	return Cast<UActionCharacterMovementComponent>(GetCharacterMovement());
}

bool AActionCharacter::IsSliding() const
{
	const UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	return MoveComp && MoveComp->IsSliding();
}

bool AActionCharacter::IsDashing() const
{
	const UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	return MoveComp && MoveComp->IsDashing();
}

bool AActionCharacter::IsDiving() const
{
	const UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	return MoveComp && MoveComp->IsDiving();
}

EActionDashDirection AActionCharacter::GetDashDirection() const
{
	const UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	return MoveComp ? MoveComp->GetDashDirection() : EActionDashDirection::Forward;
}

bool AActionCharacter::IsLockedOn() const
{
	return IsValid(LockOnTarget);
}

FActionMovementEventContext AActionCharacter::MakeEventContext(EActionMovementEvent Event) const
{
	FActionMovementEventContext Context;
	Context.Event = Event;
	Context.DashDirection = GetDashDirection();
	Context.Velocity = GetVelocity();

	if (const UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		Context.WorldDirection = MoveComp->ProjectToGravityFloor(Context.Velocity).GetSafeNormal();
	}

	return Context;
}

// -------------------------------------------------------------------------------------------------
// Actions
// -------------------------------------------------------------------------------------------------

void AActionCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0.0f, Rotation.Yaw, 0.0f);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AActionCharacter::DoJumpStart()
{
	bJumpInputHeld = true;
	bBufferedJumpPending = false;

	// remember the press so it can be buffered until landing if the jump is not possible right now
	LastJumpPressTime = GetWorldTime();

	if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		// Jumping is not possible while crouched, so a slide has to stand up first.
		// Dashes are cancelled in OnJumped, only once the jump actually happens.
		if (MoveComp->IsSliding())
		{
			if (!bCanJumpOutOfSlide || JumpMaxCount <= 0 || !MoveComp->IsJumpAllowed())
			{
				return;
			}

			// fails (and keeps sliding) if there is no room to stand up
			if (!MoveComp->TryExitSlideForJump())
			{
				return;
			}
		}
	}

	Jump();
}

void AActionCharacter::DoJumpEnd()
{
	bJumpInputHeld = false;

	StopJumping();
}

bool AActionCharacter::DoDash(FVector WorldDirection)
{
	UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	if (!MoveComp)
	{
		return false;
	}

	FVector Direction = MoveComp->ProjectToGravityFloor(WorldDirection);

	if (Direction.IsNearlyZero())
	{
		switch (IsLockedOn() ? NoInputDashBehaviorLockedOn : NoInputDashBehavior)
		{
		case EActionNoInputDashBehavior::Forward:
			Direction = GetActorForwardVector();
			break;

		case EActionNoInputDashBehavior::Backward:
			Direction = -GetActorForwardVector();
			break;

		case EActionNoInputDashBehavior::None:
		default:
			return false;
		}
	}

	return MoveComp->TryStartDash(Direction);
}

void AActionCharacter::DoSlideStart()
{
	bSlideInputHeld = true;

	UActionCharacterMovementComponent* MoveComp = GetActionMovement();
	if (!MoveComp)
	{
		return;
	}

	// press-to-toggle mode: a second press ends the slide, or ends the dive and cancels the buffered slide
	if (!bSlideRequiresHeldInput)
	{
		if (MoveComp->IsSliding())
		{
			MoveComp->StopSlide(false);
			return;
		}

		if (MoveComp->IsDiving() || bSlideBuffered)
		{
			MoveComp->StopDive();
			bSlideBuffered = false;
			return;
		}
	}
	else if (MoveComp->IsSliding() || MoveComp->IsDiving())
	{
		return;
	}

	if (MoveComp->IsFalling())
	{
		// In the air the slide input dives. The dive becomes a slide on landing (if the input is still
		// held in hold mode), handled by the buffered slide in HandleBufferedActionsOnLanding.
		if (MoveComp->TryStartDive())
		{
			bSlideBuffered = true;
			return;
		}

		// no dive available: just start the slide when we land
		if (bBufferSlideWhileAirborne)
		{
			bSlideBuffered = true;
		}

		return;
	}

	MoveComp->TryStartSlide();
}

void AActionCharacter::DoSlideEnd()
{
	bSlideInputHeld = false;

	if (!bSlideRequiresHeldInput)
	{
		return;
	}

	bSlideBuffered = false;

	if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		MoveComp->StopSlide(false);

		// releasing mid-dive keeps the dive's velocity and lets gravity take over
		MoveComp->StopDive();
	}
}

// -------------------------------------------------------------------------------------------------
// Lock on
// -------------------------------------------------------------------------------------------------

void AActionCharacter::SetLockOnTarget(AActor* NewTarget)
{
	LockOnTarget = NewTarget;

	if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		MoveComp->SetStrafing(bStrafeWhileLockedOn && IsValid(NewTarget));
	}
}

// -------------------------------------------------------------------------------------------------
// Animation / events
// -------------------------------------------------------------------------------------------------

void AActionCharacter::SetAnimationDriver(UActionAnimationDriver* NewDriver)
{
	AnimationDriver = NewDriver;
}

void AActionCharacter::BroadcastMovementEvent(const FActionMovementEventContext& Context)
{
	OnMovementEvent.Broadcast(Context);

	if (AnimationDriver)
	{
		AnimationDriver->HandleMovementEvent(this, Context);
	}
}

void AActionCharacter::HandleMovementComponentEvent(const FActionMovementEventContext& Context)
{
	BroadcastMovementEvent(Context);
}

// -------------------------------------------------------------------------------------------------
// ACharacter interface
// -------------------------------------------------------------------------------------------------

bool AActionCharacter::CanJumpWhileFalling() const
{
	// Coyote time: the ground jump is still available for a moment after walking off a ledge.
	// The engine only asks this while JumpCurrentCount is 0, so the jump counts as a ground jump.
	if (!bCoyoteJumpAvailable || CoyoteTime <= 0.0f || LastLeftGroundTime < 0.0)
	{
		return false;
	}

	return (GetWorldTime() - LastLeftGroundTime) <= CoyoteTime;
}

bool AActionCharacter::CanJumpInternal_Implementation() const
{
	if (!bCanJumpOutOfDash && IsDashing())
	{
		return false;
	}

	return Super::CanJumpInternal_Implementation();
}

void AActionCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();

	// the jump press has been used
	LastJumpPressTime = -1.0;
	bCoyoteJumpAvailable = false;

	// The jump velocity has already been applied. Ending the dash or dive now removes its root motion before the
	// next velocity update, so its speed carries into the jump (dash speed is clamped to Dash Exit Speed).
	if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
	{
		if (MoveComp->IsDashing())
		{
			MoveComp->StopDash();
		}

		if (MoveComp->IsDiving())
		{
			MoveComp->StopDive();

			// an air jump out of a dive cancels the slide the dive would have turned into
			bSlideBuffered = false;
		}
	}

	// A buffered jump whose button was already released becomes a short jump, like a normal tap
	if (bBufferedJumpPending)
	{
		bBufferedJumpPending = false;

		if (!bJumpInputHeld)
		{
			StopJumping();
		}
	}

	BroadcastMovementEvent(MakeEventContext(JumpCurrentCount > 1 ? EActionMovementEvent::AirJump : EActionMovementEvent::Jump));
}

void AActionCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	BroadcastMovementEvent(MakeEventContext(EActionMovementEvent::Land));
}

void AActionCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	// Super resets the jump state when landing, so buffered actions are handled after it
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	const bool bWasOnGround = (PrevMovementMode == MOVE_Walking || PrevMovementMode == MOVE_NavWalking);

	if (MoveComp->IsFalling() && bWasOnGround)
	{
		LastLeftGroundTime = GetWorldTime();

		// Only walking off a ledge grants coyote time, not jumping or being launched upward
		bCoyoteJumpAvailable = !bPressedJump && MoveComp->GetGravitySpaceZ(MoveComp->Velocity) <= UE_KINDA_SMALL_NUMBER;
	}
	else if (MoveComp->IsMovingOnGround())
	{
		bCoyoteJumpAvailable = false;

		if (PrevMovementMode == MOVE_Falling)
		{
			HandleBufferedActionsOnLanding();
		}
	}
}

void AActionCharacter::HandleBufferedActionsOnLanding()
{
	const double Now = GetWorldTime();
	const bool bJumpBuffered = JumpBufferTime > 0.0f && LastJumpPressTime >= 0.0 && (Now - LastJumpPressTime) <= JumpBufferTime;

	// presses older than the buffer window are discarded
	LastJumpPressTime = -1.0;
	bBufferedJumpPending = false;

	if (bJumpBuffered)
	{
		// a buffered jump takes priority over a buffered slide
		bSlideBuffered = false;
		bBufferedJumpPending = true;
		Jump();
		return;
	}

	if (bSlideBuffered)
	{
		bSlideBuffered = false;

		if (!bSlideRequiresHeldInput || bSlideInputHeld)
		{
			if (UActionCharacterMovementComponent* MoveComp = GetActionMovement())
			{
				MoveComp->TryStartSlide();
			}
		}
	}
}
