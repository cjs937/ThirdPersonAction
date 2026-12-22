# Code Map

A one-page tour of the C++ that exists today. Update it at the end of every task: add new classes, and change the "Button press" walkthrough when the flow changes.

Paths are under `Source/ActionGameTesting/`.

## The big picture

```
 Player presses a button
        |
        v
 ANenCharacter::SetupPlayerInputComponent      (binds every entry in UNenInputConfig)
        |  Started / Completed
        v
 UNenInputBufferComponent::BufferInput          (stores "Input.Light pressed at time T")
        |  every frame, before the ASC ticks
        v
 FNenInputBuffer::Process                       (drops entries older than 8 frames, retries the rest oldest first)
        |
        v
 UNenAbilitySystemComponent::TryAbilityInputPressed / AbilityInputReleased
        |  finds the ability granted with that input tag
        v
 Gameplay Ability runs                          (task 04 adds these, nothing is granted yet)
        |
        v
 Gameplay Effects change UNenAttributeSet       (Health, Energy, Output...)
```

Movement (move, look, jump, dash, slide, lock-on) does **not** go through this path. It stays on `AActionPlayerController` -> `AActionCharacter`, as it was before GAS.

## Who owns what

```
ANenCharacter  (Characters/)              derives from AActionCharacter
 |- UNenAbilitySystemComponent  (Abilities/)   the GAS brain: grants, activates, holds tags and effects
 |- UNenAttributeSet            (Attributes/)  the numbers: Health, Energy, Output...
 |- UNenInputBufferComponent    (Input/)       holds button presses for up to 8 frames
 |- Loadout  -> UNenLoadout      (Data/)       data asset: abilities + startup effects
 '- InputConfig -> UNenInputConfig (Input/)    data asset: input action -> input tag
```

## Classes, one line each

### Ours (the `Nen` code)

| File | What it is |
|---|---|
| `Core/NenGameplayTags.h/.cpp` | Every native gameplay tag (`Input.Light`, `Status.Dead`...). Use `NenGameplayTags::Input_Light` in C++ instead of typing strings. |
| `Core/NenCombatTiming.h` | 60 fps frame helpers. `SecondsToFrames(0.1)` = 6. |
| `Characters/NenCharacter.h/.cpp` | The player character. Creates the ASC, attribute set and input buffer. Initialises GAS on possess and applies the loadout's startup effects. |
| `Abilities/NenAbilitySystemComponent.h/.cpp` | Our ASC. Adds "find the ability for this input tag" and "press / release by tag". |
| `Attributes/NenAttributeSet.h/.cpp` | Health, MaxHealth, Energy, MaxEnergy, EnergyRegen, Output, MaxOutput, OutputGear, IncomingDamage. Clamps values, turns IncomingDamage into Health loss, adds `Status.Dead` at 0 Health. |
| `Input/NenInputConfig.h` | Data asset listing which Input Action sends which `Input.*` tag. |
| `Input/NenInputBuffer.h/.cpp` | Plain struct holding the buffered presses. No Unreal objects, so it can be tested directly. |
| `Input/NenInputBufferComponent.h/.cpp` | Component that feeds the buffer from input and drains it into the ASC every frame. |
| `Data/NenLoadout.h` | Data asset: list of abilities, startup attribute effect, energy regen effect. |
| `Data/NenAbilityData.h` | Empty for now. Task 04 fills it in (one asset per ability). |
| `Tests/*.cpp` | Automation tests. Run them in the editor: Tools > Session Frontend > Automation, filter `ActionGameTesting`. |

### Existing movement code (not GAS, we build on top of it)

| File | What it is |
|---|---|
| `ActionCharacter/ActionCharacter.h/.cpp` | Base character: coyote time, jump buffer, dash, slide, lock-on target. `ANenCharacter` derives from this. |
| `ActionCharacter/ActionCharacterMovementComponent.h/.cpp` | Momentum, slide and dash movement. Most movement tuning lives here. |
| `ActionCharacter/ActionPlayerController.h/.cpp` | Move / look / jump / dash / slide input, and lock-on target picking and camera. |
| `ActionCharacter/ActionAnimInstance.h/.cpp` | Feeds speed, in-air, sliding etc. to the Anim Blueprint. |
| `ActionCharacter/ActionAnimationDriver.h/.cpp` | Plays montages on movement events (jump, dash, slide). |
| `ActionCharacter/ActionLockOnTarget.h/.cpp` | Interface an actor implements to be lock-on-able. |
| `AttackSystem/AttackData.h/.cpp` | Older attack data asset, from before the GAS plan. |
| `ActionGameTesting*.h/.cpp` (root) | Unreal template base classes. `AActionPlayerController` still derives from the template player controller. |

## A button press, step by step

Good places for breakpoints if you want to watch it happen (F9 in Rider / VS, then PIE):

1. `ANenCharacter::OnAbilityInputPressed`: the press arrives with its tag.
2. `UNenInputBufferComponent::BufferInput`: it is stored with a timestamp.
3. `UNenInputBufferComponent::TickComponent`: next frame, the buffer is processed.
4. `UNenAbilitySystemComponent::TryAbilityInputPressed`: looks for an ability with that input tag. Today it finds none (task 04 grants abilities), so the press stays buffered for 8 frames and is then dropped.

## Words you will see

- **ASC**: Ability System Component. Holds abilities, active effects and tags for one actor.
- **Gameplay Effect (GE)**: a data-only rule that changes attributes or adds tags, e.g. "set Health to 100" or "+5 Energy every second".
- **Gameplay Tag**: a hierarchical name like `Action.Phase.Active`. We use tags instead of bools for states.
- **Spec**: a granted ability (or effect) instance on an ASC, with its level and input tag.
- **Authority**: the server copy of an actor. Granting abilities and applying startup effects only happen there.

## More detail

- `Docs/Architecture.md`: the overall design and why.
- `Docs/Systems/NN_*.md`: the spec for each task.
- `Docs/ProgressLog.md`: what each task built and what still needs editor work.
