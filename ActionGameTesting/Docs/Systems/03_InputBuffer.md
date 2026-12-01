# Input Config and Input Buffer

## Purpose
Turn Enhanced Input actions into input tags, and hold ability inputs briefly so presses during recovery still fire.

## Owner / lives on
- `UNenInputConfig` (`UDataAsset`): maps `UInputAction*` to `FGameplayTag` input tags
- `UNenInputBufferComponent` on `ANenCharacter`, active on the owning client

## Depends on
Character and Attributes.

## Data
- Buffer entry: input tag, pressed or released, world timestamp (seconds)
- `BufferWindowFrames` (default 8), converted to seconds at 60 frames per second when checking expiry
- Currently held input tags (set)

## Public API
- `void BufferInput(FGameplayTag InputTag, bool bPressed)`
- Processing happens in the component's tick. Make the ASC's tick depend on this component's tick (a tick prerequisite) so buffered inputs are processed before abilities update each frame.

## Behavior
- The character binds every action in the input config. Started → `BufferInput(Tag, true)`. Completed → `BufferInput(Tag, false)`.
- Each tick, process entries oldest first:
  - **Press:** find the granted ability spec whose input tag matches. If the ability is already active, forward the press to it (the same way Lyra's ASC forwards input pressed events, so `WaitInputPress` works). Otherwise try to activate it. On success, remove the entry. On failure, keep it.
  - **Release:** forward to the active ability so `WaitInputRelease` works, then remove the entry. If the ability is not active yet but its press is still buffered, keep the release queued behind it.
  - Drop any entry older than `BufferWindowFrames`.
- Only the newest press per input tag is kept.
- Movement input does not go through the buffer.
- Move, look, jump, dash, slide and lock-on stay bound in the existing `AActionPlayerController`. Don't bind them again or add them to the input config. Jump and dash reach the buffer through `ANenCharacter`'s `DoJumpStart` / `DoJumpEnd` / `DoDash` overrides (spec 05), which call `BufferInput` directly.

## Acceptance criteria
- A press made during the last 8 frames of another ability's recovery activates on the first frame activation is allowed.
- A press older than 8 frames is dropped silently.
- A press then release in the same buffered window results in a tap (activate, then release forwarded).
- Holding then releasing a running ability's input fires its `WaitInputRelease`.
- Automation test covers expiry and ordering with fake timestamps.

## Editor work for me (log it)
Input actions, mapping context, and the `UNenInputConfig` asset.

## Out of scope
Directional input variants, motion inputs, network correction.
