// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Templates/Function.h"

/** One buffered press or release */
struct FNenBufferedInput
{
	FGameplayTag InputTag;
	bool bPressed = false;
	/** World time the input arrived, in seconds. Only ever compared after converting to frames */
	double Timestamp = 0.0;
};

/**
 *  Queue of ability inputs waiting to be handled. Plain struct with no engine dependencies, so the ordering
 *  and expiry rules can be tested with fake timestamps. UNenInputBufferComponent owns one and feeds it the ASC.
 */
struct ACTIONGAMETESTING_API FNenInputBuffer
{
	/** Adds an input. A new press replaces any older press (and stale release) of the same tag */
	void Add(const FGameplayTag& InputTag, bool bPressed, double Now);

	/**
	 *  Drops entries older than WindowFrames, then handles the rest oldest first.
	 *  TryPress: activate or forward the press. Return true when handled, false to keep retrying.
	 *  Release: forward the release. Releases wait behind a still-buffered press of the same tag.
	 */
	void Process(double Now, int32 WindowFrames,
		TFunctionRef<bool(const FGameplayTag&)> TryPress,
		TFunctionRef<void(const FGameplayTag&)> Release);

	const TArray<FNenBufferedInput>& GetEntries() const { return Entries; }

	void Reset() { Entries.Reset(); }

private:

	TArray<FNenBufferedInput> Entries;
};
