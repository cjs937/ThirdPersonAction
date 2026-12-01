# Project Setup

## Purpose
Prepare the C++ project for GAS, Enhanced Input and native gameplay tags.

## Depends on
Nothing.

## Work
- Enable the `GameplayAbilities` plugin in the `.uproject`.
- Add module dependencies in `ActionGameTesting.Build.cs`: `GameplayAbilities`, `GameplayTags`, `GameplayTasks` (`EnhancedInput` is already there). Keep every existing dependency.
- Create subfolders under `Source/ActionGameTesting/`: `Core/`, `Input/`, `Abilities/`, `Attributes/`, `Combat/`, `Characters/`, `Data/`, `Tests/`, and add each one to `PublicIncludePaths` in `ActionGameTesting.Build.cs`.
- Create `NenGameplayTags.h/.cpp` with native tags (see list below).
- Initialize the GAS global data if this engine version requires it (`UAbilitySystemGlobals::Get().InitGlobalData()` in the module or asset manager startup). Check what the installed engine version needs and note it in the progress log.

## Starting tags
- `Input.Hand.Right`, `Input.Hand.Left`, `Input.Body`, `Input.Slot4`, `Input.Ultimate`, `Input.Jump`, `Input.Dash`, `Input.Light`, `Input.Heavy`, `Input.Grab`, `Input.Output.Up`, `Input.Output.Down`
- `Action.Locked`, `Action.Phase.Startup`, `Action.Phase.Active`, `Action.Phase.Recovery`, `Action.Charging`, `Action.CancelWindow`
- `Hands.Busy.Right`, `Hands.Busy.Left`
- `Status.Shocked`, `Status.Stunned`
- `Limb.Hand.Right`, `Limb.Hand.Left`, `Limb.Foot.Right`, `Limb.Foot.Left`, `Limb.Torso`, `Limb.Head`
- `Event.Hit`, `Event.Window.Active.Begin`, `Event.Window.Active.End`
- `SetByCaller.Damage`, `SetByCaller.Duration`
- `Element.Static`

## Acceptance criteria
- Project compiles clean with the new modules.
- All starting tags exist as native tags and appear in the editor's tag picker.

## Out of scope
Any gameplay code.
