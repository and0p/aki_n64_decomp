# WCW/nWo Revenge: action states

Part of the WCW/nWo Revenge notes (index: `README.md`). Written as differences from World Tour
(`../../worldtour/docs/`); anything not mentioned is not checked yet, not known to be the same.

Revenge has **146 action states** (`g_state_handlers`, `0x800E2FF0`) against World Tour's 120.
It kept World Tour's states in order and inserted new ones. The alignment below gives the
Revenge number of every World Tour state; the new ones were then traced from the code that
sets them and partly checked in the emulator.

## Alignment with World Tour

Matching each World Tour state handler with Revenge's by shared animations (through the 661
identical files) and constants, with the order kept, gives a consistent alignment: Revenge
kept World Tour's states in order and **inserted new ones**. Revenge number = World Tour number
plus:

| World Tour states | Revenge offset |
|-------------------|----------------|
| 0x01–0x07 | +0 |
| 0x08–0x23 (0x12, 0x19 unmatched) | +1 |
| 0x24–0x2C | +4 |
| 0x2D–0x2E | +5 |
| 0x31–0x51 (0x2F +7, 0x30 unmatched) | +7 |
| 0x52 | +9 |
| 0x53–0x58 | +12 |
| 0x59, 0x5D–0x6C, 0x6F–0x73 | +14 (0x6D +15) |
| 0x74–0x76 | +18 |

Unmatched or new Revenge states: 0x00, 0x08, 0x13, 0x1A, 0x25–0x27, 0x31, 0x34, 0x35, 0x37,
0x59, 0x5A, 0x5C–0x5E, 0x65, 0x66, 0x68–0x6A, 0x7B, 0x82–0x85, 0x89–0x91. Where several matches
were weak the exact boundary of an insertion may be off by one; 25 handlers with strong matches
are named in `games/revenge/symbols/states.toml` (e.g. turnbuckle 0x0A, whips 0x0B/0x0C, corner slump
0x14, hit reaction 0x28, recover 0x2B, dazed 0x2D, pick-up 0x32, carries 0x74/0x75, crowd
weapon 0x7D).

## New states traced from their setters (2026-11-01)

Every call to the five state setters was searched, with the values of variables passed to them
(`who.py`-style scan of the pseudocode, then reading each site). Flags in Revenge sit at +0x20
(hi) and +0x24 (lo); location bits are lo 0x40 ring, 0x80 apron, 0x100 floor (World Tour's
4 / 8 / 0x10 shifted by 4). Several new moves are gated by **wrestler header traits** (the
header word at `*(w + 0x364) + 0x3C`), like World Tour's ring-entry traits.

