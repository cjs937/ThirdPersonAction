# Ability Data, Base Ability and Action Instance

## Purpose
Describe moves as data, and run their frame-based phases inside a shared base ability class.

## Owner / lives on
- `UNenAbilityData` (`UPrimaryDataAsset`)
- `FNenActionInstance` (plain struct)
- `UNenGameplayAbility` (subclass of `UGameplayAbility`), instancing policy InstancedPerActor, net execution policy LocalPredicted

## Depends on
Character and Attributes, Input Buffer.

## UNenAbilityData
| Field | Type | Notes |
| --- | --- | --- |
| AbilityClass | `TSubclassOf<UNenGameplayAbility>` | |
| InputTag | `FGameplayTag` | |
| StartupFrames, ActiveFrames, RecoveryFrames | int32 | |
| CancelWindows | array of {StartFrame, EndFrame, CancelIntoTags} | frames counted from activation |
| bCanCharge | bool | |
| MaxChargeFrames | int32 | 0 = no cap |
| EnergyCost | float | applied through CostEffect with SetByCaller |
| CostEffect | `TSubclassOf<UGameplayEffect>` | |
| DamageEffect | `TSubclassOf<UGameplayEffect>` | |
| BaseDamage | float | |
| OutputScale | float | how much Output adds to damage |
| ChargeScale | float | how much charge adds to damage |
| OnHitEffects | array of `TSubclassOf<UGameplayEffect>` | statuses applied on hit |
| ActivationRequiredTags, ActivationBlockedTags, GrantedWhileActiveTags, CancelAbilitiesWithTags | `FGameplayTagContainer` | copied into the ability's tag rules |
| CueTags | `FGameplayTagContainer` | cosmetic only |
| Montage | `TObjectPtr<UAnimMontage>` | optional |

## FNenActionInstance
- Pointer to its `UNenAbilityData`
- Phase enum: None, Charging, Startup, Active, Recovery, Done
- FrameInPhase, TotalFrame, ChargeFrames
- Hit targets this activation (to hit each target once)

## Frame timing
There is no global combat clock. Each running ability measures its own frames:
- `FramesPerSecond` = 60, defined once (a constant in a small `NenCombatTiming.h`, or a developer setting).
- On activate, record the activation world time and start a ticking ability task (`UNenAbilityTask_FrameTick`, an ability task with ticking enabled).
- Every tick, the task computes `CurrentFrame = floor((Now - ActivationTime) × FramesPerSecond)` and calls the ability's `OnFrame(int32 Frame)` once for **every** frame crossed since the last tick, in order. If one tick jumps from frame 5 to frame 9, `OnFrame` runs for 6, 7, 8 and 9. This guarantees short windows are never skipped.
- All frame reads go through `int32 GetCombatFrame() const` on the base ability, so a fixed-step clock can replace this later without touching ability code.

## UNenGameplayAbility behavior
- On activate: commit cost, build a fresh `FNenActionInstance`, start the frame task, grant `Action.Locked`. If `bCanCharge` and the input is still held, enter Charging and add `Action.Charging`; otherwise enter Startup.
- Charging: count ChargeFrames each frame up to MaxChargeFrames. On input release, enter Startup.
- Each phase grants its `Action.Phase.*` tag and removes the previous one.
- Active phase: call the virtual hooks `OnActiveWindowBegin()` when it starts and `OnActiveWindowEnd()` when it ends. Leave them empty here. Hitboxes and `Event.Hit` handling come in a later spec; do not build any hit detection now.
- Cancel windows: while TotalFrame is inside a window, remove `Action.Locked` and add `Action.CancelWindow` so abilities with matching tags can activate and cancel this one.
- Recovery end: end the ability. On end: end the frame task, call `OnActiveWindowEnd()` if the active window was still open, and remove every tag this activation added.
- Add a function `ApplyHitToTarget(AActor* Target)` that applies DamageEffect (and OnHitEffects) to the target's ASC, so damage can be tested by calling it directly until hitboxes exist. Damage for a hit: `BaseDamage × (1 + OutputScale × Output / MaxOutput) × (1 + ChargeScale × ChargeFrames / max(MaxChargeFrames, 1))`, passed to DamageEffect with `SetByCaller.Damage`.
- If a montage is set, play it with `PlayMontageAndWait`. Frame data, not the montage, decides phase timing for now.

## Acceptance criteria
- A test ability with 6/3/12 frames is locked for exactly 21 frames after startup and reports each phase change on the right frame.
- A cancel window from frame 15 to 21 lets a listed ability activate and cancel it.
- With charging on, holding for 30 frames then releasing stores ChargeFrames = 30.
- No tags remain on the ASC after the ability ends, including when it is cancelled.
- A 3-frame active window still begins and ends (both hooks fire, in order) when a single update spans 5 frames.
- Automation tests cover phase timing, skipped-frame stepping and tag cleanup.

## Out of scope
Ability builder, sentence data, element tags in damage.
