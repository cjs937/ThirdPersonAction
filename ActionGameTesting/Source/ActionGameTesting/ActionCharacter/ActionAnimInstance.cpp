// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionAnimInstance.h"
#include "ActionCharacter/ActionCharacter.h"
#include "ActionCharacter/ActionCharacterMovementComponent.h"

void UActionAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	CacheReferences();
}

void UActionAnimInstance::CacheReferences()
{
	ActionCharacter = Cast<AActionCharacter>(TryGetPawnOwner());
	ActionMovement = ActionCharacter ? ActionCharacter->GetActionMovement() : nullptr;
}

void UActionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// the pawn may not exist yet when the anim instance initializes (and is null in the editor preview)
	if (!ActionCharacter || !ActionMovement)
	{
		CacheReferences();

		if (!ActionCharacter || !ActionMovement)
		{
			return;
		}
	}

	CharacterVelocity = ActionMovement->Velocity;

	const FVector GroundVelocity = ActionMovement->ProjectToGravityFloor(CharacterVelocity);
	HorizontalSpeed = GroundVelocity.Size();
	VerticalSpeed = ActionMovement->GetGravitySpaceZ(CharacterVelocity);
	CurrentMaxSpeed = ActionMovement->GetMaxSpeed();

	bIsMoving = HorizontalSpeed > MovingSpeedThreshold;
	bHasMovementInput = !ActionMovement->GetCurrentAcceleration().IsNearlyZero();

	// movement direction relative to facing, in degrees
	if (HorizontalSpeed > UE_KINDA_SMALL_NUMBER)
	{
		const FVector LocalVelocity = ActionCharacter->GetActorRotation().UnrotateVector(GroundVelocity);
		MovementDirection = FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));
	}
	else
	{
		MovementDirection = 0.0f;
	}

	bIsInAir = ActionMovement->IsFalling();
	bIsCrouching = ActionMovement->IsCrouching();
	bIsSliding = ActionMovement->IsSliding();
	bIsDashing = ActionMovement->IsDashing();
	DashDirection = ActionMovement->GetDashDirection();
	bIsDiving = ActionMovement->IsDiving();
	bIsLockedOn = ActionCharacter->IsLockedOn();
	bIsStrafing = ActionMovement->IsStrafing();
}
