# Architecture

How the character, input and ability systems fit together. Each box has a spec in `Docs/Systems/`.

## Flow

```mermaid
flowchart LR
    subgraph INPUT["Input"]
        PI["Player Input"]
        PC["PlayerController<br/>Enhanced Input"]
        BUF["Input Buffer<br/>tags + timestamps<br/>retries every update"]
    end

    PI --> PC
    PC -- "Ability input tags" --> BUF
    PC -- "Move input" --> CMC

    subgraph CHAR["ANenCharacter : AActionCharacter (owner / wiring)"]
        ASC["AbilitySystemComponent<br/>owned tags<br/>granted abilities<br/>active effects"]
        ATTR["Attribute Set<br/>HP, Energy, MaxEnergy<br/>Output, MaxOutput, EnergyRegen"]
        GA["Gameplay Ability<br/>instanced per actor<br/>local predicted"]
        FAI["FNenActionInstance<br/>phase + frame counter<br/>charge amount"]
        CMC["UActionCharacterMovementComponent<br/>momentum, jump, dash, slide, dive<br/>tag-based input lock"]
        ANIM["AnimBlueprint<br/>anim states, blending"]
        MON["Montage<br/>AnimNotifyStates:<br/>active / cancel windows"]
        HB["Per-limb Hitboxes"]
    end

    BUF -- "TryActivateAbility" --> ASC
    ASC --- ATTR
    ASC -- "activates" --> GA
    GA --- FAI
    DATA[("AbilityData<br/>ability class, tags<br/>frame data, costs<br/>effects, cue tags")] --> GA

    GA -- "PlayMontageAndWait" --> MON
    MON --> ANIM
    MON -- "AnimNotify → Gameplay Event" --> GA
    GA -- "Root motion tasks / launch" --> CMC

    CMC -. "reads velocity, mode" .-> ANIM
    ASC -. "reads tags via<br/>tag property map" .-> ANIM

    HB -- "Overlap → Event.Hit<br/>target + limb" --> GA

    subgraph TARGET["Target Character"]
        TASC["Target ASC"]
        EXEC["Execution Calc<br/>damage formula<br/>elements, resistances"]
        TATTR["Target Attribute Set<br/>HP, Energy"]
        TTAGS["Status tags<br/>e.g. Status.Shocked"]
    end

    GA -- "Damage GE<br/>SetByCaller: charge × Output" --> TASC
    TASC --> EXEC
    ATTR -. "attacker attributes" .-> EXEC
    EXEC --> TATTR
    TASC --> TTAGS

    CUES["Gameplay Cues<br/>Niagara, SFX, camera shake"]
    ASC -- "cue tags" --> CUES
    TASC -- "cue tags" --> CUES

```

Solid arrows push or trigger. Dotted arrows are reads.

## Layer rules

- **Character** (`ANenCharacter`, a subclass of the existing `AActionCharacter`) owns components and wires them together. It holds almost no gameplay logic.
- **Movement execution** stays in the existing `AActionCharacter` and `UActionCharacterMovementComponent`. Abilities decide *when* to jump, dash or move; that code decides *how*. Abilities call into it instead of reimplementing movement.
- **ASC** (AbilitySystemComponent) is the single source of truth for tags, attributes, granted abilities and active effects. Other systems ask the ASC; they do not cache state.
- **Abilities** own combat behavior & movement abilities. Each instanced ability holds one `FNenActionInstance` for its frame data while active.
- **Data assets** (`UNenAbilityData`) describe abilities. Code reads them; code never hardcodes tuning.
- **AnimBlueprint** only reads state (CMC + ASC tags). It never changes gameplay state. Abilities push montages; montage notifies send Gameplay Events back to abilities.
- **Hitboxes** detect overlaps and report them as Gameplay Events. They never apply damage themselves.
- **Damage** always goes through a Gameplay Effect and the damage Execution Calculation, writing to the `IncomingDamage` meta attribute.
- **Cosmetics** go through Gameplay Cues only.
- **Combat timing** is counted in frames at 60 per second, measured from elapsed time inside the base ability, stepping through every frame crossed since the last update. All frame reads go through one function (`GetCombatFrame()`) so a fixed-step clock can replace it later if rollback is ever needed.

## Where things live

| Thing | Lives in |
| --- | --- |
| HP, Energy, Output | `UNenAttributeSet` on the ASC |
| Current state (stunned, charging, hands busy) | Gameplay Tags on the ASC |
| Phase and frame counter of a running move | `FNenActionInstance` inside the running ability |
| Move tuning (frames, costs, damage) | `UNenAbilityData` assets |
| Buffered inputs | `UNenInputBufferComponent` on the character |
| Which abilities a character has | `UNenLoadout` data asset, granted on spawn |

## Not in scope yet

Ability builder UI, node graph, world tag simulation (air grid), domains, networking corrections beyond GAS prediction, rollback.