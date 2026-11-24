// Fill out your copyright notice in the Description page of Project Settings.

#include "ActionCharacter/ActionAnimationDriver.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

namespace ActionAnimationDriver
{
	static UAnimInstance* GetAnimInstance(const ACharacter* Character)
	{
		if (!IsValid(Character))
		{
			return nullptr;
		}

		const USkeletalMeshComponent* Mesh = Character->GetMesh();
		return Mesh ? Mesh->GetAnimInstance() : nullptr;
	}
}

// -------------------------------------------------------------------------------------------------
// UActionAnimationDriver
// -------------------------------------------------------------------------------------------------

void UActionAnimationDriver::HandleMovementEvent_Implementation(ACharacter* Character, const FActionMovementEventContext& Context)
{
	// base driver does nothing; subclasses decide how to animate events
}

// -------------------------------------------------------------------------------------------------
// UActionMontageAnimationDriver
// -------------------------------------------------------------------------------------------------

void UActionMontageAnimationDriver::HandleMovementEvent_Implementation(ACharacter* Character, const FActionMovementEventContext& Context)
{
	if (!IsValid(Character))
	{
		return;
	}

	switch (Context.Event)
	{
	case EActionMovementEvent::Jump:
		PlayMontage(Character, JumpMontage);
		break;

	case EActionMovementEvent::AirJump:
		if (AirJumpMontage.HasMontage())
		{
			PlayMontage(Character, AirJumpMontage);
		}
		else if (bUseJumpMontageForAirJump)
		{
			PlayMontage(Character, JumpMontage);
		}
		break;

	case EActionMovementEvent::Land:
		PlayMontage(Character, LandMontage);
		break;

	case EActionMovementEvent::DashStart:
		ActiveDashMontage = nullptr;
		if (const FActionMontageSettings* DashSettings = FindDashMontage(Context.DashDirection))
		{
			ActiveDashMontage = PlayMontage(Character, *DashSettings);
			ActiveDashBlendOutTime = DashSettings->StopBlendOutTime;
		}
		break;

	case EActionMovementEvent::DashEnd:
		HandleDashEnd(Character);
		break;

	case EActionMovementEvent::SlideStart:
		ActiveSlideMontage = PlayMontage(Character, SlideMontage);
		break;

	case EActionMovementEvent::SlideEnd:
		HandleSlideEnd(Character, Context.bInterrupted);
		break;

	case EActionMovementEvent::DiveStart:
		ActiveDiveMontage = PlayMontage(Character, DiveMontage);
		break;

	case EActionMovementEvent::DiveEnd:
		if (bStopDiveMontageOnDiveEnd && ActiveDiveMontage)
		{
			StopMontage(Character, ActiveDiveMontage, DiveMontage.StopBlendOutTime);
		}
		ActiveDiveMontage = nullptr;
		break;

	default:
		break;
	}
}

UAnimMontage* UActionMontageAnimationDriver::PlayMontage(ACharacter* Character, const FActionMontageSettings& Settings)
{
	UAnimMontage* Montage = Settings.Montage;
	if (!Montage)
	{
		return nullptr;
	}

	UAnimInstance* AnimInstance = ActionAnimationDriver::GetAnimInstance(Character);
	if (!AnimInstance)
	{
		return nullptr;
	}

	const float PlayRate = FMath::Max(Settings.PlayRate, 0.01f);
	const float Length = AnimInstance->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::MontageLength, FMath::Max(Settings.StartTime, 0.0f), Settings.bStopAllMontages);

	if (Length <= 0.0f)
	{
		return nullptr;
	}

	if (!Settings.StartSection.IsNone() && Montage->IsValidSectionName(Settings.StartSection))
	{
		AnimInstance->Montage_JumpToSection(Settings.StartSection, Montage);
	}

	return Montage;
}

void UActionMontageAnimationDriver::StopMontage(ACharacter* Character, UAnimMontage* Montage, float BlendOutTime)
{
	if (!Montage)
	{
		return;
	}

	UAnimInstance* AnimInstance = ActionAnimationDriver::GetAnimInstance(Character);
	if (AnimInstance && AnimInstance->Montage_IsActive(Montage))
	{
		AnimInstance->Montage_Stop(FMath::Max(BlendOutTime, 0.0f), Montage);
	}
}

const FActionMontageSettings* UActionMontageAnimationDriver::FindDashMontage(EActionDashDirection Direction) const
{
	const FActionMontageSettings* Found = DashMontages.Find(Direction);
	if (Found && Found->HasMontage())
	{
		return Found;
	}

	if (!bFallBackToCardinalDashMontage)
	{
		return nullptr;
	}

	EActionDashDirection Fallback;
	switch (Direction)
	{
	case EActionDashDirection::ForwardLeft:
	case EActionDashDirection::ForwardRight:
		Fallback = EActionDashDirection::Forward;
		break;

	case EActionDashDirection::BackwardLeft:
	case EActionDashDirection::BackwardRight:
		Fallback = EActionDashDirection::Backward;
		break;

	default:
		// already a cardinal direction with no montage
		return nullptr;
	}

	Found = DashMontages.Find(Fallback);
	return (Found && Found->HasMontage()) ? Found : nullptr;
}

void UActionMontageAnimationDriver::HandleDashEnd(ACharacter* Character)
{
	if (bStopDashMontageOnDashEnd && ActiveDashMontage)
	{
		StopMontage(Character, ActiveDashMontage, ActiveDashBlendOutTime);
	}

	ActiveDashMontage = nullptr;
}

void UActionMontageAnimationDriver::HandleSlideEnd(ACharacter* Character, bool bInterrupted)
{
	UAnimMontage* Montage = ActiveSlideMontage;
	ActiveSlideMontage = nullptr;

	if (!Montage)
	{
		return;
	}

	UAnimInstance* AnimInstance = ActionAnimationDriver::GetAnimInstance(Character);
	if (!AnimInstance || !AnimInstance->Montage_IsActive(Montage))
	{
		return;
	}

	// play the stand-up section when the slide finished normally, otherwise blend out so the next action can take over
	if (!bInterrupted && !SlideEndSection.IsNone() && Montage->IsValidSectionName(SlideEndSection))
	{
		AnimInstance->Montage_JumpToSection(SlideEndSection, Montage);
	}
	else
	{
		AnimInstance->Montage_Stop(FMath::Max(SlideMontage.StopBlendOutTime, 0.0f), Montage);
	}
}
