# The engine the five games share

The five games are one engine at five points in its life. This page describes what they have in
common, so that each game's own notes only have to say what differs. Terms in **bold** are defined in
[`glossary.md`](glossary.md).

Most of the detail here was read from No Mercy and World Tour, the two games with full system notes.
For the other three it is checked only as far as the table below and each game's own pages say. A
statement that names a function or a number names the game it was read in.

## The games side by side

In release order:

| | World Tour (1997) | Revenge (1998) | WrestleMania 2000 (1999) | VPW2 (2000) | No Mercy (2000) |
|---|---|---|---|---|---|
| Match overlay | ovl_b | ovl_b | ovl_d | ovl_d | ovl_e |
| Overlays | 2, sharing one address | 2, sharing one address | 4, in two slots | 4, in two slots | 5, in two slots |
| States | 120 | 146 | 189 | 179 | 211 |
| AI modes | 48 | 62 | 125 | 136 | 145 |
| Wrestler record | 928 bytes | 944 bytes | 1172 bytes | 788 bytes | 856 bytes |
| AI block | 84 bytes | 96 bytes | 108 bytes | not recorded | 176 bytes |
| A state handler reads | globals | globals | globals | a context argument | a context argument |
| Archive files | 5,498 | 7,657 | not recorded | 13,090 | 19,458 |
| Decompiled by difference from | Revenge | No Mercy | No Mercy | No Mercy | (the reference tree) |
| Notes written as differences from | (the first notes) | World Tour | No Mercy | No Mercy | Revenge and World Tour |

