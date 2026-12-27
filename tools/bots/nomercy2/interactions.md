# No Mercy exhibition interaction manifest (step 1)

Draft for planning the P1-vs-P2 exhibition tree. This is the interaction inventory; no cases or
hubs have been changed yet.

## Scope used for this draft

- **Mode:** default Rules singles match, P1 and P2 both human. No CPU slot, no CPU unlock, no AI
  behavior in the interaction itself.
- **Typical singles environment:** ring, ropes, apron, floor, ring steps, announce tables,
  barricades, ramp and weapons in the normal arena. The ramp is part of the floor; its height comes
  from `arena_ramp_height` and the same floor interaction rules apply.
- **Special-match branches excluded:** cage (its cases are listed in `setup_tree_v2.md`), ladder, backstage (its cases are listed in `setup_tree_v2.md`), Rumble, tag/multi-man, run-ins,
  guest referee, menus, story and create-a-wrestler.
- **Match-rule outcomes excluded from the interaction rows:** count-out, DQ, TKO and the final bell (their cases are listed in `setup_tree_v2.md`).
  Rope breaks and pin counts are included where they are the result of an interaction.
- **Granularity:** interaction classes, with directional inputs expanded (see "Directional input
  expansion"). Setup states are fairly granular; the tree should add a setup node only when it is
  useful for multiple interactions. This is not a per-wrestler, per-move sweep.
- **Wrestler pair/movesets:** not an organizing unit for this exhibition. The same directional
  input/context is tested with the available move; wrestler-specific unique moves and traits
  (tall/agile/size differences) can be added later in a separate trait match.
- **Setup, pokes and RNG:** straightforward setup pokes are allowed. Prefer controlling the game's
  RNG state (or timing an input one frame later) over poking gameplay values; see "Setup, pokes and
  RNG".

P1 is the actor unless a row says P2. P2 is idle unless its input is needed for an escape, reversal,
counter or other opponent action. "Poke" below means the setup may write RAM so the state is stable;
those hubs would be tagged `poked`. Strike direction is not identity-sensitive: the weak/strong
strike code only checks whether a d-pad direction is held (move +1 / move 188), not which direction.

## Setup vocabulary

These are the starting configurations needed by the rows. The names are candidates for the new
tree's setup nodes, not final segment names. Names with two places are P1 first, P2 second
(`apron-floor` means P1 on the apron and P2 on the floor).

| Name | State | Poke needed? |
|---|---|---|
| `ring-neutral` | Both standing mid-ring, out of reach | no |
| `ring-grapple` | Both standing mid-ring, in reach | no |
| `ring-behind` | P1 behind a dazed P2, P2's back to P1 | yes |
| `ring-ropes` | P2 at the ropes, P1 in reach (current old hub; no direct row yet) | no |
| `ring-dazed` | P2 dazed on its feet (state 0x32), P1 in reach | yes |
| `ring-corner` | P2 slumped in a corner, P1 in reach | yes |
| `ring-hang` | P2 held upside down in the corner, P1 in reach | yes |
| `ring-down` | P2 lying, P1 in reach | yes (hold the down timer) |
| `ring-getup-p1` | P1 down/getting up | no, or a held-down timer |
| `ring-run-p1` | P1 running at P2 | no |
| `ring-run-p2` | P2 running at P1 | no |
| `ring-perch` | P1 perched on the top turnbuckle, P2 down | yes for P2's down timer |
| `ring-dive` | P1 in a dive flight at P2 | derived; not stable as a hub |
| `ring-dive-p2` | P2 in a dive flight at P1 | derived; not stable as a hub |
| `lockup-front-weak` | Front lock-up, weak, grapple_flags strong clear | no |
| `lockup-front-strong` | Front lock-up, strong | no |
| `lockup-rear` | Rear lock-up | no |
| `lockup-corner` | P2 slumped, P1 in a corner lock-up | no/yes (slump timer) |
| `apron-both` | Both on the right-hand apron | no |
| `ring-apron` | P1 in the ring, P2 on the apron | no |
| `apron-ring` | P1 on the apron, P2 in the ring | no |
| `ring-floor` | P1 in the ring, P2 on the floor | no |
| `apron-floor` | P1 on the apron, P2 on the floor | no |
| `floor-apron` | P1 on the floor, P2 on the apron | no |
| `floor-ring` | P1 on the floor, P2 in the ring | no |
| `apron` | P1 on the apron, P2 anywhere else | no |
| `floor` | P1 on the floor, P2 anywhere else | no |
| `floor-both` | Both on the floor | no |
| `floor-barricade` | Both on the floor by the barricade | no |
| `floor-ramp` | Both on the entrance ramp (still floor) | no |
| `steps` | P1 at the ring steps (floor) | no |
| `table-near` | Both on the floor just short of the announce table | no |
| `table-top` | P1 on the table, P2 on the floor (or the reverse) | no |
| `weapon-p1` | P1 holding a crowd weapon | no for the grab; yes if a specific weapon type is needed |
| `weapon-p2` | P2 holding a crowd weapon | no for the grab; yes if a specific weapon type is needed |
| `special-p1` | P1's spirit full / SPECIAL ready | yes |
| `low-health-p2` | P2's health set to a low band | yes |

`cpu` is deliberately absent: a P1-vs-P2 exhibition must not use the CPU toggle, CPU unlock or CPU
behavior.

### Setup, pokes and RNG

The Poke column records the easiest known setup. The agreed policy for this exhibition is:

- Straightforward state pokes are allowed, and saved setup/segment nodes that use them are tagged
  `poked`.
- When a random result matters, prefer controlling or timing the RNG over poking gameplay values.
  `chance_check` / `chance_roll` draw through `rand_pool_next`, which uses the main RNG to select a
  32-entry pool and the match RNG to refill it. The relevant game addresses are:
  `g_rng_match_state` 0x80159350, `g_rng_match_inc` 0x80159354,
  `g_rand_pool` 0x80159358 (32 s16), and `g_rng_main_state` 0x80053780.
- Waiting one more frame before pressing is a valid RNG manipulator. Poke RNG state rather than
  health/spirit/position whenever that gives the same deterministic setup.
- Gameplay-value pokes remain for setups with no simple RNG path, such as `special-p1` and
  `low-health-p2`.

RNG-dependent rows include strike reactions, lock-up reversals, the whip reversal, pickup
reversals, dive/landing results, object types and the run-into-wall 50/50.

## Standing strikes and reactions

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `strike.weak` | ring-grapple | B tap, optionally with a d-pad direction | idle | State 0x22; weak strike move 172 close / 174 far, +1 with a direction; hit test at step 2 | `nm_strike.cpp state_22_strike`; reaction is RNG-selected |
| `strike.strong` | ring-grapple | B hold; A+B held after the strike state starts for the lunge | idle | State 0x23 (or 0x27 with a weapon); moves 186 / 188 / 190 by direction and hold kind | `nm_strike.cpp state_22/state_23` |
| `strike.behind` | ring-behind | B tap at P2's back | idle | The ordinary weak strike: state 0x22, move 172 close / 174 far; the hit is marked from behind (P2 pose_flags 0x02, hit_flags 0x2000000) | `state_22_strike`, `relative_facing`. There is no behind-strike state. Seen 2026-12-20 from the Rear hub: 0x22, move 172. |
| `strike.oncoming-runner` | P2 running at P1 (whipped and coming back, or a self-run), facings 1537+ apart | B tap | P2 running | State 0x24, move 205 | `state_22_strike` (P2 action_flags 0x20 Running), `state_24`. This row was `strike.behind` before; 0x20 is the running bit, not a facing. |
| `strike.corner-slump` | ring-corner | B at a slumped P2 | idle | State 0x2B, moves 176 / 177 | `state_22_strike` |
| `strike.hang` | ring-hang | B at the upside-down P2 | idle | State 0x2C, moves 178 / 179 | `state_22_strike` |
| `strike.down` | ring-down | B within reach and facing P2 | idle | Bare-handed ground attack 0x61 / P2 HitWhileDown 0x63, returning to 0x31 | `input_b` (the B handler; `input_cup_opponent` until 2026-12-20) sets 0x61, or 0x28 holding a weapon: the code's `40 : 97` is decimal. `state_28_weapon_ground_attack` runs both; own move 209 / 210 at P2 flat face up / down, 213 sitting, 214 on all fours; `nm_down.cpp` state 0x63. C-left on a downed P2 is the separate 0x36/0x37 flip below; 0x97 / 0x40 (hex) are the dazed spin and upside-down yank. |
| `strike.apron` | apron-both / apron-ring / apron-floor | B on the apron | idle | State 0x1F into the ring, 0x20 down to the floor, 0x21 along the apron | `apron_strike_start`; chosen by d-pad and P2's location |
| `strike.raised-to-floor` | table-top | B on the table at a P2 on the floor | idle | State 0xBF | `state_22_strike` (raised place check) |
| `strike.getup` | ring-getup-p1 | B held through the get-up finish | idle | State 0x25, move 217 | `get_up_finish` / `nm_down.cpp` |

## Blocking, evades and counters

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `block.hold` | ring-grapple | R held | idle | State 0x4C; a strike that lands puts the blocker in 0x4D | `input_r` / state_4C |
| `evade.stand` | ring-grapple | L | idle | State 0x6B (or apron dodge 0x09 on the apron) | `input_l` |
| `counter.timed-r` | ring-grapple | a strike lands | P2 starts R block less than 3 frames before the hit | Normal counter pair 0x64/0x65; P2's counter move mirrors the strike | `strike_counter_check`; outcome RNG |
| `counter.kick-catch` | ring-grapple | Move 174/175 kick | P2 timed R | 0x69/0x6A kick catch; P2 A/B follows up 183/184; P1 can break out with the matching single button, and a holder timeout also reverses | `state_69_catch_holder`, `state_6A_catch_held` |
| `counter.weapon` | weapon-p1 | Weapon swing | P2 timed R | 0x66/0x67 weapon counter | `strike_counter_check` |
| `counter.grab` | ring-grapple | A grab move 73/219 | P2 timed R | 0x86/0x87 counter-grab | `strike_counter_check` |
| `counter.behind` | ring-behind | Strike from behind | P2 R at the right time | 0x68 dodge; 0x90 when the strike is unblockable | `strike_counter_check` |
| `evade.deflect-grapple` | ring-grapple | A grapple attempt | P2 L in the 5-frame evade window | 0x6C/0x6D, P1 off balance | `grapple_attempt_resolve` |
| `evade.runner` | P2 **whipped** and running (action_flags 0x20 and run_flags 0x20), both in the ring, P2's facing within 113 of the line between them | L | P2 running | 0x1D `DuckingRunner`, only for a P1 with trait bits 0x700000 (attrs +0x34) | `input_l`. A P2 running by itself (ring-run-p2) does not qualify: L gives the evade 0x6B. |
| `evade.dazed` | ring-dazed | L within 85 of a dazed P2 | idle | 0x97/0x98 SpinDazedOpponentAttacker/Defender | `input_l`; state 0x32 is Dazed (not a rope-lean state) |
| `pull.corner` | ring-corner | R at the slumped P2 | idle | Corner pull-out 0x3A/0x3B | `input_r` |
| `pull.corner-set` | ring-corner | L at the slumped P2 | idle | 0x3C/0x3D, setting P2 on the top turnbuckle | `input_l` |
| `yank.down` | ring-hang | L or R at the upside-down P2 | idle | 0x40/0x41, yank down | `input_l` / `input_r` |
| `run.blocked` | ring-run-p1 + P2 blocking | run into the block | R held | Runner 0x05, blocker 0x4D step 2 | `run_collide` |

## Grapples, lock-ups and whips

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `grapple.attempt.front-weak` | ring-grapple | A tap | idle | Grapple attempt 0x50 -> lock-up 0x51/0x52, grapple_flags 0x800; whiff goes through 0x30 | `state_50_grapple_attempt`, `grapple_start_pair` |
| `grapple.attempt.front-strong` | ring-grapple | A hold | idle | Strong front lock-up, grapple_flags strong 0x04 | `state_50_grapple_attempt`, `input_press_kind` |
| `grapple.attempt.rear` | ring-behind | A from behind | idle | Rear lock-up, grapple_flags 0x80 | `grapple_start_pair`; P2 back check |
| `grapple.attempt.running` | ring-run-p1 | A near the target | idle | Running grapple 0xA0/0xA1, grapple_flags 0x40 | `run_inputs`, `grapple_start_pair` |
| `grapple.attempt.ground` | ring-down | A at the downed P2 | idle | 0x46/0x47 ground grapple with one of eight moves by position (head / legs, face up / down, flat or sitting / on all fours), then what that move's record says: the hold 0x48/0x49 or the pin pair 0x4A/0x4B | `ground_grapple_start`, `move_chain_check`; see `ground.grapple` |
| `grapple.floor-to-apron` | floor-apron | A from the floor at an apron P2 | idle | Pair 0x9C/0x9D, grapple_flags 0x20000 | `grapple_start_pair` |
| `grapple.floor-to-ring` | floor-ring | A from the floor at a ring/raised P2 | idle | Pair 0x86/0x87, grapple_flags 0x40000 | `grapple_start_pair` |
| `grapple.apron-pair` | apron-both / apron-ring / ring-apron | A on the apron / across the ropes | idle | Apron pairs 0x7F/0x80 or the across-the-ropes lock-up grapple_flags 0x200/0x600 | `grapple_start_pair`, `lockup_input` |
| `grapple.catch-flyer` | ring-dive-p2 | A at an airborne P2 | P2 diving | 0x88/0x89 catch; move 141/142 | `grapple_attempt_resolve` |
| `lockup.front.weak` | lockup-front-weak | A or B plus d-pad | idle | Front table 0x801469D0: weak A 1/2/3/4, weak B 5/10/15/20 by direction | `lockup_input`; direction = none/left-right/up/down |
| `lockup.front.strong` | lockup-front-strong | A or B plus d-pad | idle | Front table: strong A 25/30/35/40, strong B 45/50/55/60 | `lockup_input` |
| `lockup.rear` | lockup-rear | A or B (direction ignored) | idle | Rear table 0x801469F0, moves 73-80 | `lockup_input` |
| `lockup.corner` | lockup-corner | A/B (finisher when strong + finisher mode); L | idle | Corner table 0x80146A00 (108/113/118/123 front, 130/132/134/136 rear; 108/113 chain into holds 305/307); L flips into the corner hang 0x3E/0x3F; finisher 128/138 when ready | `lockup_input` |
| `lockup.finisher` | strong lockup + finisher ready | A+B | idle | Move 70 (front) or 81 (rear) | `lockup_input`; grapple_flags 0x400000 |
| `lockup.switch` | lockup-front-weak/strong | L | idle | Step 10: switches front <-> rear | `lockup_input` |
| `lockup.whip` | lockup-front-weak/strong | C-down | idle | Irish whip 0x0B/0x0C; a place move can turn it into a drag 0xD0/0xD1 | `lockup_input`, `whip_direction` |
| `lockup.place` | lockup-front near a feature | C-up or C-down as applicable | idle | Shove 0x0D/0x0E, or put onto a table/steps 0x0F/0x10 | `lockup_input`, `lockup_place_move` |
| `lockup.rear-lift-carry` | lockup-rear | C-down or C-up from behind | idle | Rear lift 0x7F/0x80 or carry 0x81/0x82 | `lockup_input` |
| `lockup.across-ropes` | apron-ring / across ropes | A/B, C-down, or finisher | idle | Apron moves 145/146 or 149/150; C-down gives the rope-push pair 0x11/0x12 or 0x13/0x14; finisher 147/151 | `lockup_input` |
| `lockup.defender-reversal` | any lock-up | the move being countered | P2 A/B/L/R while locked | One reversal try; success turns the move into its reversal (front own reversal, rear 162/85/84, apron 148/152) | `grapple_defender_input`, `grapple_reversal_start`; RNG |
| `lockup.release` | any lock-up | R alone | idle | Timer set to 0, release animation | `grapple_timer` |
| `whip.runner` | lockup-front | C-down with a direction | idle | Runner state 0x0C, run_flags 0x20; then ordinary run 0x03; corner/whip handling | `state_0C_irish_whip_runner` |
| `whip.reversal` | lockup-front | C-down, then P1 in the runner's response window | P2 A/B/L/R as the whipped runner between 75.3 and 175.3 units from the side | Whip reversal run_flags 0x800 (A) or 0x400 (another button); at the corner 0x1A (A) or 0x19 (B/L/R); RNG chance | `whip_run_inputs`; trait-dependent |

The lock-up move tables determine a move number, not a different interaction rule. The move's own
record flags decide whether it chains, goes to a follow-up, pins, holds, breaks a table or can be
reversed.

### Directional lock-up inputs

The `lockup.front.*`, `lockup.rear` and `lockup.corner` rows above are class summaries. These are
the input-level entries for coverage. The front directions are the four table classes: no d-pad,
left/right (the same table entry), up and down. Rear distinguishes only no d-pad and any d-pad.
Corner has no direction.

Front lock-up (`A_LOCKUP_MOVES` 0x801469D0):

| Input class | none | left/right | up | down |
|---|---:|---:|---:|---:|
| weak A | 1 | 2 | 3 | 4 |
| weak B | 5 | 10 | 15 | 20 |
| strong A | 25 | 30 | 35 | 40 |
| strong B | 45 | 50 | 55 | 60 |

Rear lock-up (`A_LOCKUP_MOVES_REAR` 0x801469F0):

| Input class | no d-pad | any d-pad |
|---|---:|---:|
| weak A | 73 | 74 |
| weak B | 75 | 76 |
| strong A | 77 | 78 |
| strong B | 79 | 80 |

Corner lock-up (`A_CORNER_MOVES` 0x80146A00):

| Input class | A | B |
|---|---:|---:|
| front weak | 108 | 113 |
| front strong | 118 | 123 |
| rear weak | 130 | 132 |
| rear strong | 134 | 136 |

### Whip directional inputs

The d-pad is a world direction, not relative to the pair. A direction within 768 angle units of the
whipper's own facing is replaced by the side/corner nearest behind the whipper; from one lock-up
only the corners away from the whipper's front can be reached. An opponent already slumped in the
corner is whipped to the opposite corner.

| C-down direction | Intended whip target |
|---|---|
| none | the side nearest behind the whipper |
| UP | +z side (top) |
| RIGHT | +x side (right) |
| DOWN | -z side (bottom) |
| LEFT | -x side (left) |
| UP+RIGHT | top-right corner |
| DOWN+RIGHT | bottom-right corner |
| DOWN+LEFT | bottom-left corner |
| UP+LEFT | top-left corner |

## Running and ropes

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `run.start` | ring-grapple | C-down (no direction / direction / diagonal) | idle | State 0x03; no direction runs at P2, a direction runs to that side, a diagonal runs at a corner | `run_start` |
| `run.leapfrog-down` | ring + P2 down | C-down from standing with the downed P2 right ahead (in contact, within 910 of the run direction) | idle | 0x9E `LeapOverDownedOpponent`, animation 11979 (0x1E is the whipped runner going over someone ducking with L; a runner already in its run jumps a downed P2 with 0x9F) | `input_run`, `state_9E_leapfrog`; `run_collide` for 0x9F |
| `run.strike` | ring-run-p1 | B | idle | 0x07 shoulder block; 0x08 with a weapon | `run_inputs` |
| `run.down-strike` | ring-run-p1 + P2 down | B at the downed P2 | idle | Running ground attack via `run_attack_input` | `run_inputs` |
| `run.grapple` | ring-run-p1 | A near the target | idle | Running grapple 0xA0/0xA1 | `run_inputs` |
| `run.target-move` | ring-run-p1 | A at a target within the corner window | idle | 0x71 target-directed running move; 0x78 at the run's end | `run_inputs` |
| `run.dodge` | ring-run-p1 | L | idle | Step 4 side-step; with a vulnerable target it spins behind P2 | `run_inputs` |
| `run.into-corner` | ring-run-p1, whipped runner | run into a wall/steps | idle | 0x15 RunIntoWall, or 0x16 RunKnockoutFall near a steps corner | `run_step`; a self-run into a corner turns, taunts or climbs instead |
| `run.into-wall` | ring-run-p1 | run into a barricade/wall | idle | Generic move 92; 0x35 knocked back or 0x2D down (50/50) | `run_collide` / `run_step`; RNG |
| `run.rope-rebound` | ring-run-p1 | run into the ropes | idle | State 0x04 rebound | `run_step` |
| `run.rebound-input` | state 0x04 first 3 frames | A/B/L/R | idle | Success chance: A sets RopeReversal 0x200 and relaunches the normal run path; B/L/R do 11955/11956 and stop at the ropes; otherwise relaunch | `state_04_run_rebound`; RNG |
| `run.two-runners` | both running | run into each other | P2 running | Both bounce 0x05, or both fall from the apron | `run_collide` |
| `run.stop-turn` | whipped runner with corner-turn reversal | P2 B/L/R in the reversal window | — | 0x19 TurningInCorner at the corner | `whip_run_inputs`, `run_step` |
| `run.corner-taunt` | ring-run-p1 running at a free corner (not whipped, no weapon), or standing with the d-pad held toward the nearest free corner | stick pushed | idle | 0x1C corner taunt, own move 232; spirit op 5. The stick without the corner direction is the plain taunt 0x1B | `run_step` (the run), `input_climb_turnbuckle` (standing) |

### Run directional inputs

`run_start` is direction-sensitive. In the ring a diagonal runs straight at that corner's
turnbuckle point, and a diagonal toward the wrestler's nearest corner does not start.

| C-down direction | Run target |
|---|---|
| none | at P2; becomes a corner run if the side point in that direction is in a corner area |
| UP | +z side |
| RIGHT | +x side |
| DOWN | -z side |
| LEFT | -x side |
| UP+RIGHT | top-right corner point |
| DOWN+RIGHT | bottom-right corner point |
| DOWN+LEFT | bottom-left corner point |
| UP+LEFT | top-left corner point |

## Ground, pins and holds

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `ground.cover-pin` | ring-down | L at the downed P2 (within 100) | idle | Cover 0x42/0x43 -> pin pair 0x44/0x45 | `input_l`, `state_43_pin_start` |
| `pin.escape` | pin pair 0x44/0x45 | idle | P2 mashes A/B/L/R | P2 escape count; kick-out ends the pin; R by P1 releases | `state_45_pin_defender`, `mash_count` |
| `pin.stay-down` | pin pair | idle | P2 holds the stick | Escape held at 0, so P2 can stay pinned | `state_45_pin_defender` |
| `pin.rope-break` | pin at the ropes | idle | idle | Pinner state flag 0x04, HUD break, pin ends | `state_bounds`; rule dependent |
| `pin.from-move` | a move that chains to a pin | P1 move | idle | 0x4A/0x4B; same escape/count rules | `move_chain_check` |
| `ground.grapple` | ring-down, by P2's pose | A at the downed P2 | idle | Ground grapple 0x46/0x47 with move 236 / 238 (head, face up / down) or 240 / 242 (legs) at a P2 lying flat, 244 / 246 or 248 / 250 at one sitting up / on all fours (action_flags 0x10); then the hold 0x48/0x49 or the pin pair 0x4A/0x4B by the move's record flags (0x400-0x1000 / 0x200), so by move set. Seen 2026-12-20: on all fours at the head, 246 then the pin pair; flat face down, the hold | `ground_grapple_start`, `move_chain_check` |
| `hold.escape` | ground/corner hold | idle | P2 mashes four counted presses per step / stick | Escape count down; holder state flag 0x02 on escape | `nm_hold.cpp`, `mash_count` |
| `hold.submission` | a submission hold (record flag 0x80) | idle | P2 takes damage | Give-up when region condition <= 0 and spirit <= 90; end flags 0x20 / 0x800 | `nm_hold.cpp`; holder can block give-up with stick |
| `hold.rope-break` | hold with record flag 0x100 at the ropes | idle | idle | Holder state flag 0x04, hold breaks | `state_bounds` |
| `hold.corner-hang` | lockup-corner | L | idle | 0x3E/0x3F flip into the corner hang; the held P2 ends in 0x34 (HeldUpsideDown) | `lockup_input`, `state_3F_corner_reversal` |
| `ground.pickup` | ring-down | R at the downed P2 | idle | Pick-up pair 0x38/0x39; if P2 health_eff < 129 a chance_roll kind 11 can reverse it (attacker state_flags 0x02) | `input_r`, `state_39_pickup_defender`; RNG |
| `ground.getup` | P1 down | idle | idle | State 0x4F; R starts the crouch, A attempt, B get-up strike, L roll back | `state_4F_get_up` |
| `ground.hit-while-down` | ring-down | P1 ground attack (B: 0x61 bare-handed, 0x28 with a weapon, 0x62 from the run) or dive hit | idle | 0x63 hit-while-down, back to 0x31; a sitting P2 hit bare-handed may stay sitting. P2 has no input that dodges or reverses it | `state_63_hit_while_down` / dive landing |
| `flip.downed` | ring-down | C-left at the downed P2 (within 100) | idle | 0x36/0x37 FlipDownedOpponentAttacker/Defender | `input_c_left_held`; not in the original manifest |

## Turnbuckle and aerial

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `turnbuckle.climb` | ring-grapple near a corner | d-pad toward the corner + C-down | idle | Climb to 0x0A, perched; `climb_check` gives the move | `input_climb_turnbuckle` |
| `turnbuckle.apron-climb` | apron-ring near a corner | C-down with the d-pad toward the ring | idle | 0x0A climb from the apron | `state_0A_turnbuckle_perch` |
| `turnbuckle.taunt` | ring-perch | stick held at the perch | idle | 0x0A step 6 taunt (move 233); spirit op 5 | `state_0A` |
| `turnbuckle.perch-attack` | ring-perch | A/B/C-down held at the perch | idle | After the 150-frame hold check, `climb_check` selects a top-turnbuckle/dive state in 0x79-0x7D (moves 256/257, 261-264, 279/280) | `state_0A`; move selection depends on the moveset |
| `turnbuckle.dive` | ring-perch | dive move chosen | idle | Dive 0x79-0x7D; hit test with dive kinds 13-15; may end in pin 0x44/0x45 | `state_79_dive`; RNG landing and moveset depend |
| `dive.counter` | ring-dive | P1 diving | P2 grabs or dodges | Grapple attempt at an airborne P2 -> 0x88/0x89 catch; dodge 0x68; move 141/142 | `grapple_attempt_resolve`, `dive_counter` |
| `dive.miss` | ring-dive | miss | idle | Diver takes generic move 26 and goes down 0x31 | `state_79_dive` |
| `corner.yank-down` | ring-hang | R or L | idle | 0x40/0x41 | `input_r` / `input_l` |
| `corner.set-top` | ring-corner | L | idle | 0x3C/0x3D set up on the top turnbuckle | `input_l` |

## Apron, floor and environment

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `apron.grapple` | apron-both | A | idle | 0x7F/0x80 apron lock-up | `grapple_start_pair` |
| `apron.leave` | ring-grapple at the ropes | d-pad toward the ringside + C-up | idle | DropDown 0x6E to the apron | `input_c_up` |
| `apron.drop-floor` | apron | C-up at an apron edge / descent zone | idle | Drop to the floor | `state_6E` |
| `apron.enter-ring` | apron-ring / floor-ring | C-up toward the ring | idle | ClimbOnto 0x6F to the apron/ring | `input_c_up`, `state_6F` |
| `apron.run-dive` | apron-floor | run on the apron, A at the opponent | idle | 0x76 apron dive (move 272) | `run_inputs` |
| `floor.grapple` | floor-both | A | idle | Normal standing lock-up 0x51/0x52 on the floor | `grapple_start_pair` |
| `floor.table-place` | lock-up near the announce table | C-up or C-down facing the table | idle | 0x0F/0x10 put P2 onto the table; P2 ends in 0x31 on it | `lockup_place_move`; table flag must be intact |
| `table.climb` | table-near | C-up at the table | idle | ClimbOnto 0x6F to the table top | `state_6F_climb_onto` |
| `table.run-onto` | table-near | run at the table / C-up | idle | 0x9B run onto the table | `run_step` / `state_9B` |
| `table.break` | table-top with a finisher | P1 finisher lands | idle | `move_table_break`, table flag cleared, arena collision swapped | `move_table_break`, `nm_object.cpp` |
| `barricade.run-into` | floor-barricade | run into it | idle | 0x35 or 0x2D (50/50) | `run_step`; RNG |
| `barricade.shove` | lock-up facing a barricade/feature | C-up or C-down facing it | idle | Shove pair 0x0D/0x0E | `lockup_place_move` |
| `ramp.height` | floor-ramp | walk/run up the ramp | idle | Position height follows `arena_ramp_height`; the usual floor rules and reactions apply | `nm_ladder.cpp arena_ramp_height`, `nm_match.cpp` |

## Weapons

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `weapon.grab-crowd` | apron / floor at a crowd wall | C-left with d-pad toward the crowd | idle | CrowdWeaponGrab 0x8A; chosen by `weapon_pick_type` (RNG/type) | `input_weapon_grab` |
| `weapon.grab-steps` | steps | C-left with d-pad toward the steps | idle | 0x8C lift object 4/5 (ring steps) | `input_weapon_grab` |
| `weapon.pickup-loose` | near a loose object | C-left toward the object | idle | 0x91 pickup; object within 100 | `input_weapon_grab_zone`, `input_weapon_use` |
| `weapon.swing-light` | weapon-p1 | B tap | idle | 0x26 light swing; generic moves 107-111 + object type | `state_26_weapon_swing` |
| `weapon.swing-heavy` | weapon-p1 | B hold | idle | 0x27 heavy swing | `state_27` |
| `weapon.swing-down` | weapon-p1 + ring-down | B at the downed P2 | idle | 0x28 weapon at a downed opponent | `state_28` |
| `weapon.throw` | weapon-p1 | C-left while holding | idle | 0x8F throw; release at frame 14 with `weapon_release(w,3)`; the flying object uses object hit checks | `state_8F_weapon_throw`, `nm_object.cpp` |
| `weapon.drop` | weapon-p1 | R, L or A while holding | idle | WeaponDrop 0x8B; a hit while holding a two-handed weapon is a separate 0x90 reaction | `input_r`, `input_l`, `input_a` |
| `weapon.running-strike` | weapon-p1 + ring-run-p1 | B while running | idle | 0x08 running weapon strike | `run_inputs` |
| `weapon.attacker-drop` | weapon-p1 | A | idle | The same as `weapon.drop`: A while holding goes to WeaponDrop 0x8B, not to a grapple | `input_a` (2026-12-26; this row said a grapple attempt drops it) |
| `weapon.defender-drop` | weapon-p2 | A grapple connects | P2 holding a weapon | P2 drops its weapon when the grapple resolves | `grapple_attempt_resolve` |

## Specials and finishers

| ID | Setup | P1 input | P2 input | Expected outcome | Source / notes |
|---|---|---|---|---|---|
| `special.ready` | special-p1 | no interaction input | idle | P1's spirit meter is full / SPECIAL ready; setup state for the rows below | `spirit_update` / meter_flags 0x02 |
| `special.grapple-finisher` | lockup-front-strong or lockup-rear + finisher ready | A+B | idle | Move 70 (front) or 81 (rear) | `lockup_input` |
| `special.corner-finisher` | lockup-corner + finisher ready | A or B in a strong corner lock-up | idle | Moves 128 / 138 | `lockup_input` |
| `special.apron-finisher` | lockup across the ropes + finisher ready | A/B or finisher input | idle | Moves 147 / 151 | `lockup_input` |
| `special.taunt-spirit` | ring-neutral | control stick | idle | Taunt; spirit update; at the turnbuckle the taunt can enter finisher mode | `input_stick`, `state_0A` |

## Explicitly not in this manifest (P1-vs-P2 singles)

- CPU slots, CPU toggle/unlock, any AI mode or AI decision.
- Break-up-pin/hold and double-team attacks (they need a third wrestler).
- Tag, multi-man, cage, ladder, backstage, Rumble, run-ins, guest referee.
- Match-ending rules: count-out, DQ, TKO, final bell, result screen; these can be separate
  match-rule tests.
- Menu, story, create-a-wrestler and rendering behavior.

Some third-wrestler-only states are reachable in the code from P2's state but are not testable as a
two-player interaction; they are deliberately omitted.

## Decisions from review (2026-12-18)

1. **Movesets:** not an organizing unit for this exhibition. Test each directional input/context;
   wrestler-specific unique moves and the tall/agile/size traits go in a separate trait match later.
2. **Arena:** include the normal arena's table, floor, ramp, ring steps, barricades and weapons;
   backstage/story fighting is out of scope.
3. **Pokes/RNG:** straightforward setup pokes are allowed. Prefer RNG-state control or one-frame
   input timing over gameplay-value pokes; see "Setup, pokes and RNG".
4. **Setup granularity:** fairly granular. The tree should add a setup node where it is useful for
   several interactions rather than collapsing different states into one.

The directional lock-up, whip and run input expansions are in this document. The setup-signature
grouping and the tree are in [`setup_tree_v2.md`](setup_tree_v2.md); unique-move and trait coverage is
a separate follow-up.
