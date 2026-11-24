// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActionGameTestingPlayerController.h"
#include "Engine/EngineTypes.h"
#include "ActionPlayerController.generated.h"

class UInputAction;
class AActionCharacter;
struct FInputActionValue;

/** Broadcast when the lock-on target changes. NewTarget is null when the lock is released */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FActionLockOnTargetChangedSignature, AActor*, NewTarget, AActor*, PreviousTarget);

/**
 *  Player controller for the action character.
 *
 *  - Adds the input mapping contexts (inherited from AActionGameTestingPlayerController)
 *  - Binds move, look, jump, dash, slide, lock-on and switch-target input and routes it to the AActionCharacter
 *  - Handles lock-on: target selection, validation, switching, and steering the camera toward the target
 *
 *  Lock-on is local to this controller (not replicated).
 */
UCLASS(Abstract)
class ACTIONGAMETESTING_API AActionPlayerController : public AActionGameTestingPlayerController
{
	GENERATED_BODY()

public:

	AActionPlayerController();

	/** Broadcast when the lock-on target changes (use it to show a target marker) */
	UPROPERTY(BlueprintAssignable, Category="Lock On")
	FActionLockOnTargetChangedSignature OnLockOnTargetChanged;

protected:

	// ---------------------------------------------------------------------------------------------
	// Input actions
	// ---------------------------------------------------------------------------------------------

	/** Move input (Axis2D: X = right, Y = forward) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> MoveAction;

	/** Gamepad look input (Axis2D) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> LookAction;

	/** Mouse look input (Axis2D) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> MouseLookAction;

	/** Jump input (Digital) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> JumpAction;

	/** Dash input (Digital). Dashes in the direction of the move input */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> DashAction;

	/** Slide input (Digital) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> SlideAction;

	/** Lock-on input (Digital) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> LockOnAction;

	/** Switch target input (Axis1D: negative = left, positive = right). Optional */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input|Actions")
	TObjectPtr<UInputAction> SwitchTargetAction;

	/** Move input below this size dashes using the character's No Input Dash Behavior */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input|Dash", meta=(ClampMin="0", ClampMax="1"))
	float DashInputThreshold = 0.2f;

	// ---------------------------------------------------------------------------------------------
	// Lock on: targeting
	// ---------------------------------------------------------------------------------------------

	/** If true, lock-on lasts while the input is held. If false, the input toggles lock-on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	bool bHoldToLockOn = false;

	/** Maximum distance from the character to acquire a target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0", Units="cm"))
	float LockOnAcquireRadius = 1500.0f;

	/** The lock breaks when the target is farther than this from the character */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0", Units="cm"))
	float LockOnBreakDistance = 2000.0f;

	/** Maximum horizontal angle between the camera direction and a target for it to be acquired */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0", ClampMax="180", Units="deg"))
	float LockOnMaxAngle = 60.0f;

	/** How much being close to the center of the screen matters when choosing a target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0"))
	float LockOnAngleWeight = 1.0f;

	/** How much being close to the character matters when choosing a target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0"))
	float LockOnDistanceWeight = 0.5f;

	/** Collision object types searched for targets */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	TArray<TEnumAsByte<EObjectTypeQuery>> LockOnObjectTypes;

	/** Only actors of this class (or subclasses) can be targeted. Empty allows any actor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	TSubclassOf<AActor> LockOnTargetClass;

	/** If set, only actors with this tag can be targeted */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	FName LockOnRequiredTag = NAME_None;

	/** Offset added to the actor location to aim at, for actors that do not implement the Action Lock On Target interface */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	FVector DefaultLockOnLocationOffset = FVector(0.0f, 0.0f, 50.0f);

	/** If true, targets must be visible from the character */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	bool bRequireLineOfSight = true;

