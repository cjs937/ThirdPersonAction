// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "Input/NenInputBuffer.h"
#include "Core/NenCombatTiming.h"
#include "Core/NenGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NenInputBufferTest
{
	constexpr int32 WindowFrames = 8;

	/** Mid-frame timestamp, so floating point never lands an age exactly on a frame boundary */
	double FrameTime(int32 Frame)
	{
		return (Frame + 0.5) / NenCombatTiming::FramesPerSecond;
	}

	/** Records every call the buffer makes, in order, as "+Tag" for presses and "-Tag" for releases */
	struct FRecorder
	{
		TArray<FString> Calls;
		/** Tags whose press currently succeeds. Anything else fails and stays buffered */
		TSet<FGameplayTag> Activatable;

		void Process(FNenInputBuffer& Buffer, double Now)
		{
			Buffer.Process(Now, WindowFrames,
				[this](const FGameplayTag& Tag)
				{
					Calls.Add(TEXT("+") + Tag.ToString());
					return Activatable.Contains(Tag);
				},
				[this](const FGameplayTag& Tag)
				{
					Calls.Add(TEXT("-") + Tag.ToString());
				});
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenInputBufferExpiryTest, "ActionGameTesting.InputBuffer.Expiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenInputBufferExpiryTest::RunTest(const FString& Parameters)
{
	using namespace NenInputBufferTest;
	const FGameplayTag Light = NenGameplayTags::Input_Light;

	FNenInputBuffer Buffer;
	FRecorder Recorder;
	Buffer.Add(Light, true, FrameTime(0));

	Recorder.Process(Buffer, FrameTime(WindowFrames));
	TestEqual(TEXT("Press 8 frames old is still retried"), Recorder.Calls.Num(), 1);
	TestEqual(TEXT("Failed press stays buffered"), Buffer.GetEntries().Num(), 1);

	Recorder.Calls.Reset();
	Recorder.Activatable.Add(Light);
	Recorder.Process(Buffer, FrameTime(WindowFrames + 1));
	TestEqual(TEXT("Press older than 8 frames is never tried again"), Recorder.Calls.Num(), 0);
	TestEqual(TEXT("Press older than 8 frames is dropped"), Buffer.GetEntries().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenInputBufferRecoveryTest, "ActionGameTesting.InputBuffer.FiresWhenAllowed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenInputBufferRecoveryTest::RunTest(const FString& Parameters)
{
	using namespace NenInputBufferTest;
	const FGameplayTag Heavy = NenGameplayTags::Input_Heavy;

	// Pressed during the last frames of another ability's recovery: fails until frame 5, then fires.
	FNenInputBuffer Buffer;
	FRecorder Recorder;
	Buffer.Add(Heavy, true, FrameTime(0));
	for (int32 Frame = 0; Frame < 5; ++Frame)
	{
		Recorder.Process(Buffer, FrameTime(Frame));
	}
	TestEqual(TEXT("Retried every frame while blocked"), Recorder.Calls.Num(), 5);

	Recorder.Activatable.Add(Heavy);
	Recorder.Process(Buffer, FrameTime(5));
	TestEqual(TEXT("Activates on the first allowed frame"), Recorder.Calls.Num(), 6);
	TestEqual(TEXT("Handled press is removed"), Buffer.GetEntries().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenInputBufferOrderingTest, "ActionGameTesting.InputBuffer.Ordering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenInputBufferOrderingTest::RunTest(const FString& Parameters)
{
	using namespace NenInputBufferTest;
	const FGameplayTag Light = NenGameplayTags::Input_Light;
	const FGameplayTag Heavy = NenGameplayTags::Input_Heavy;

	// Oldest first.
	{
		FNenInputBuffer Buffer;
		FRecorder Recorder;
		Recorder.Activatable = { Light, Heavy };
		Buffer.Add(Heavy, true, FrameTime(0));
		Buffer.Add(Light, true, FrameTime(1));
		Recorder.Process(Buffer, FrameTime(1));
		TestEqual(TEXT("Processed oldest first"), Recorder.Calls, TArray<FString>{ TEXT("+Input.Heavy"), TEXT("+Input.Light") });
	}

	// Only the newest press per tag is kept.
	{
		FNenInputBuffer Buffer;
		Buffer.Add(Light, true, FrameTime(0));
		Buffer.Add(Light, false, FrameTime(1));
		Buffer.Add(Light, true, FrameTime(3));
		TestEqual(TEXT("One entry per tag after a re-press"), Buffer.GetEntries().Num(), 1);
		TestEqual(TEXT("The kept press is the newest"), Buffer.GetEntries()[0].Timestamp, FrameTime(3));
	}

	// Press then release in one window is a tap: the release waits behind the blocked press.
	{
		FNenInputBuffer Buffer;
		FRecorder Recorder;
		Buffer.Add(Light, true, FrameTime(0));
		Buffer.Add(Light, false, FrameTime(1));
		Recorder.Process(Buffer, FrameTime(1));
		TestEqual(TEXT("Release not forwarded while its press is blocked"), Recorder.Calls, TArray<FString>{ TEXT("+Input.Light") });
		TestEqual(TEXT("Release stays queued"), Buffer.GetEntries().Num(), 2);

		Recorder.Calls.Reset();
		Recorder.Activatable.Add(Light);
		Recorder.Process(Buffer, FrameTime(2));
		TestEqual(TEXT("Activate, then release forwarded"), Recorder.Calls, TArray<FString>{ TEXT("+Input.Light"), TEXT("-Input.Light") });
		TestEqual(TEXT("Both handled"), Buffer.GetEntries().Num(), 0);
	}

	// A release with no buffered press (the ability is already running) is forwarded at once.
	{
		FNenInputBuffer Buffer;
		FRecorder Recorder;
		Buffer.Add(Heavy, false, FrameTime(0));
		Recorder.Process(Buffer, FrameTime(0));
		TestEqual(TEXT("Release forwarded straight away"), Recorder.Calls, TArray<FString>{ TEXT("-Input.Heavy") });
	}

	// A blocked press of one tag doesn't hold up other tags.
	{
		FNenInputBuffer Buffer;
		FRecorder Recorder;
		Recorder.Activatable = { Light };
		Buffer.Add(Heavy, true, FrameTime(0));
		Buffer.Add(Light, true, FrameTime(0));
		Recorder.Process(Buffer, FrameTime(0));
		TestEqual(TEXT("Other tags still fire"), Recorder.Calls, TArray<FString>{ TEXT("+Input.Heavy"), TEXT("+Input.Light") });
		TestEqual(TEXT("Only the blocked press remains"), Buffer.GetEntries().Num(), 1);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
