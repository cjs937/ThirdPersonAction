# Jump and Dash

## Purpose
Turn jump and dash into Gameplay Abilities that go through the input buffer, follow frame data, and lock or limit movement input through tags. The abilities decide **when** to jump or dash. The existing `AActionCharacter` and `UActionCharacterMovementComponent` still decide **how**: coyote time, air jumps, slide exit, hold-to-jump-higher, root-motion dash, air dash count, dash cooldown and dash direction all stay in that code and are reused, not rewritten.

## Depends on
Project Setup, Character and Attributes, Input Buffer, Ability Data and Action Instance.

## Owner / lives on
- `UNenGA_Jump` and `UNenGA_Dash`, subclasses of `UNenGameplayAbility`
- `UNenJumpData` and `UNenDashData`, subclasses of `UNenAbilityData` with the extra fields below
- Additions to `ANenCharacter`
- One small, explicitly allowed addition to `UActionCharacterMovementComponent` (see below)

Frames are counted by the base ability's frame timing from spec 04. Don't add a separate timer.

## Existing behavior this builds on
Read these before starting. Do not change them except where this spec says so.
- `AActionPlayerController` binds jump and dash and calls the character's virtual `DoJumpStart()`, `DoJumpEnd()` and `DoDash(FVector WorldDirection)`.
- `AActionCharacter::DoJumpStart()` handles leaving a slide, then calls `Jump()`. It also has its own jump buffer (`JumpBufferTime`) and coyote time (`CoyoteTime`, `CanJumpWhileFalling`).
- `AActionCharacter::DoDash()` resolves the no-input direction and calls `UActionCharacterMovementComponent::TryStartDash()`, which handles root motion, air dash count, cooldown and exit speed.
- Both raise movement events through `OnMovementEvent` (`Jump`, `AirJump`, `Land`, `DashStart`, `DashEnd`).

## New native tags
- `Movement.Grounded`, `Movement.Input.Locked`, `Movement.Input.Limited`
- `Action.Dashing`
- `Ability.Movement.Jump`, `Ability.Movement.Dash`
- `Event.Landed`
- `Status.Dead` if spec 02 didn't already add it

## ANenCharacter additions

### Route jump and dash input into the ability system
Override the parent's virtual input functions so the controller's existing bindings feed the input buffer instead of moving the character directly. No changes to `AActionPlayerController`.
- `DoJumpStart()` → `InputBuffer->BufferInput(Input.Jump, true)`
- `DoJumpEnd()` → `InputBuffer->BufferInput(Input.Jump, false)`
- `DoDash(FVector WorldDirection)` → `InputBuffer->BufferInput(Input.Dash, true)`, then return true

Add public functions that run the parent's original behavior, for the abilities to call:
- `ExecuteJumpStart()` → `AActionCharacter::DoJumpStart()`
- `ExecuteJumpEnd()` → `AActionCharacter::DoJumpEnd()`
- `bool ExecuteDash(FVector WorldDirection)` → `return AActionCharacter::DoDash(WorldDirection)`

Slide, dive, move, look and lock-on keep their current direct path. Don't route them.

### Turn off the duplicate jump buffer
In the `ANenCharacter` constructor, set `JumpBufferTime = 0` so the character's own buffer doesn't fire a second jump on landing. The GAS input buffer replaces it. Leave `CoyoteTime` as it is.

### Grounded tag and landing event
- Override `OnMovementModeChanged`. Call Super first (it handles coyote time and buffered slides), then set the loose tag `Movement.Grounded` to count 1 if `IsMovingOnGround()`, otherwise 0.
- Override `Landed`. Call Super first, then send a gameplay event `Event.Landed` to the character's own ASC.

## Allowed change to UActionCharacterMovementComponent
Add one override, `ScaleInputAcceleration`, and nothing else:
- Get the owner's ASC through `IAbilitySystemInterface` (no dependency on `ANenCharacter`).
- If it has `Movement.Input.Locked`, return zero.
- Else if it has `Movement.Input.Limited`, return the normal result × `LimitedInputScale`.
- Else, or if there is no ASC, return the normal result.
- Add `LimitedInputScale` as an editable property in a new `Action Movement|Input` category, default 0.35.

This is the only place movement input is locked or limited. Do not gate input in move handlers, do not use the controller's `SetIgnoreMoveInput`, and do not set `MaxWalkSpeed` to 0.

## Jump

### UNenJumpData fields
| Field | Default | Meaning |
| --- | --- | --- |
| GroundStartupFrames | 4 | Crouch before takeoff for a jump from the ground |
| AirStartupFrames | 0 | Startup for coyote and air jumps, which should feel instant |
| TakeoffConfirmFrames | 3 | How long to wait for the character's Jump or AirJump event after takeoff before giving up |
| InputLockedAirFrames | 6 | Frames after takeoff before air control unlocks |
| CutMultiplier | 0.5 | Upward velocity is multiplied by this on early release |
| LandingRecoveryFrames | 3 | Locked frames after landing |

Hold-to-jump-higher keeps using the character's existing `JumpMaxHoldTime`. Don't duplicate it in the data.

### Activation rules
- Input tag `Input.Jump`. Ability tag `Ability.Movement.Jump`.
- Blocked by `Action.Locked`, `Status.Stunned`, `Status.Dead`.
- Override `CanActivateAbility` to also require the character's `CanJump()`. That reuses the existing rules for coyote time, air jumps (`JumpMaxCount`) and jumping out of a dash, instead of requiring `Movement.Grounded`.
- The input buffer keeps retrying a buffered press until these pass or the window runs out.