- World Tour and Revenge are one generation: Revenge kept World Tour's states in order and inserted
  new ones ([Revenge's `states.md`](../games/revenge/docs/states.md)).
- WrestleMania 2000, VPW2 and No Mercy are the second generation. The wrestler record was laid out
  anew, so field offsets and flag bits do not carry over from the first generation, and they differ
  among these three as well. A mask or an offset is always read from the game's own code.
- World Tour's gameplay code (the match overlay from `0x8009DE70` on) was compiled without optimisation and
  Revenge's with it, so their machine code does not line up instruction by instruction even where the
  source was the same.

The per-game facts (ROM hash, overlay addresses, table addresses) are in each game's `README.md`.

## Where the code lives

- **Main segment.** Loaded at `0x80000400` in every game. It holds the engine: boot, the scene and
  graphics front ends, audio, the file loader, pads, models and animation, arenas.
- **Overlays.** Code loaded on demand over a shared address range, so one address names a different
  function in each overlay. The **match overlay** is the one that holds the match: it was identified
  in every game as the overlay containing `rng_match`, and it holds the state and AI mode tables.
- **Asset archive.** Nearly all data is one numbered file archive with an offset table and optional
  LZSS compression ([`file_formats/asset_archive.md`](file_formats/asset_archive.md)). Files are named
  by number only, and the numbers differ between games: an animation that is byte for byte the same
  in two games has a different number in each.

The decompilation covers the match overlay and the main-segment code the match depends on. Everything
a platform would supply (drawing, sound, the HUD, reading the ROM) is behind **host calls**.

## One frame

Read in World Tour ([`frame_loop.md`](../games/worldtour/docs/frame_loop.md)) and No Mercy
([`frame_loop.md`](../games/nomercy/docs/frame_loop.md)):

1. `pads_read` reads the controllers.
2. `match_tick` runs the match logic once.
3. The frame is drawn.

The logic runs at 30 frames a second, one `match_tick` per pass of the loop. Nothing counts elapsed
time, so a slow frame makes the match run slower in real time and never skips logic. Every timer in
the notes is in these game frames.

`match_tick` is a small phase machine: set-up, a short wait, play, and the phases after the deciding
fall. In play, No Mercy's order each frame is: run-in rolls, every wrestler's update, the pin count,
the clock, the count-out, then the check of each fall cause in a fixed order.

## Wrestlers and states

- There are four wrestler **slots**. Each has a **wrestler record** (`g_wrestlers`), a fixed-size
  struct whose layout is in the game's `symbols/types.h`.
- Each wrestler is in exactly one **state**, a number that indexes the state handler table
  (`g_state_handlers`). The handler runs once a frame for that wrestler. Several numbers can share
  one handler.
- A state counts its own **steps** in the record. Most steps end when the current animation runs
  out.
- Code changes state through a small family of **setters** (`wrestler_set_state` and its variants),
  which save the previous state and clear the per-state counters and flags. One variant makes the new
  state run again in the same frame.
- Moves that involve two wrestlers put both into **paired states**, an attacker state and a defender
  state set together, with each record pointing at the other.
- After a move, a wrestler is sent on by the pose its animation ended in (the **end pose**): standing,
  getting up, lying, off balance and so on. In No Mercy this goes through a one-frame **settle** state
  (0x30).
- The update order rotates: `wrestlers_update_all` starts one slot later each frame, so no slot
  always acts first. Paired states read each other's records, so a frame-exact port has to keep this
  order. The decompiled code shows the rotating start slot in World Tour, Revenge, WrestleMania 2000,
  VPW2 and No Mercy.

How a handler reaches its wrestler differs. In World Tour, Revenge and WrestleMania 2000 the update
fills "current wrestler" globals and the handler takes no argument. In VPW2 and No Mercy it fills a
**context** and passes it to the handler. Either way the handler sees the same things: its own record,
its opponent's, its partner's, and its input for this frame.

The names of the states, and which state of one game is which state of another, are in each game's
`states_and_modes.md` and in the [concordance](concordance/CONCORDANCE.md).

## Input

- The game tests actions, not physical buttons: `input_remap` applies the button configuration first,
  and every button test in the match code is a test of an action bit.
- The d-pad moves the wrestler in eight fixed directions. The control stick is not used for walking;
  pushing it past a threshold is the taunt input.
- **The CPU plays the pad.** The AI writes held and pressed buttons into its own block and the update
  copies them into the slot's input, so a CPU wrestler goes through exactly the same input checks as
  a player.
- Strength comes from timing: a tap of A or B is the weak grapple or strike, a hold the strong one
  (No Mercy keeps a 20-entry input history per slot to tell them apart).

## Moves and animation

- Each wrestler has a **move set**: a table of **move records**, loaded per slot at match start, one
  per input slot or situation. A record carries the damage, the spirit each side gains, the body
  regions involved and flags. No Mercy's records are 36 bytes and there are 548 per wrestler.
- A move names its animations for both sides. In No Mercy the move holds a code that a table turns
  into the animation's file number.
- The **animation player** in the record plays one animation and counts the frames left. Positions
  can change inside the posing: when a new animation starts, the model's root is kept where it was.
- Animations carry **frame events** (sounds, hand shapes, rope shakes) and, in No Mercy, a
  per-animation record with the active window and the end pose
  ([`file_formats/animations.md`](file_formats/animations.md)).
- In No Mercy a strike applies its damage when it lands, and a grapple move usually applies it when
  its animation ends.

## Health, spirit and the odds

Read in No Mercy ([`damage_and_spirit.md`](../games/nomercy/docs/damage_and_spirit.md)); World Tour's
equivalents are [`body_parts.md`](../games/worldtour/docs/body_parts.md) and the chance tables in its
[`frame_loop.md`](../games/worldtour/docs/frame_loop.md).

- **Health** falls with damage. So does the most it can recover to, so a beaten wrestler cannot regain
  as much.
- **Body regions** each have a condition that hits lower. The condition feeds back into damage and,
  for the legs, walking speed.
- **Spirit** is the meter on screen (the attitude meter in the WWF games), 0 to 100. It moves with
  every exchange, and at 100 the wrestler is **SPECIAL** for a fixed time, during which a taunt
  unlocks the finisher.
- Nearly every uncertain outcome (reversals, getting up, bleeding, a TKO) is one function,
  `chance_roll`, which turns a stat into a chance out of 1000 by a table chosen by a kind number, then
  rolls it.
- Randomness has two generators. `rng_match` is a linear congruential generator; its multiplier is
  what identified the match overlay in every game. `rng_main` is called by the idle thread in a busy
  loop (read in World Tour and No Mercy), so its sequence depends on spare CPU time, and a port cannot
  reproduce the original's particular rolls from the inputs alone. A port that leaves the idle call out
  gets rolls that follow from the generator's starting value and the inputs; the README says how to
  compare it with the original.

## How a match ends

Read in No Mercy ([`match_rules.md`](../games/nomercy/docs/match_rules.md)); World Tour's equivalent is
[`match_end.md`](../games/worldtour/docs/match_end.md).

- In No Mercy each way of losing sets a bit in the loser's record (pin, submission, TKO, and the
  match-type causes). `match_end` turns the first cause found into a result: a recorded fall, a tag partner
  taking over, or the end of the match.
- The match type and rules are words set by the menus before the match starts; the match code only
  reads them.
- The referee's count, the clock and the count-out each tick once a frame from `match_tick`.

## The CPU opponent

- Each slot has an **AI block**. The CPU is in one **AI mode** at a time, a number that indexes the
  mode table (`g_ai_modes`) the way a state indexes the state table.
- Mode 0 chooses the next mode. In No Mercy the choice goes by where both wrestlers are and what
  each is doing (the **situation**), through weighted tables that are data, not code.
- The CPU reads health, spirit and distances through a blur that shrinks as the difficulty level
  rises.
- Per-wrestler personality values in the attribute record shift the choices.

## Reading on

- A game's own notes: `games/<game>/docs/README.md` has the same list of topics in every game, with
  the page that covers each.
- How the decompiled code is written: [`methodology/decomp_conventions.md`](methodology/decomp_conventions.md).
- The data formats: [`file_formats/`](file_formats/).
- The same function, state or global across the games: [`concordance/CONCORDANCE.md`](concordance/CONCORDANCE.md).
