// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionPlayerController.h"
#include "ActionCharacter/ActionCharacter.h"
#include "ActionCharacter/ActionLockOnTarget.h"
#include "ActionGameTesting.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Pawn.h"

AActionPlayerController::AActionPlayerController()
{
	// ObjectTypeQuery3 is the Pawn object type in the default collision setup
	LockOnObjectTypes.Add(EObjectTypeQuery::ObjectTypeQuery3);

	LockOnTargetClass = APawn::StaticClass();
}

// -------------------------------------------------------------------------------------------------
// Helpers
// -------------------------------------------------------------------------------------------------

double AActionPlayerController::GetWorldTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

AActionCharacter* AActionPlayerController::GetActionCharacter() const
{
	return Cast<AActionCharacter>(GetPawn());
}

FVector AActionPlayerController::GetMoveInputWorldDirection() const
{
	if (MoveInput.IsNearlyZero() || MoveInput.Size() < DashInputThreshold)
	{
		return FVector::ZeroVector;
	}

	const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	return ((ForwardDirection * MoveInput.Y) + (RightDirection * MoveInput.X)).GetSafeNormal();
}

// -------------------------------------------------------------------------------------------------
// APlayerController interface
// -------------------------------------------------------------------------------------------------

void AActionPlayerController::SetupInputComponent()
{
	// adds the input mapping contexts
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInputComponent)
	{
		UE_LOG(LogActionGameTesting, Error, TEXT("'%s' Failed to find an Enhanced Input component! AActionPlayerController requires the Enhanced Input system."), *GetNameSafe(this));
		return;
	}

	// Pressed = Started, Released = Completed or Canceled (Canceled happens when an input trigger such as Hold fails)

	if (MoveAction)
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AActionPlayerController::OnMoveTriggered);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AActionPlayerController::OnMoveReleased);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AActionPlayerController::OnMoveReleased);
	}

	if (LookAction)
	{
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AActionPlayerController::OnLookTriggered);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Completed, this, &AActionPlayerController::OnLookReleased);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Canceled, this, &AActionPlayerController::OnLookReleased);
	}

	if (MouseLookAction)
	{
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AActionPlayerController::OnMouseLookTriggered);
	}

	if (JumpAction)
	{
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AActionPlayerController::OnJumpPressed);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AActionPlayerController::OnJumpReleased);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &AActionPlayerController::OnJumpReleased);
	}

	if (DashAction)
	{
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &AActionPlayerController::OnDashPressed);
	}

	if (SlideAction)
	{
		EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Started, this, &AActionPlayerController::OnSlidePressed);
		EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Completed, this, &AActionPlayerController::OnSlideReleased);
		EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Canceled, this, &AActionPlayerController::OnSlideReleased);
	}

	if (LockOnAction)
	{
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Started, this, &AActionPlayerController::OnLockOnPressed);
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Completed, this, &AActionPlayerController::OnLockOnReleased);
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Canceled, this, &AActionPlayerController::OnLockOnReleased);
	}

	if (SwitchTargetAction)
	{
		EnhancedInputComponent->BindAction(SwitchTargetAction, ETriggerEvent::Started, this, &AActionPlayerController::OnSwitchTargetPressed);
	}
}

void AActionPlayerController::PlayerTick(float DeltaTime)
{
	// validate the target before input and camera rotation are processed this frame
	UpdateLockOn(DeltaTime);

	Super::PlayerTick(DeltaTime);
}

