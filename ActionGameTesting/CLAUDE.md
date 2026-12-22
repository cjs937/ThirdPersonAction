# Nen Game Prototype

Online 1v1 battle simulator where players design their own abilities, inspired by anime power systems (Hunter x Hunter, Jujutsu Kaisen). Unreal Engine 5, C++, Gameplay Ability System (GAS).

The Unreal project and C++ module are both named `ActionGameTesting` (Unreal Engine 5.8). Use that name for module, file and folder paths everywhere. If any doc says `NenGame`, treat it as `ActionGameTesting`. New classes still use the `Nen` prefix so the GAS layer is easy to tell apart from the existing movement code.

## Your role

I design the architecture. You implement it. Build exactly what the specs describe, in the style they describe.

## Before writing code

1. Read `Docs/Architecture.md`.
2. Read the spec in `Docs/Systems/` for the system you are building, and any spec it lists under "Depends on".
3. Make a short plan and check it against the spec before editing files.
4. If the spec is unclear, contradicts another spec, contradicts existing code, or seems wrong, stop and ask. Do not guess.
5. Never change the architecture, a public API, or another system's spec without asking first.

## Hard rules

- C++ only. Never create, edit, move or delete `.uasset` or `.umap` files. I make Blueprints, data assets, montages and levels myself. If something needs an asset, describe what I should make in the progress log.
- Combat timing is counted in frames at 60 frames per second, measured from elapsed time by the base ability (see `Docs/Systems/04_AbilityDataAndActionInstance.md`). Never compare raw seconds in combat logic, and always step through every frame crossed since the last update so short windows are never skipped. There is no separate combat clock system.
- States are Gameplay Tags. No hand-set lock bools. A tag is granted by something that is active and removed when that thing ends.
- Runtime combat state lives in plain structs (`FNenActionInstance`), not UObjects.
- Cosmetics (VFX, SFX, camera shake) go through Gameplay Cues, never inside ability logic.
- Keep classes small and single-purpose. Prefer composition over deep inheritance.
- Expose tuning values as `UPROPERTY(EditDefaultsOnly)` so I can tune them in the editor. No magic numbers.

## Conventions

- Class prefix: `Nen` (`ANenCharacter`, `UNenAttributeSet`, `FNenActionInstance`).
- Source layout: `Source/ActionGameTesting/<System>/` (for example `Source/ActionGameTesting/Input/`). Add every new folder to `PublicIncludePaths` in `ActionGameTesting.Build.cs`, following the existing pattern there.
- Native gameplay tags are declared in `NenGameplayTags.h/.cpp` with `UE_DECLARE_GAMEPLAY_TAG_EXTERN` / `UE_DEFINE_GAMEPLAY_TAG`. Add new tags there, never as raw strings.
- Tag roots: `Input.*`, `Status.*`, `Action.*`, `Hands.*`, `Limb.*`, `Element.*`, `Vow.*`, `Event.*`, `SetByCaller.*`, `GameplayCue.*`.
- Comment the why, not the what.

## Existing code: do not break it

This project already contains working code. Leave it alone unless a spec explicitly says to change a specific file.

- `Source/ActionGameTesting/ActionCharacter/`: my movement prototype. `AActionCharacter`, `UActionCharacterMovementComponent` (jump with coyote time and jump buffering, root-motion dash with air dashes, slide, dive, momentum), `AActionPlayerController` (input and lock-on), `UActionAnimInstance` and `UActionAnimationDriver`.
- `Source/ActionGameTesting/AttackSystem/`: an early `UAttackData` asset. It is superseded by `UNenAbilityData` but must not be deleted.
- `Source/ActionGameTesting/Variant_*` and the `ActionGameTesting*` classes in the module root: Unreal template samples. Never edit them.

If a spec would duplicate, replace or conflict with any of this, stop and ask before writing code.

## Build

Compile after every meaningful change and fix all errors and new warnings before finishing:

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" ActionGameTestingEditor Win64 Development -Project="F:\Documents\Repos\ThirdPersonAction\ActionGameTesting\ActionGameTesting.uproject" -WaitMutex
```
If possible open a terminal and dump the live build output to it.

If the build still fails after 3 focused attempts, stop and log what failed and why.

When waiting on a build or long-running command, always use a timeout (e.g. timeout 900 bash -c '…') and check whether the build process is still alive, not only whether a marker string appeared in a log. Never use an unbounded until/while loop.

## Tests

Where a spec has acceptance criteria that can be checked in code, write an Automation test under `Source/ActionGameTesting/Tests/` named `ActionGameTesting.<System>.<Case>`. Run tests with:

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "F:\Documents\Repos\ThirdPersonAction\ActionGameTesting\ActionGameTesting.uproject" -ExecCmds="Automation RunTests ActionGameTesting;Quit" -unattended -nullrhi -nosplash
```

## When you finish a task

1. Make sure the build is clean.
2. Tick the task in `Docs/Tasks.md`.
3. Add an entry to the top of `Docs/ProgressLog.md`: what you built, which acceptance criteria pass, what is left, and anything I need to do in the editor (assets, Blueprint subclasses, input mappings).
4. Commit on the current branch with a message like `InputBuffer: buffer presses and releases for 8 frames`. If the project is not a Git repository, do not create one; note in the log that nothing was committed.