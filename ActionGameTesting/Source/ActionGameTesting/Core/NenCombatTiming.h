// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/** Combat timing is counted in frames at a fixed rate, measured from elapsed time. Defined once here. */
namespace NenCombatTiming
{
	inline constexpr int32 FramesPerSecond = 60;

	/** Whole frames contained in an elapsed time. Floors, so a frame only counts once it has fully passed */
	inline int32 SecondsToFrames(double ElapsedSeconds)
	{
		return FMath::FloorToInt32(ElapsedSeconds * FramesPerSecond);
	}
}