void AActionPlayerController::UpdateRotation(float DeltaTime)
{
	APawn* ControlledPawn = GetPawn();

	if (ControlledPawn && IsLockedOn())
	{
		if (!bAllowLookInputWhileLockedOn)
		{
			RotationInput = FRotator::ZeroRotator;
		}

		const FVector ToTarget = GetLockOnLocation(LockOnTarget) - ControlledPawn->GetActorLocation();
		if (!ToTarget.IsNearlyZero())
		{
			FRotator DesiredRotation = ToTarget.Rotation();
			DesiredRotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(DesiredRotation.Pitch + LockOnCameraPitchOffset), LockOnMinPitch, LockOnMaxPitch);
			DesiredRotation.Roll = 0.0f;

			const FRotator NewRotation = LockOnCameraInterpSpeed > 0.0f
				? FMath::RInterpTo(GetControlRotation(), DesiredRotation, DeltaTime, LockOnCameraInterpSpeed)
				: DesiredRotation;

			SetControlRotation(NewRotation);
		}
	}
	else if (bIsRecenteringCamera)
	{
		if (ControlledPawn)
		{
			const FRotator DesiredRotation(CameraRecenterPitch, ControlledPawn->GetActorRotation().Yaw, 0.0f);

			const FRotator NewRotation = CameraRecenterInterpSpeed > 0.0f
				? FMath::RInterpTo(GetControlRotation(), DesiredRotation, DeltaTime, CameraRecenterInterpSpeed)
				: DesiredRotation;

			SetControlRotation(NewRotation);

			if (NewRotation.Equals(DesiredRotation, 0.5f))
			{
				bIsRecenteringCamera = false;
			}
		}
		else
		{
			bIsRecenteringCamera = false;
		}
	}

	// applies remaining look input, camera manager pitch limits, and pawn facing
	Super::UpdateRotation(DeltaTime);
}

void AActionPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	MoveInput = FVector2D::ZeroVector;
	bIsRecenteringCamera = false;
	SetLockOnTarget(nullptr);
}

void AActionPlayerController::OnUnPossess()
{
	// release the lock while the pawn is still possessed so it stops strafing
	SetLockOnTarget(nullptr);
	MoveInput = FVector2D::ZeroVector;
	bIsRecenteringCamera = false;

	Super::OnUnPossess();
}

void AActionPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetLockOnTarget(nullptr);

	Super::EndPlay(EndPlayReason);
}

// -------------------------------------------------------------------------------------------------
// Input handlers
// -------------------------------------------------------------------------------------------------

void AActionPlayerController::OnMoveTriggered(const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>();

	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoMove(MoveInput.X, MoveInput.Y);
	}
}

void AActionPlayerController::OnMoveReleased(const FInputActionValue& Value)
{
	MoveInput = FVector2D::ZeroVector;
}

void AActionPlayerController::OnLookTriggered(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	DoLook(LookAxis.X, LookAxis.Y, false);
}

void AActionPlayerController::OnLookReleased(const FInputActionValue& Value)
{
	// stick returned to center
	bGamepadSwitchLatched = false;
}

void AActionPlayerController::OnMouseLookTriggered(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	DoLook(LookAxis.X, LookAxis.Y, true);
}

void AActionPlayerController::OnJumpPressed(const FInputActionValue& Value)
{
	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoJumpStart();
	}
}

void AActionPlayerController::OnJumpReleased(const FInputActionValue& Value)
{
	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoJumpEnd();
	}
}

void AActionPlayerController::OnDashPressed(const FInputActionValue& Value)
{
	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoDash(GetMoveInputWorldDirection());
	}
}

void AActionPlayerController::OnSlidePressed(const FInputActionValue& Value)
{
	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoSlideStart();
	}
}

void AActionPlayerController::OnSlideReleased(const FInputActionValue& Value)
{
	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->DoSlideEnd();
	}
}

void AActionPlayerController::OnLockOnPressed(const FInputActionValue& Value)
{
	if (bHoldToLockOn)
	{
		TryLockOn();
	}
	else
	{
		ToggleLockOn();
	}
}

void AActionPlayerController::OnLockOnReleased(const FInputActionValue& Value)
{
	if (bHoldToLockOn)
	{
		ClearLockOnTarget();
	}
}

void AActionPlayerController::OnSwitchTargetPressed(const FInputActionValue& Value)
{
	SwitchTarget(Value.Get<float>());
}

