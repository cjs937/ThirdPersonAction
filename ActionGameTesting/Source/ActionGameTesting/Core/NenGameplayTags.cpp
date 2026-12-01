// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/NenGameplayTags.h"

namespace NenGameplayTags
{
	// Input
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Hand_Right, "Input.Hand.Right", "Right hand ability input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Hand_Left, "Input.Hand.Left", "Left hand ability input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Body, "Input.Body", "Body ability input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Slot4, "Input.Slot4", "Fourth ability slot input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Ultimate, "Input.Ultimate", "Ultimate ability input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Jump, "Input.Jump", "Jump input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Dash, "Input.Dash", "Dash input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Light, "Input.Light", "Light attack input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Heavy, "Input.Heavy", "Heavy attack input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Grab, "Input.Grab", "Grab input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Output_Up, "Input.Output.Up", "Raise output input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Output_Down, "Input.Output.Down", "Lower output input.");

	// Action
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Locked, "Action.Locked", "An action is running and blocks other actions.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Phase_Startup, "Action.Phase.Startup", "Running action is in its startup frames.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Phase_Active, "Action.Phase.Active", "Running action is in its active frames.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Phase_Recovery, "Action.Phase.Recovery", "Running action is in its recovery frames.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Charging, "Action.Charging", "Running action is charging.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_CancelWindow, "Action.CancelWindow", "Running action can be cancelled.");

	// Hands
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hands_Busy_Right, "Hands.Busy.Right", "Right hand is in use.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hands_Busy_Left, "Hands.Busy.Left", "Left hand is in use.");

	// Status
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Shocked, "Status.Shocked", "Affected by static shock.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Stunned, "Status.Stunned", "Stunned and cannot act.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Dead, "Status.Dead", "Health reached 0.");

	// Limb
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Hand_Right, "Limb.Hand.Right", "Right hand hitbox.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Hand_Left, "Limb.Hand.Left", "Left hand hitbox.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Foot_Right, "Limb.Foot.Right", "Right foot hitbox.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Foot_Left, "Limb.Foot.Left", "Left foot hitbox.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Torso, "Limb.Torso", "Torso hitbox.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Limb_Head, "Limb.Head", "Head hitbox.");

	// Event
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hit, "Event.Hit", "A hitbox overlapped a target.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Window_Active_Begin, "Event.Window.Active.Begin", "Montage notify: active window begins.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Window_Active_End, "Event.Window.Active.End", "Montage notify: active window ends.");

	// SetByCaller
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "Damage magnitude passed into a gameplay effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Duration, "SetByCaller.Duration", "Duration passed into a gameplay effect.");

	// Element
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Element_Static, "Element.Static", "Static (electric) element.");
}