### Phases
| Phase | Length | What happens | Tags held |
| --- | --- | --- | --- |
| Startup | GroundStartupFrames if grounded, else AirStartupFrames | Play the montage. No movement input | `Action.Locked`, `Movement.Input.Locked` |
| Takeoff | Up to TakeoffConfirmFrames | Call `ExecuteJumpStart()`, wait for the Jump or AirJump movement event | `Movement.Input.Locked` |
| Airborne | Until landing | Holding extends the jump through the existing hold time. Release cuts it. Air control unlocks after InputLockedAirFrames | `Movement.Input.Locked`, then `Movement.Input.Limited` |
| Landing recovery | LandingRecoveryFrames | Then end the ability | `Action.Locked` |

### Behavior
- On the takeoff frame, remove `Action.Locked` and call `ExecuteJumpStart()`. Listen to the character's `OnMovementEvent` for `Jump` or `AirJump`. If neither arrives within TakeoffConfirmFrames (for example, the coyote window closed during startup, or there was no room to stand up out of a slide), end the ability without jumping.
- Wait for input release (`WaitInputRelease`). On release: call `ExecuteJumpEnd()`, and if vertical velocity is above 0, multiply it by `CutMultiplier`. If the button was already released before takeoff, do this right after the jump is confirmed, so a quick tap gives a short hop.
- When InputLockedAirFrames have passed since takeoff, swap `Movement.Input.Locked` for `Movement.Input.Limited`.
- On `Event.Landed`, remove `Movement.Input.Limited`, add `Action.Locked`, run LandingRecoveryFrames, then end.
- On end or cancel for any reason, remove every tag this activation added. A stun mid-air must never leave a movement lock behind.
- Frame data decides takeoff timing. The montage is authored to match it.

### Network note
The jump cut sets velocity directly, which the server doesn't know about, so it can cause small corrections online. Acceptable for now. Leave a `// TODO(network):` comment at that line saying it should become a saved-move flag in the movement component later.

## Dash

### UNenDashData fields
| Field | Default | Meaning |
| --- | --- | --- |
| StartupFrames | 0 | Frames before the dash starts. 0 keeps today's instant dash |
| RecoveryFrames | 6 | Frames after the dash ends normally |
| EnergyCost | 0 | Uses the cost effect from spec 04 when above 0 |

Distance, duration, curve, air dash count, cooldown, exit speed and 8-way direction stay on `UActionCharacterMovementComponent` as they are.

### Activation rules
- Input tag `Input.Dash`. Ability tag `Ability.Movement.Dash`.
- Blocked by `Action.Locked`, `Status.Stunned`, `Status.Dead`.
- Override `CanActivateAbility` to also require the movement component's `CanStartDash()`. That covers air dash count and cooldown.

### Direction
At the moment the dash starts (after startup), ask the owning `AActionPlayerController` for `GetMoveInputWorldDirection()` and pass it to `ExecuteDash()`. A zero vector is fine: the existing no-input dash behavior (forward, or backward while locked on) handles it. With no `AActionPlayerController`, pass zero.

### Phases
| Phase | Length | What happens | Tags held |
| --- | --- | --- | --- |
| Startup | StartupFrames | Play the montage if set | `Action.Locked`, `Movement.Input.Locked` |
| Active | Until the movement component's `DashEnd` event | Call `ExecuteDash()`. If it returns false, end the ability | `Action.Dashing`, `Movement.Input.Locked` |
| Recovery | RecoveryFrames | Only after a normal DashEnd | `Action.Locked`, `Movement.Input.Limited` |

### Behavior
- Active does **not** hold `Action.Locked`, so jumping out of a dash keeps working through the existing `bCanJumpOutOfDash` rule. Later abilities that shouldn't start mid-dash can block on `Action.Dashing`.
- If `DashEnd` arrives with `bInterrupted` true (a jump, slide or dive cut the dash short), end immediately with no recovery, so the move that interrupted it isn't locked.
- On end or cancel, remove every tag this activation added.

## Acceptance criteria

### Jump
- Pressing jump while grounded plays startup and leaves the ground after GroundStartupFrames.
- A coyote jump after walking off a ledge still works and takes off with no startup.
- Air jumps still work when `JumpMaxCount` is above 1.
- Jumping out of a slide still works.
- Pressing jump in the last few frames before landing buffers and jumps once on landing. It never jumps twice.
- Pressing jump while stunned or during another ability's `Action.Locked` doesn't jump, and the buffered press expires on schedule.
- Holding jump gives a higher jump than tapping. Releasing early cuts upward speed.
- Movement input has no effect during startup or the first InputLockedAirFrames, then gives reduced control until landing.
- Landing applies the recovery frames, then the ability ends with no tags left on the ASC.
- Being stunned mid-jump ends the ability and leaves no `Movement.Input.*` or `Action.Locked` tags behind.

### Dash
- Dash behaves as before: same distance, direction rules, air dash count and cooldown.
- Pressing dash during another ability's `Action.Locked` buffers and dashes when allowed, or expires.
- Jumping out of a dash still works, and the dash ability ends without recovery.
- Movement input is ignored during startup and the dash, and reduced during recovery.
- No tags remain on the ASC after the dash ends or is cancelled.

### Shared
- Slide, dive, move, look and lock-on behave exactly as before.
- An automation test covers tag cleanup on cancel for both abilities.
- A test confirms `ScaleInputAcceleration` returns zero with `Movement.Input.Locked` and the scaled value with `Movement.Input.Limited`.

## Editor work for me (log it)
- `UNenJumpData` and `UNenDashData` assets, added to the test loadout
- Jump and dash montages timed to the frame data, or left empty if the existing animation driver already covers them
- Confirm the existing jump and dash input actions are still bound on the controller, and that neither is also in the `UNenInputConfig`

## Out of scope
Turning slide and dive into abilities, double jump changes, invincibility frames, dash cancels out of attacks (handled later by cancel windows from spec 04), network correction of the jump cut.
