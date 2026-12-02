// Fill out your copyright notice in the Description page of Project Settings.

#include "Input/NenInputBuffer.h"
#include "Core/NenCombatTiming.h"

void FNenInputBuffer::Add(const FGameplayTag& InputTag, bool bPressed, double Now)
{
	if (bPressed)
	{
		// Only the newest press per tag is kept. A release queued before it belongs to the old press,
		// and forwarding it after the new press would cut the new hold short.
		Entries.RemoveAll([&InputTag](const FNenBufferedInput& Entry)
		{
			return Entry.InputTag == InputTag;
		});
	}

	Entries.Add({ InputTag, bPressed, Now });
}

void FNenInputBuffer::Process(double Now, int32 WindowFrames,
	TFunctionRef<bool(const FGameplayTag&)> TryPress,
	TFunctionRef<void(const FGameplayTag&)> Release)
{
	Entries.RemoveAll([Now, WindowFrames](const FNenBufferedInput& Entry)
	{
		return NenCombatTiming::SecondsToFrames(Now - Entry.Timestamp) > WindowFrames;
	});

	// Tags whose press is still waiting this pass; their releases must stay queued behind them.
	TArray<FGameplayTag, TInlineAllocator<4>> PendingPressTags;

	for (int32 Index = 0; Index < Entries.Num();)
	{
		const FNenBufferedInput Entry = Entries[Index];

		bool bHandled;
		if (Entry.bPressed)
		{
			bHandled = TryPress(Entry.InputTag);
			if (!bHandled)
			{
				PendingPressTags.AddUnique(Entry.InputTag);
			}
		}
		else if (PendingPressTags.Contains(Entry.InputTag))
		{
			bHandled = false;
		}
		else
		{
			Release(Entry.InputTag);
			bHandled = true;
		}

		if (bHandled)
		{
			Entries.RemoveAt(Index);
		}
		else
		{
			++Index;
		}
	}
}
