// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "GameplayTagsManager.h"
#include "Core/NenGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenGameplayTagsStartingTagsExistTest, "ActionGameTesting.GameplayTags.StartingTagsExist",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenGameplayTagsStartingTagsExistTest::RunTest(const FString& Parameters)
{
	using namespace NenGameplayTags;

	// Pairs the native handle with the spec's string so a typo in either side fails the test.
	const TArray<TPair<FGameplayTag, const TCHAR*>> StartingTags = {
		{ Input_Hand_Right, TEXT("Input.Hand.Right") },
		{ Input_Hand_Left, TEXT("Input.Hand.Left") },
		{ Input_Body, TEXT("Input.Body") },
		{ Input_Slot4, TEXT("Input.Slot4") },
		{ Input_Ultimate, TEXT("Input.Ultimate") },
		{ Input_Jump, TEXT("Input.Jump") },
		{ Input_Dash, TEXT("Input.Dash") },
		{ Input_Light, TEXT("Input.Light") },
		{ Input_Heavy, TEXT("Input.Heavy") },
		{ Input_Grab, TEXT("Input.Grab") },
		{ Input_Output_Up, TEXT("Input.Output.Up") },
		{ Input_Output_Down, TEXT("Input.Output.Down") },
		{ Action_Locked, TEXT("Action.Locked") },
		{ Action_Phase_Startup, TEXT("Action.Phase.Startup") },
		{ Action_Phase_Active, TEXT("Action.Phase.Active") },
		{ Action_Phase_Recovery, TEXT("Action.Phase.Recovery") },
		{ Action_Charging, TEXT("Action.Charging") },
		{ Action_CancelWindow, TEXT("Action.CancelWindow") },
		{ Hands_Busy_Right, TEXT("Hands.Busy.Right") },
		{ Hands_Busy_Left, TEXT("Hands.Busy.Left") },
		{ Status_Shocked, TEXT("Status.Shocked") },
		{ Status_Stunned, TEXT("Status.Stunned") },
		{ Status_Dead, TEXT("Status.Dead") },
		{ Limb_Hand_Right, TEXT("Limb.Hand.Right") },
		{ Limb_Hand_Left, TEXT("Limb.Hand.Left") },
		{ Limb_Foot_Right, TEXT("Limb.Foot.Right") },
		{ Limb_Foot_Left, TEXT("Limb.Foot.Left") },
		{ Limb_Torso, TEXT("Limb.Torso") },
		{ Limb_Head, TEXT("Limb.Head") },
		{ Event_Hit, TEXT("Event.Hit") },
		{ Event_Window_Active_Begin, TEXT("Event.Window.Active.Begin") },
		{ Event_Window_Active_End, TEXT("Event.Window.Active.End") },
		{ SetByCaller_Damage, TEXT("SetByCaller.Damage") },
		{ SetByCaller_Duration, TEXT("SetByCaller.Duration") },
		{ Element_Static, TEXT("Element.Static") },
	};

	UGameplayTagsManager& TagsManager = UGameplayTagsManager::Get();
	for (const TPair<FGameplayTag, const TCHAR*>& Entry : StartingTags)
	{
		TestTrue(FString::Printf(TEXT("Native tag %s is valid"), Entry.Value), Entry.Key.IsValid());

		const FGameplayTag Requested = TagsManager.RequestGameplayTag(FName(Entry.Value), false);
		TestTrue(FString::Printf(TEXT("Tag %s is registered"), Entry.Value), Requested.IsValid());
		TestEqual(FString::Printf(TEXT("Native tag matches %s"), Entry.Value), Entry.Key, Requested);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