	/** Trace channel used for line of sight checks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(EditCondition="bRequireLineOfSight"))
	TEnumAsByte<ECollisionChannel> LineOfSightChannel = ECC_Visibility;

	/** How long the current target can stay out of sight before the lock breaks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting", meta=(ClampMin="0", Units="s", EditCondition="bRequireLineOfSight"))
	float LineOfSightLossTolerance = 1.0f;

	/** If true, losing the current target automatically locks on to the next best target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Targeting")
	bool bAutoSwitchOnTargetLost = true;

	// ---------------------------------------------------------------------------------------------
	// Lock on: switching
	// ---------------------------------------------------------------------------------------------

	/** If true, flicking the look input sideways while locked on switches targets */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching")
	bool bSwitchTargetsWithLook = true;

	/** Minimum time between target switches */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching", meta=(ClampMin="0", Units="s"))
	float TargetSwitchCooldown = 0.25f;

	/** Gamepad stick X value that triggers a switch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching", meta=(ClampMin="0", ClampMax="1"))
	float GamepadSwitchThreshold = 0.7f;

	/** The stick must return below this X value before it can switch again */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching", meta=(ClampMin="0", ClampMax="1"))
	float GamepadSwitchResetThreshold = 0.3f;

	/** Accumulated mouse X movement that triggers a switch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching", meta=(ClampMin="0"))
	float MouseSwitchThreshold = 15.0f;

	/** Accumulated mouse movement is cleared if the mouse stops for this long */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Switching", meta=(ClampMin="0", Units="s"))
	float MouseSwitchResetTime = 0.15f;

	// ---------------------------------------------------------------------------------------------
	// Lock on: camera
	// ---------------------------------------------------------------------------------------------

	/** If true, look input still turns the camera while locked on (the lock still pulls it back toward the target) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera")
	bool bAllowLookInputWhileLockedOn = false;

	/** How fast the camera turns toward the target. 0 snaps instantly */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(ClampMin="0"))
	float LockOnCameraInterpSpeed = 10.0f;

	/** Pitch added to the look-at rotation. Negative values look down at the target from above */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(Units="deg"))
	float LockOnCameraPitchOffset = -10.0f;

	/** Lowest camera pitch while locked on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(ClampMin="-89", ClampMax="89", Units="deg"))
	float LockOnMinPitch = -45.0f;

	/** Highest camera pitch while locked on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(ClampMin="-89", ClampMax="89", Units="deg"))
	float LockOnMaxPitch = 20.0f;

	/** If true, pressing lock-on with no valid target turns the camera to face the character's forward direction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera")
	bool bRecenterCameraWhenNoTarget = true;

	/** How fast the camera recenters. 0 snaps instantly */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(ClampMin="0", EditCondition="bRecenterCameraWhenNoTarget"))
	float CameraRecenterInterpSpeed = 10.0f;

	/** Camera pitch after recentering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lock On|Camera", meta=(ClampMin="-89", ClampMax="89", Units="deg", EditCondition="bRecenterCameraWhenNoTarget"))
	float CameraRecenterPitch = -10.0f;

	// ---------------------------------------------------------------------------------------------
	// Runtime state (visible in the details panel while playing, for debugging)
	// ---------------------------------------------------------------------------------------------

	/** Current lock-on target */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	TObjectPtr<AActor> LockOnTarget;

	/** Latest move input (X = right, Y = forward) */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Input|State")
	FVector2D MoveInput = FVector2D::ZeroVector;

	/** How long the current target has been out of sight */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	float TimeWithoutLineOfSight = 0.0f;

	/** World time of the last target switch. Negative if none */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	double LastTargetSwitchTime = -1.0;

	/** True after a gamepad switch until the stick returns toward center */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	bool bGamepadSwitchLatched = false;

	/** Accumulated mouse X movement for switching */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	float MouseSwitchAccumulator = 0.0f;

	/** World time of the last mouse look input while locked on. Negative if none */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	double LastMouseSwitchInputTime = -1.0;

	/** True while the camera is recentering */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Lock On|State")
	bool bIsRecenteringCamera = false;

