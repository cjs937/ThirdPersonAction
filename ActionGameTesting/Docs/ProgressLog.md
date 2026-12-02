# Progress Log

Newest entries first. Each entry: date, task, what was built, which acceptance criteria pass, what's left, editor work needed from me.

---

## 2026-12-02: Task 03 Input config and input buffer

**Built**
- `Input/NenInputConfig.h`: `UNenInputConfig` (`UDataAsset`), a list of {`UInputAction`, input tag} pairs.
- `Input/NenInputBuffer.h/.cpp`: `FNenInputBuffer`, a plain struct that holds the queue and its rules, so tests can drive it with fake timestamps.
  - Processes entries oldest first and drops anything older than the window, measured in frames.
  - A failed press stays queued and is retried. A release waits behind a still-buffered press of the same tag.
  - A new press replaces the older press of the same tag, along with any release queued before it. That stale release belonged to the old press and would otherwise cut the new hold short.
- `Input/NenInputBufferComponent.h/.cpp`: `UNenInputBufferComponent`.
  - `BufferInput(Tag, bPressed)` tracks held tags and queues the input.
  - Its tick processes the queue against the ASC. `BufferWindowFrames` is editable and defaults to 8.
  - The ASC's tick has this component's tick as a prerequisite, so buffered inputs are handled before abilities update.
  - Only local input bindings feed it, so it only does work on the owning client.
- `UNenAbilitySystemComponent` gained input routing:
  - `FindAbilitySpecForInputTag` looks the ability up by the input tag in the spec's dynamic source tags.
  - `TryAbilityInputPressed` forwards the press if the ability is active, otherwise tries to activate it.
  - `AbilityInputReleased` forwards the release.
  - `AbilitySpecInputPressed/Released` overrides invoke the replicated InputPressed/InputReleased events with the running instance's prediction key, as Lyra does, so `WaitInputPress` and `WaitInputRelease` fire.
- `ANenCharacter` has an `InputBuffer` component and an editable `InputConfig`. `SetupPlayerInputComponent` binds every config entry: Started buffers a press, Completed buffers a release. Nothing in `AActionPlayerController` changed.
- `Core/NenCombatTiming.h`: `NenCombatTiming::FramesPerSecond = 60` and `SecondsToFrames()`. Spec 04 says this constant lives in a small `NenCombatTiming.h`. I created it now because the buffer needs it, and spec 04 should reuse it.

**Acceptance criteria**
- An automation test covers expiry and ordering with fake timestamps: **pass**. The tests are `ActionGameTesting.InputBuffer.Expiry`, `.FiresWhenAllowed` and `.Ordering`.
- A press older than 8 frames is dropped silently: **pass** (`Expiry`).
- A press during the last 8 frames of recovery activates on the first allowed frame: **pass at buffer level** (`FiresWhenAllowed`, which retries every frame and fires on the first frame the press is allowed). It needs a real ability (task 04/05) to check end to end.
- Press then release in one window gives a tap (activate, then release forwarded): **pass at buffer level** (`Ordering`).
- Holding then releasing a running ability's input fires its `WaitInputRelease`: **implemented, not yet testable**. No abilities exist and none are granted until task 04.

**Editor work for you**
- Create the ability input actions (Hand Right/Left, Body, Slot4, Ultimate, Light, Heavy, Grab, Output Up/Down) and add them to a mapping context in the controller's `DefaultMappingContexts`.
- Create a `UNenInputConfig` asset mapping each action to its `Input.*` tag, and assign it to the character's `InputConfig`. Don't put Jump, Dash, Move, Look, Slide or Lock-on in it.

---

## 2026-12-01: Task 02 Character, ASC and attributes

**Built**
- `Characters/NenCharacter.h/.cpp`: `ANenCharacter` (Abstract) is a subclass of `AActionCharacter` and implements `IAbilitySystemInterface`. Its constructor passes the `FObjectInitializer` through unchanged and doesn't override the movement component. It owns the ASC and the attribute set, and has an editable `Loadout`.
- `Abilities/NenAbilitySystemComponent.h/.cpp`: `UNenAbilitySystemComponent`, an empty project subclass of the ASC. It is replicated with replication mode Mixed.
- `Attributes/NenAttributeSet.h/.cpp`: Health/MaxHealth, Energy/MaxEnergy, EnergyRegen, Output/MaxOutput, OutputGear and the `IncomingDamage` meta attribute (not replicated).
  - All non-meta attributes replicate with RepNotify.
  - Values are clamped in `PreAttributeChange`. Base values are clamped again in `PostGameplayEffectExecute`.
  - Lowering a max pulls the current value down with it.
  - `IncomingDamage` turns into Health loss and is then reset to 0.
  - OutputGear is rounded and clamped to 1..5. Output is recomputed as `MaxOutput × OutputGear / 5` whenever either one changes.
  - `Status.Dead` (new native tag) is set when Health is 0 and removed when Health goes back above 0. Only the server sets it, and it replicates.