| State | Entered from | Condition | Reading |
|-------|--------------|-----------|---------|
| 0x1A | `state_19_ducking_runner` | a running opponent met in the duck's window | the runner hopping over the ducking wrestler, then running on |
| 0x25 | `input_b` | B, in the ring or on the floor, opponent with hi 0x2000 (not 0x4000000) within reach and in front (angle < 512) | **breaking up a pin or hold**: the target's hi 0x2000 is set by the pin, ground-hold, carry and rear-hold attacker states (0x38, 0x3E, 0x3C, 0x74, 0x72; the rear hold, 0x4000000, is not broken up this way), so this is B on a wrestler who is pinning or holding someone (move slots 185 / 186). Tagging is 0x7F–0x81 (`tag_try_partner`) |
| 0x27 (seen: Nash in the 8-man battle royal, AI strike mode 3) | `state_1E_strike_body` | the strike button is let go early while `strike_corner_slump_check` holds (both in the ring, opponent byte +0x37 bit 0, distance under 180) | the strike at an opponent slumped in the corner; the opponent goes to 0x28 (hit reaction) |
| 0x31 | `input_flip_opponent` (from `state_01_standing`) | pair 0x30 / 0x31 next to a downed opponent | **flip the opponent over** (the new C-Left), 0x31 the one flipped |
| 0x34 / 0x35 | `input_r` | R pressed in the ring next to an opponent with byte +0x37 bit 0 (closer than `0x800E76A8`) | **pulling an opponent slumped in the corner out of it**; 0x34 pulls, 0x35 is pulled. R next to a lying opponent instead starts the pick-up 0x32 / 0x33, otherwise R is the block 0x40 |
| 0x37 | `cover_try` | pair 0x36 / 0x37 on a downed opponent in reach | the one being covered by 0x36, then pinned (0x39) |
| 0x58 / 0x59, 0x5A / 0x5B, 0x5D / 0x5E | `strike_counter_check` (from the strike landing `0x800C3A78`) | the caught-strike record (+0x3A bits, World Tour's `state51_flags`): bits 0x7E00 (weapon) → 0x5A / 0x5B; bit 0x1 (moves 149 / 150, a kick) → 0x5D / 0x5E; bit 0x40 → 0x79 / 0x7A; otherwise 0x58 / 0x59 | **strike counters, now three kinds**, each with its own receiver state (World Tour had 0x51 / 0x52 only) |
| 0x5C | `dive_counter`, `strike_counter_check` | lo 0x8000000 (from behind) and `timed_press_check(w, 0, 0, 2)`, with sound 300 | **rolling out of the way of a dive** (`DiveDodge`; animation 3773 = World Tour 4537) |
| 0x65, 0x67, 0x69 | `input_apron_moves` | 0x65: both in the ring, the opponent down, a straight d-pad direction + A, trait 0x80000. On the apron: 0x67, A with the d-pad toward the floor, opponent on the floor, trait 0x100000; 0x69, A with the d-pad toward the ring, opponent in the ring, trait 0x2000000 and allowed to act | **trait-gated rope and apron moves** |
| 0x66 | `input_climb_turnbuckle` (`0x800DF5C4`, from `state_01_standing`) | A at the corner, opponent lying in the ring, trait 0x400000 | a trait-gated climb / springboard onto a downed opponent (it sits in the turnbuckle-climb input) |
| 0x68 | `run_inputs` | running on the apron (lo 0x80), A, trait 0x200000 | **trait-gated apron running attack** |
| 0x82, 0x85, 0x90 | `state_01_standing` (0x82, 0x90), `state_2C_lying_down` (0x85 instead of getting up) | 0x82, 0x85: lo 0x8000 in the ring; 0x90: a ringside ally or run-in (lo 0x3) that `illegal_check` turns away | **lo 0x8000 = lost a fall** (set by `match_record_fall`): a loser standing in the ring walks out through 0x82 (on the apron, 0x60), a downed one rolls to the nearest ring side in 0x85. 0x90 is an ally or run-in leaving the ring. Not the analog "stay down" trick as first guessed |
| 0x83 / 0x84 | `input_l` | L next to a dazed opponent | turning a dazed opponent around (first pass, below) |
| 0x89 | `input_run` (from stand / taunt) | C-down with a d-pad direction while standing, facing a wrestler (slot stored at +0x354) within 512 | **leap over a downed wrestler** ahead (`LeapOverDownedOpponent`, animation 3706); first read as a leapfrog over a runner, renamed 2026-12-20 because the one leapt over is down |
| 0x8A | `run_collide` | the run meets something (`run_target_downed` = 1) | a runner **jumping over a downed wrestler** in its path (`RunningLeapOverDownedOpponent`, animation 3707) |
| 0x8B / 0x8C | `grapple_start_pair` (grapple start, from `state_3D_grapple_attempt_body` via `grapple_attempt_resolve`) | grapple_flags 0x20 (a running attempt) and none of 0x40384 (neither wrestler on the apron, no grab, no lock-up struggle, no slumped opponent) | **the running grapple** (moves 0x58 / 0x59); the standing one is 0x45 / 0x46 |
| 0x8D | `run_step` | whipped or running on the floor into the open side of the barrier, at the entrance aisle: `0x8007FC10` 2 with x within 114, or 0 with x within 44 | **run off to grab a weapon**: 30 frames of the run animation away from the ring; an A/B/L/R press wins `chance_roll` kind 3, and then `weapon_pick_type` (`0x800E1920`) hands a weapon and the wrestler runs back (state 0x03) |
| 0x8F | `run_in_check` / `run_in_try` from `match_tick` | for wrestlers standing (1) or down (0x2C) with lo 0x10, with `chance_check` | **a new wrestler coming in**: the run-in (match type 0x100 with interference) and the next battle-royal entrant (match type 0x400) both enter through 0x8F; in the battle royal the eliminated wrestler's slot switches to the entrant (+0x48 -> roster +0x02) during it (`matches.md`) |
| 0x13 | `run_step` | whipped on the floor into the ring side within 55 of an outer ring corner (four points at `0x800E37B0`) | `RunKnockoutFall`: the runner hits the corner (animation 4199, generic move 10) |
| 0x08 | `run_inputs` | running + B while holding a weapon (hi 0x10000) | **running weapon attack** (generic move 41 / 42 and animation 4141 / 4137 by hi 0x20000); without a weapon it is the plain running attack 0x07 |
| 0x8E | not set by code found so far | | uses the same get-up animations as 0x85 (3869–3874, turning ±1024): a roll along the ground before getting up (`SideRollGetUp`), ending in 0x43 |
| 0x91 | not set by the match code | | zeroes the facing and plays one of five poses chosen by the d-pad (6223, or 4932 / 4933 / 4191 / 4192), then stands: most likely a leftover test |
| 0x00 | | | the zero state a slot starts in |

## New states (first pass, 2026-11-01)

The state setters are `wrestler_set_state` (0x800A6BE0), `_now` (0x800A6C48, RERUN is
0x10000000 at +0x24), `_free` (0x800A6CDC), `_free_now` (0x800A6D80) and `wrestler_pair_set_state_move`
(0x800A6E44). From who sets them and the animations they play (759 Revenge animation files
are byte-identical to World Tour ones; table in the scratch `anim_r2w.json`, worth making a
tool):

- **0x83 / 0x84, turning a dazed opponent around**: L next to a dazed opponent (0x2D),
  animation = World Tour 3091 / 3087. World Tour did this with C-up inside the dazed state.
- **0x8D**: running down the entrance aisle to fetch a weapon (table above); plays the plain run
  (World Tour 2924) for 30 frames, an A/B/L/R press with `chance_roll` kind 3 sets a success bit,
  then runs back.
- **0x13**: from a whip on the floor into the ring side near a steps corner (elsewhere along the
  side, 0x11); generic move 10 and its hit on the runner himself, with the opponent as attacker.
- The others (0x00, 0x08, 0x1A, 0x25, 0x27, 0x31, 0x34, 0x35, 0x37, 0x59–0x5E, 0x65,
  0x68–0x6A, 0x82, 0x85, 0x89–0x91) play animations with no World Tour twin; naming them needs
  RAM (watching which state a known action enters).

Tried in the emulator (`akiemu --game revenge`, 2026-11-01): 6,000 frames of random P1 input
against the CPU reached only states World Tour also has (0x01–0x07, 0x0B, 0x0C, 0x14, 0x1E,
0x1F, 0x28, 0x2B, 0x2C, 0x2E, 0x2F, 0x3A, 0x3B, 0x40–0x46, 0x49, 0x4A, 0x5F). Forcing each new
state onto a standing wrestler shows its first animation (e.g. 0x08 4141, 0x13 4199, 0x1A 3697,
0x25 7289, 0x27 4376 with the opponent into 0x28, 0x59 4391, 0x5C–0x5E 3773–3775, 0x89 3706,
0x8A 3707) but most wait for a partner or context and stay in step 1. 0x8D did not
start from the middle of the ring (it needs the open barrier side on the floor). Identifying these is
best done by playing in the emulator window and marking (F4) when a Revenge-only move happens.

## CPU vs CPU run (2026-11-01)

`_local/libretro/states/rv_cpu_cpu.state`: the 1P vs CPU save with P1's flags lo |= **0x4, the
CPU bit in Revenge** (World Tour 0x1); both wrestlers then run on AI. 16,000 frames (about 9
minutes) of Hogan vs Hogan logged every second frame:

- States seen: 0x01, 03, 04, 06, 07, 0B, 0C, 0F, 10, 14, 1B, 1E, 1F, 20, 21, 28, 2A–2F, 32, 33,
  3A–46, 49, 4A, 4F, 50, 53, 54, 5F, 61, 62. The common transitions fit the alignment (stand →
  grapple attempt 0x44 → grapple 0x45 / 0x46 → move 0x49 / 0x4A → down 0x2C → get up 0x43;
  strike 0x1E → hit 0x28 → recover 0x2B; whips 0x0B / 0x0C; pick-up 0x32 / 0x33; ground holds
  0x3A–0x3D; block 0x40 / 0x41; chain move 0x53 / 0x54; evade 0x5F; ropes 0x61 / 0x62). Moves in
  0x49 / 0x4A came from slots 0–13, 61–63, 125, 147–150, 159, 165, 172, 181, as in moves.md.
- None of the new states appeared: they need tag partners, weapons, the apron or trait holders.
- **0x2F** follows the stand and the run and leads to 0x2E or 0x62: it is the knock-back
  (`KnockedBack`).
- AI modes seen: 0–3, 6–14, 16–19, 21, 25–28, 30, 31, 33, 35, 37–39, 43; 27 (circling) is most of
  the time. None of the new modes 46–61 ran in singles.

## The state setters

`wrestler_set_state` (`0x800A6BE0`), `wrestler_set_state_now` (`0x800A6C48`, RERUN is
0x10000000 at +0x24), `wrestler_set_state_free` (`0x800A6CDC`, also unlinks),
`wrestler_set_state_free_now` (`0x800A6D80`) and `wrestler_pair_set_state_move` (`0x800A6E44`). Names of the
handlers and their bodies: `games/revenge/symbols/states.toml` (matched one by one) and
`states_aligned.toml` (from the alignment).
