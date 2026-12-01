# Character, ASC and Attributes

## Purpose
Add the Gameplay Ability System to the existing action character: an Ability System Component, the core attribute set, and loadout-based ability granting. All existing movement, camera, lock-on and animation behavior must keep working exactly as before.

## Owner / lives on
- `ANenCharacter`: subclass of the existing `AActionCharacter`, plus `IAbilitySystemInterface`
- `UNenAbilitySystemComponent` (subclass of `UAbilitySystemComponent`) on `ANenCharacter`
- `UNenAttributeSet` registered with that ASC
- `UNenLoadout` (`UPrimaryDataAsset`)

## Depends on
Project Setup.

## Building on AActionCharacter
- `ANenCharacter` derives from `AActionCharacter`. Mark it `Abstract` like its parent; I make the Blueprint subclass.
- Its constructor takes `const FObjectInitializer&` and passes it to `Super` unchanged. Do not override the movement component class. `AActionCharacter` already sets `UActionCharacterMovementComponent`.
- Keep everything the parent does. Any override you add (for example `PossessedBy`, `BeginPlay`) must call `Super`.
- Do not edit `AActionCharacter`, `UActionCharacterMovementComponent` or `AActionPlayerController` in this task.
- Input routing for jump and dash is spec 05. This task does not change any input behavior.

## ASC setup
- Create the ASC as a default subobject on `ANenCharacter`. Replication mode: Mixed.
- The ASC lives on the character (not the PlayerState) for now. Owner and avatar are both the character.
- Initialize ability actor info on the server in `PossessedBy` and on the owning client in the place the installed engine version's guidance recommends for a pawn-owned ASC. Note the choice in the progress log.
- Grant every ability listed in the character's `UNenLoadout` on the server, storing each ability's input tag on its spec so the input buffer can find it.
- Apply the loadout's startup Gameplay Effect to set initial attribute values, and its energy regen effect.

## Attribute set
| Attribute | Notes |
| --- | --- |
| Health, MaxHealth | Health clamped to 0..MaxHealth |
| Energy, MaxEnergy | Energy clamped to 0..MaxEnergy |
| EnergyRegen | Energy per second, applied by a periodic infinite effect |
| Output, MaxOutput | Output clamped to 0..MaxOutput |
| OutputGear | 1..5, whole numbers. Output = MaxOutput × OutputGear / 5 |
| IncomingDamage | Meta attribute, not replicated. Converted to Health loss in `PostGameplayEffectExecute`, then reset to 0 |

- All non-meta attributes replicate with RepNotify using the standard GAS macros.
- Clamp in `PreAttributeChange` and again after execution where needed.
- When Health reaches 0, add the `Status.Dead` tag (add the native tag).

## Loadout
- `TArray<TObjectPtr<UNenAbilityData>> Abilities`
- `TSubclassOf<UGameplayEffect> StartupAttributesEffect`
- `TSubclassOf<UGameplayEffect> EnergyRegenEffect`

If `UNenAbilityData` doesn't exist yet when this task runs, forward-declare it and keep the array; spec 04 creates the class.

## Acceptance criteria
- A Blueprint of `ANenCharacter` possessed by the existing `AActionPlayerController` moves, jumps, dashes, slides, dives and locks on exactly as the old character did.
- The character has an ASC with the attribute set, and starting values come from the startup effect.
- Applying a test effect that adds 50 to IncomingDamage lowers Health by 50 and leaves IncomingDamage at 0.
- Health never goes below 0 or above MaxHealth. Output never exceeds MaxOutput.
- Setting OutputGear to 3 with MaxOutput 100 gives Output 60.
- Abilities from the loadout are granted on spawn with their input tags attached.

## Editor work for me (log it)
- Reparent my existing character Blueprint from `AActionCharacter` to `ANenCharacter` (Class Settings, Parent Class), or make a new Blueprint subclass.
- The startup and regen effects, and a test loadout.

## Out of scope
Abilities themselves, hitboxes, input routing.