- `Data/NenLoadout.h`: `UNenLoadout` (`UPrimaryDataAsset`) with `Abilities`, `StartupAttributesEffect` and `EnergyRegenEffect`.
- `Data/NenAbilityData.h`: an **empty stub** `UNenAbilityData`. The spec said to forward-declare it, but UHT rejects a `UPROPERTY` whose class only has a forward declaration, so the stub has to exist. Spec 04 fills in its fields.
- On possession, the server applies the loadout's startup effect and regen effect once.

**ASC init:** server in `PossessedBy`, owning client in `PawnClientRestart`. There's no init guidance in the UE 5.8 GAS source. The usual guidance for a pawn-owned ASC is "server `PossessedBy`, client `AcknowledgePossession`". `PawnClientRestart` is the pawn-side hook that runs right after `AcknowledgePossession`, so we don't need to touch `AActionPlayerController`. The ASC also initializes actor info to the character itself in `InitializeComponent`, so simulated proxies get it too.

**Acceptance criteria**
- ASC with the attribute set, and starting values from the startup effect: **pass** (`ActionGameTesting.Attributes.StartupEffect`).
- +50 IncomingDamage lowers Health by 50 and leaves IncomingDamage at 0: **pass** (`ActionGameTesting.Attributes.IncomingDamage`).
- Health stays within 0..MaxHealth, and Output never goes above MaxOutput: **pass** (`ActionGameTesting.Attributes.Clamping`, which also covers adding and removing `Status.Dead`).
- OutputGear 3 with MaxOutput 100 gives Output 60: **pass** (`ActionGameTesting.Attributes.OutputGear`).
- Loadout abilities granted on spawn with their input tags: **deferred to task 04**, by your decision. The granting loop is a `TODO(task 04)` in `ANenCharacter::ApplyLoadout`.
- Movement, jump, dash, slide, dive and lock-on work exactly as before: **needs your check in PIE**. No movement code was changed, and every override calls `Super`.

**Editor work for you**
- Reparent your character Blueprint to `ANenCharacter`, or make a new Blueprint subclass of it.
- Create the startup effect: Instant, with Override modifiers. **Put each max (MaxHealth, MaxEnergy, MaxOutput) before its current value.** Modifiers apply in order, so a current value listed first would be clamped against a max of 0. Set OutputGear and let Output derive from it; don't set Output directly.
- Create the regen effect: Infinite, Period 1 s, adding EnergyRegen (attribute-based magnitude) to Energy.
- Create a test `UNenLoadout` with both effects and assign it to the character's `Loadout`.

---

## 2026-12-01: Task 00 Project setup

**Built**
- Enabled the `GameplayAbilities` plugin in `ActionGameTesting.uproject`.
- Added `GameplayAbilities`, `GameplayTags` and `GameplayTasks` to `PublicDependencyModuleNames`. All existing deps are kept.
- Created `Core/`, `Input/`, `Abilities/`, `Attributes/`, `Combat/`, `Characters/`, `Data/` and `Tests/` under `Source/ActionGameTesting/`, and added each one to `PublicIncludePaths`. The folders that have no code yet hold a `.gitkeep` so Git keeps them.
- Added `Core/NenGameplayTags.h/.cpp` with all 34 starting tags from the spec, declared as native tags in `namespace NenGameplayTags` (for example `NenGameplayTags::Input_Hand_Right`).
- Added the automation test `Tests/NenGameplayTagsTest.cpp` (`ActionGameTesting.GameplayTags.StartingTagsExist`).

**GAS global data:** no manual `InitGlobalData()` call is needed in UE 5.8. `IGameplayAbilitiesModule::GetAbilitySystemGlobals()` creates the globals the first time anything asks for them and calls `InitGlobalData()` itself (engine `GameplayAbilitiesModule.cpp`). So none was added.

**Acceptance criteria**
- Project compiles clean with the new modules: **pass** (Build.bat succeeded with no warnings or errors).
- All starting tags exist as native tags: **pass**. The automation test checks that each native tag is valid and resolves to the exact spec string through `UGameplayTagsManager`.
- Tags appear in the editor's tag picker: **needs your check** (see below).

**Left:** nothing in code.

**Editor work for you**
- Open Project Settings > Gameplay Tags (or any tag picker) and confirm the `Input`, `Action`, `Hands`, `Status`, `Limb`, `Event`, `SetByCaller` and `Element` tags are listed. No assets are needed for this task.