void AActionPlayerController::DoLook(float Yaw, float Pitch, bool bFromMouse)
{
	if (IsLockedOn())
	{
		if (bSwitchTargetsWithLook)
		{
			HandleLockedOnLookInput(Yaw, bFromMouse);
		}

		if (!bAllowLookInputWhileLockedOn)
		{
			return;
		}
	}

	// manual camera input cancels recentering
	if (bIsRecenteringCamera && (!FMath::IsNearlyZero(Yaw) || !FMath::IsNearlyZero(Pitch)))
	{
		bIsRecenteringCamera = false;
	}

	AddYawInput(Yaw);
	AddPitchInput(Pitch);
}

void AActionPlayerController::HandleLockedOnLookInput(float Yaw, bool bFromMouse)
{
	if (bFromMouse)
	{
		// mouse input arrives as small per-frame deltas, so accumulate a flick
		const double Now = GetWorldTime();
		if (LastMouseSwitchInputTime < 0.0 || (Now - LastMouseSwitchInputTime) > MouseSwitchResetTime)
		{
			MouseSwitchAccumulator = 0.0f;
		}

		LastMouseSwitchInputTime = Now;
		MouseSwitchAccumulator += Yaw;

		if (MouseSwitchThreshold > 0.0f && FMath::Abs(MouseSwitchAccumulator) >= MouseSwitchThreshold)
		{
			const float SwitchDirection = MouseSwitchAccumulator;
			MouseSwitchAccumulator = 0.0f;
			SwitchTarget(SwitchDirection);
		}
	}
	else
	{
		// stick: switch once per flick, then wait for the stick to return toward center
		const float AbsYaw = FMath::Abs(Yaw);
		if (AbsYaw >= GamepadSwitchThreshold)
		{
			if (!bGamepadSwitchLatched)
			{
				bGamepadSwitchLatched = true;
				SwitchTarget(Yaw);
			}
		}
		else if (AbsYaw <= GamepadSwitchResetThreshold)
		{
			bGamepadSwitchLatched = false;
		}
	}
}

// -------------------------------------------------------------------------------------------------
// Lock on
// -------------------------------------------------------------------------------------------------

bool AActionPlayerController::IsLockedOn() const
{
	return IsValid(LockOnTarget);
}

bool AActionPlayerController::TryLockOn()
{
	if (AActor* NewTarget = FindBestLockOnTarget(nullptr))
	{
		SetLockOnTarget(NewTarget);
		return true;
	}

	if (bRecenterCameraWhenNoTarget && GetPawn())
	{
		bIsRecenteringCamera = true;
	}

	return false;
}

void AActionPlayerController::ToggleLockOn()
{
	if (IsLockedOn())
	{
		ClearLockOnTarget();
	}
	else
	{
		TryLockOn();
	}
}

void AActionPlayerController::ClearLockOnTarget()
{
	SetLockOnTarget(nullptr);
}

void AActionPlayerController::SetLockOnTarget(AActor* NewTarget)
{
	if (!IsValid(NewTarget))
	{
		NewTarget = nullptr;
	}

	if (NewTarget == LockOnTarget)
	{
		return;
	}

	// the previous target may already have been destroyed
	AActor* PreviousTarget = IsValid(LockOnTarget) ? LockOnTarget.Get() : nullptr;

	LockOnTarget = NewTarget;
	TimeWithoutLineOfSight = 0.0f;
	MouseSwitchAccumulator = 0.0f;
	bIsRecenteringCamera = false;

	APawn* ControlledPawn = GetPawn();

	if (PreviousTarget && PreviousTarget->Implements<UActionLockOnTarget>())
	{
		IActionLockOnTarget::Execute_OnLockOnEnded(PreviousTarget, ControlledPawn);
	}

	if (NewTarget && NewTarget->Implements<UActionLockOnTarget>())
	{
		IActionLockOnTarget::Execute_OnLockOnStarted(NewTarget, ControlledPawn);
	}

	if (AActionCharacter* ActionCharacter = GetActionCharacter())
	{
		ActionCharacter->SetLockOnTarget(NewTarget);
	}

	OnLockOnTargetChanged.Broadcast(NewTarget, PreviousTarget);
}

