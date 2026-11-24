// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ActionLockOnTarget.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UActionLockOnTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 *  Optional interface for actors that can be locked on to.
 *
 *  Actors do not need this interface to be targetable: anything that passes the player controller's
 *  lock-on filters can be targeted. Implement it to control targetability (for example, return false
 *  when dead), choose where the camera aims, or react to being targeted (for example, show a marker).
 *
 *  Blueprint note: when a Blueprint implements this interface, Can Be Locked On returns false until
 *  you implement it, so make it return true when the actor should be targetable.
 */
class ACTIONGAMETESTING_API IActionLockOnTarget
{
	GENERATED_BODY()

public:

	/** Return false to prevent this actor from being locked on to (or to break an existing lock) */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Lock On")
	bool CanBeLockedOn(AActor* LockingActor) const;
	virtual bool CanBeLockedOn_Implementation(AActor* LockingActor) const;

	/** World location the camera aims at while locked on */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Lock On")
	FVector GetLockOnLocation() const;
	virtual FVector GetLockOnLocation_Implementation() const;

	/** Called when an actor locks on to this one */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Lock On")
	void OnLockOnStarted(AActor* LockingActor);
	virtual void OnLockOnStarted_Implementation(AActor* LockingActor);

	/** Called when an actor releases its lock on this one */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Lock On")
	void OnLockOnEnded(AActor* LockingActor);
	virtual void OnLockOnEnded_Implementation(AActor* LockingActor);
};