public:

	// ---------------------------------------------------------------------------------------------
	// Lock on API
	// ---------------------------------------------------------------------------------------------

	/** Locks on to the best target in view. Returns true if a target was found */
	UFUNCTION(BlueprintCallable, Category="Lock On")
	bool TryLockOn();

	/** Locks on if not locked on, otherwise releases the lock */
	UFUNCTION(BlueprintCallable, Category="Lock On")
	void ToggleLockOn();

	/** Sets the lock-on target directly (nullptr releases the lock) */
	UFUNCTION(BlueprintCallable, Category="Lock On")
	void SetLockOnTarget(AActor* NewTarget);

	/** Releases the lock */
	UFUNCTION(BlueprintCallable, Category="Lock On")
	void ClearLockOnTarget();

	/** Switches to the nearest target to the left (Direction < 0) or right (Direction > 0) of the current one. Returns true if the target changed */
	UFUNCTION(BlueprintCallable, Category="Lock On")
	bool SwitchTarget(float Direction);

	UFUNCTION(BlueprintPure, Category="Lock On")
	AActor* GetLockOnTarget() const { return LockOnTarget; }

	UFUNCTION(BlueprintPure, Category="Lock On")
	bool IsLockedOn() const;

	/** World location the camera aims at for the given target */
	UFUNCTION(BlueprintPure, Category="Lock On")
	FVector GetLockOnLocation(AActor* Target) const;

	/** Returns true if the actor passes all lock-on filters (class, tag, interface, line of sight) */
	UFUNCTION(BlueprintPure, Category="Lock On")
	bool IsValidLockOnCandidate(AActor* Candidate) const;

	// ---------------------------------------------------------------------------------------------
	// Input API (also callable from UI)
	// ---------------------------------------------------------------------------------------------

	/** Turns the camera, or switches targets while locked on */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoLook(float Yaw, float Pitch, bool bFromMouse);

	/** World direction of the current move input relative to the camera. Zero if below Dash Input Threshold */
	UFUNCTION(BlueprintPure, Category="Input")
	FVector GetMoveInputWorldDirection() const;

protected:

	// ---------------------------------------------------------------------------------------------
	// APlayerController interface
	// ---------------------------------------------------------------------------------------------

	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void UpdateRotation(float DeltaTime) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---------------------------------------------------------------------------------------------
	// Input handlers
	// ---------------------------------------------------------------------------------------------

	void OnMoveTriggered(const FInputActionValue& Value);
	void OnMoveReleased(const FInputActionValue& Value);
	void OnLookTriggered(const FInputActionValue& Value);
	void OnLookReleased(const FInputActionValue& Value);
	void OnMouseLookTriggered(const FInputActionValue& Value);
	void OnJumpPressed(const FInputActionValue& Value);
	void OnJumpReleased(const FInputActionValue& Value);
	void OnDashPressed(const FInputActionValue& Value);
	void OnSlidePressed(const FInputActionValue& Value);
	void OnSlideReleased(const FInputActionValue& Value);
	void OnLockOnPressed(const FInputActionValue& Value);
	void OnLockOnReleased(const FInputActionValue& Value);
	void OnSwitchTargetPressed(const FInputActionValue& Value);

	// ---------------------------------------------------------------------------------------------
	// Lock on internals
	// ---------------------------------------------------------------------------------------------

	/** Returns the possessed pawn as an action character (or null) */
	AActionCharacter* GetActionCharacter() const;

	/** Collects every valid target within the acquire radius */
	void GatherLockOnCandidates(TArray<AActor*>& OutCandidates) const;

	/** Finds the best target in view, ignoring IgnoredActor */
	AActor* FindBestLockOnTarget(const AActor* IgnoredActor) const;

	/** Checks that the current target is still valid and handles losing it */
	void UpdateLockOn(float DeltaTime);

	/** Returns true if the character can see the target */
	bool HasLineOfSightToTarget(AActor* Target) const;

	/** Handles look input while locked on (target switching) */
	void HandleLockedOnLookInput(float Yaw, bool bFromMouse);

	/** Current world time, or 0 if there is no world */
	double GetWorldTime() const;
};