bool AActionPlayerController::SwitchTarget(float Direction)
{
	const APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || !IsLockedOn() || FMath::IsNearlyZero(Direction))
	{
		return false;
	}

	const double Now = GetWorldTime();
	if (LastTargetSwitchTime >= 0.0 && (Now - LastTargetSwitchTime) < TargetSwitchCooldown)
	{
		return false;
	}

	const FVector Origin = ControlledPawn->GetActorLocation();
	const float CurrentYaw = (GetLockOnLocation(LockOnTarget) - Origin).Rotation().Yaw;

	TArray<AActor*> Candidates;
	GatherLockOnCandidates(Candidates);

	AActor* BestTarget = nullptr;
	float BestAngle = TNumericLimits<float>::Max();

	for (AActor* Candidate : Candidates)
	{
		if (Candidate == LockOnTarget)
		{
			continue;
		}

		const FVector ToCandidate = GetLockOnLocation(Candidate) - Origin;
		if (ToCandidate.SizeSquared2D() < UE_KINDA_SMALL_NUMBER)
		{
			continue;
		}

		// positive = clockwise from above = to the right on screen
		const float DeltaYaw = FMath::FindDeltaAngleDegrees(CurrentYaw, static_cast<float>(ToCandidate.Rotation().Yaw));
		const bool bOnRequestedSide = Direction > 0.0f ? DeltaYaw > 0.0f : DeltaYaw < 0.0f;

		if (bOnRequestedSide && FMath::Abs(DeltaYaw) < BestAngle)
		{
			BestAngle = FMath::Abs(DeltaYaw);
			BestTarget = Candidate;
		}
	}

	if (!BestTarget)
	{
		return false;
	}

	SetLockOnTarget(BestTarget);
	LastTargetSwitchTime = Now;

	return true;
}

FVector AActionPlayerController::GetLockOnLocation(AActor* Target) const
{
	if (!IsValid(Target))
	{
		return FVector::ZeroVector;
	}

	if (Target->Implements<UActionLockOnTarget>())
	{
		return IActionLockOnTarget::Execute_GetLockOnLocation(Target);
	}

	return Target->GetActorLocation() + DefaultLockOnLocationOffset;
}

bool AActionPlayerController::IsValidLockOnCandidate(AActor* Candidate) const
{
	APawn* ControlledPawn = GetPawn();

	if (!IsValid(Candidate) || Candidate == ControlledPawn)
	{
		return false;
	}

	if (LockOnTargetClass && !Candidate->IsA(LockOnTargetClass))
	{
		return false;
	}

	if (!LockOnRequiredTag.IsNone() && !Candidate->ActorHasTag(LockOnRequiredTag))
	{
		return false;
	}

	if (Candidate->Implements<UActionLockOnTarget>() && !IActionLockOnTarget::Execute_CanBeLockedOn(Candidate, ControlledPawn))
	{
		return false;
	}

	if (bRequireLineOfSight && !HasLineOfSightToTarget(Candidate))
	{
		return false;
	}

	return true;
}

bool AActionPlayerController::HasLineOfSightToTarget(AActor* Target) const
{
	const APawn* ControlledPawn = GetPawn();
	const UWorld* World = GetWorld();

	if (!ControlledPawn || !World || !IsValid(Target))
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ActionLockOnLineOfSight), false, ControlledPawn);
	QueryParams.AddIgnoredActor(Target);

	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, ControlledPawn->GetPawnViewLocation(), GetLockOnLocation(Target), LineOfSightChannel, QueryParams);

	return !bBlocked;
}

