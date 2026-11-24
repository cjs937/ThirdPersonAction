// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionLockOnTarget.h"
#include "GameFramework/Actor.h"

bool IActionLockOnTarget::CanBeLockedOn_Implementation(AActor* LockingActor) const
{
	return true;
}

FVector IActionLockOnTarget::GetLockOnLocation_Implementation() const
{
	const AActor* Actor = Cast<const AActor>(this);
	return Actor ? Actor->GetActorLocation() : FVector::ZeroVector;
}

void IActionLockOnTarget::OnLockOnStarted_Implementation(AActor* LockingActor)
{
}

void IActionLockOnTarget::OnLockOnEnded_Implementation(AActor* LockingActor)
{
}