void AActionPlayerController::GatherLockOnCandidates(TArray<AActor*>& OutCandidates) const
{
	OutCandidates.Reset();

	const APawn* ControlledPawn = GetPawn();
	const UWorld* World = GetWorld();

	if (!ControlledPawn || !World || LockOnObjectTypes.Num() == 0 || LockOnAcquireRadius <= 0.0f)
	{
		return;
	}

	const FVector Origin = ControlledPawn->GetActorLocation();

	const FCollisionObjectQueryParams ObjectQueryParams(LockOnObjectTypes);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ActionLockOnSearch), false, ControlledPawn);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectQueryParams, FCollisionShape::MakeSphere(LockOnAcquireRadius), QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();

		// an actor can be reported once per overlapping component
		if (!Candidate || OutCandidates.Contains(Candidate))
		{
			continue;
		}

		if (FVector::Dist(Origin, Candidate->GetActorLocation()) > LockOnAcquireRadius)
		{
			continue;
		}

		if (IsValidLockOnCandidate(Candidate))
		{
			OutCandidates.Add(Candidate);
		}
	}
}

AActor* AActionPlayerController::FindBestLockOnTarget(const AActor* IgnoredActor) const
{
	const APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return nullptr;
	}

	TArray<AActor*> Candidates;
	GatherLockOnCandidates(Candidates);

	if (Candidates.Num() == 0)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerViewPoint(ViewLocation, ViewRotation);

	// angles are measured on the ground plane so camera pitch does not matter
	const FVector ViewForward = FVector(ViewRotation.Vector().X, ViewRotation.Vector().Y, 0.0f).GetSafeNormal();
	const float MaxAngle = FMath::Max(LockOnMaxAngle, 0.0f);

	AActor* BestTarget = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (AActor* Candidate : Candidates)
	{
		if (Candidate == IgnoredActor)
		{
			continue;
		}

		const FVector ToCandidate = GetLockOnLocation(Candidate) - ViewLocation;
		const FVector ToCandidateFlat = FVector(ToCandidate.X, ToCandidate.Y, 0.0f).GetSafeNormal();

		float AngleDegrees = 0.0f;
		if (!ViewForward.IsNearlyZero() && !ToCandidateFlat.IsNearlyZero())
		{
			AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(ViewForward, ToCandidateFlat), -1.0, 1.0)));
		}

		if (AngleDegrees > MaxAngle)
		{
			continue;
		}

		const float Distance = FVector::Dist(ControlledPawn->GetActorLocation(), Candidate->GetActorLocation());
		const float AngleScore = MaxAngle > 0.0f ? AngleDegrees / MaxAngle : 0.0f;
		const float DistanceScore = LockOnAcquireRadius > 0.0f ? Distance / LockOnAcquireRadius : 0.0f;
		const float Score = (LockOnAngleWeight * AngleScore) + (LockOnDistanceWeight * DistanceScore);

		if (Score < BestScore)
		{
			BestScore = Score;
			BestTarget = Candidate;
		}
	}

	return BestTarget;
}

void AActionPlayerController::UpdateLockOn(float DeltaTime)
{
	if (!LockOnTarget)
	{
		return;
	}

	const APawn* ControlledPawn = GetPawn();
	AActor* Target = LockOnTarget;

	bool bTargetLost = !ControlledPawn || !IsValid(Target);

	if (!bTargetLost && Target->Implements<UActionLockOnTarget>())
	{
		bTargetLost = !IActionLockOnTarget::Execute_CanBeLockedOn(Target, GetPawn());
	}

	if (!bTargetLost && FVector::Dist(ControlledPawn->GetActorLocation(), Target->GetActorLocation()) > LockOnBreakDistance)
	{
		bTargetLost = true;
	}

	if (!bTargetLost && bRequireLineOfSight)
	{
		if (HasLineOfSightToTarget(Target))
		{
			TimeWithoutLineOfSight = 0.0f;
		}
		else
		{
			TimeWithoutLineOfSight += DeltaTime;
			bTargetLost = TimeWithoutLineOfSight > LineOfSightLossTolerance;
		}
	}

	if (!bTargetLost)
	{
		return;
	}

	AActor* NextTarget = (bAutoSwitchOnTargetLost && ControlledPawn) ? FindBestLockOnTarget(Target) : nullptr;
	SetLockOnTarget(NextTarget);
}
