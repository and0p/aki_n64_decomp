# No Mercy: standing, walking, running and where a wrestler is

Read from the code (2026-11-02). Names in `symbols/nomercy/`; World Tour's equivalent is
`../../worldtour/docs/movement.md`. Frames are game frames (30 a second).

## Standing: state 0x01 (`state_01_stand`, 0x800E5EB8)

Every frame, in this order (the first that acts ends the frame):

1. **The match is over** (global 0x8016B599 bit 0x40, set by `match_tick` as it enters the
   post-match phase 4; `frame_loop.md`): a wrestler with end_flags 0x04 (won the fall) goes to 0x6F from the apron
   (climbing into the ring, `zone_info` from the zone table 0x8014D3B0), else to 0x1B (the taunt state's post-match
   pose); anyone else turns toward the opponent (`wrestler_turn_toward`, 341 / 512) and walks
   (`walk_step`) if it is somewhere (location 0x3C7), else drops down through 0xC7 (`state_C7_drop_down`;
   the cage climb and hang do the same once the match is over).
2. end_flags 0x02 (OutSettled) is set when end_flags 0x01 is (it has lost a fall); `opponent_switch_nearest` may take
   over.
3. **Lost a fall** (end_flags 0x01): in the ring drop any weapon and go to **0x96** (leaving); on the
   apron go to **0x6E** (dropping off the apron).
4. **Entered under elimination rules** (entrant_flags 0x10, set at match start under g_match_type 0x4000
   and by run-ins): clear it; if every other wrestler is on the floor with end_flags 0x01, without
   entrant_flags 0x01 and not running in (state 0xA3), it **wins**: end_flags 0x100 and the bell.
5. `stand_flags_update` non-zero: state **0x92**, a tag partner who may not act walking back to its
   corner and out to the apron (`wrestler_may_act`: in tag matches without rule 0x40 the partner may
   only act while a legal wrestler is outside, or his own partner is in a hold without action_flags 0x400).
6. A spare / run-in slot (role_flags & 3) that `illegal_check` does not allow: in the ring 0xA4
   (leaving), on the apron 0x6E.
7. entrant_flags 0x01: the input is dropped (buttons, presses and the latch cleared).
8. **Battle royal rule** (g_match_rules 0x400): standing on the floor (location 0x04) without end_flags
   0x01 eliminates it: action_flags 0x01, end_flags 0x10, input dropped.
9. Clears down_count (+0xCE), +0xB8, +0x10 = -1, +0xBC = -1; turns toward the opponent when in a
   place (location & 0x3E5); `health_regen` and `spirit_update` op 1 (the 120-frame drift);
   `tag_reach_flags_update` (tag rules).
10. `walk_step(ctx, buttons, 2)` moves it with the d-pad and stores the d-pad bits in +0x98.
11. `input_apron_dpad` (at the end of the apron, the d-pad held along it for 9 frames: the walk round the corner, 0x02).
12. **Only with a d-pad direction held**: `input_climb_turnbuckle`, `input_apron_moves`, `input_c_up`
    (climb / exit / table / tag by zone flags), `input_weapon_grab` (C-left at the steps or crowd),
    `input_weapon_grab_zone`, `cage_shake_check`.
13. Always: `input_run` (C-down: the run, or the hop 0x9E `LeapOverDownedOpponent` over a downed wrestler right ahead; the state was `LeapfrogRunner` until 2026-12-20), `input_r` (R held: the block and its special cases, `strikes.md`; this was `input_strike`, but it tests R, not B), `input_a`,
    `input_b` (B: the strike, the ground attack, the break-up; `input_cup_opponent` until 2026-12-20), `input_l` (L: evade, counters), `input_c_left_held`
    (C-left: the weapon use, moves at a downed, dazed or corner-slumped opponent, the guest referee's calls),
    `input_tag` (C-up), `input_ladder_climb` (C-up at a ladder),
    `input_stick` (the control stick: the taunt).

Corrections from the decompilation (2026-11-02): step 10 stores walk_step's result in +0x98, and that is
**the direction bits of the walls keep_in_bounds pushed the wrestler off** (wall +0x26 & 0xF00), not the
d-pad: so the place checks of step 12 run only against a wall. In step 13, C-down is tested *held*
(input_run: the run, or the leapfrog over a downed wrestler ahead), B, L and C-left held, C-up
pressed; `input_a` is A held (the grapple attempt 0x50) and the last check,
`input_stick`, is the control stick (the taunt).

So a d-pad direction is needed for the place actions (climbing, apron moves, weapons, the cage), and
the button checks run in a fixed priority: C-down, R, A, B, L, C-left, tag (C-up), ladder (C-up), the stick (taunt).

## Walking (`walk_step`, 0x80131E08)

- **Speeds** come from `walk_speed` (0x80131C40): the speed class (attrs +0, 1-3) lowered by one for
  each threshold the legs' condition (region 3) is below (class 1: [10]; classes 2 and 3: [30, 10]);
  speeds by class 0-3 (0x8014DBB0, {fast, normal}): {4.5, 3.4}, {5.25, 3.7}, {6.0, 4.0}, {6.75, 4.3}.
  Flags (re-read 2026-11-02): **0x01 picks the normal column**, otherwise the fast one, which the other
  flags can override: 0x08 doubles both, 0x10 / 0x20 → 1.5, on the apron 0x02 → 3.0 and 0x08 → 12.0, 0x40
  → 8.0 (the overrides only matter without 0x01).
- `walk_step` reads the two speeds walk_speed(w, 2) and walk_speed(w, 3). The d-pad moves in
  **world axes** (up +z, down -z, right +x, left -x). On each axis, moving **toward** the opponent uses
  the first, the **fast** column (4.5-6.75), and moving away the second, the normal column (3.4-4.3):
  **a wrestler walks faster toward its opponent than away**. On the apron (flag 0x02) the toward speed
  is 3.0. A diagonal (from `dpad_dir8`) is scaled by 0.7071; the
  caller's flag 4 scales everything by 0.125.
- **On the apron** (location 0x02): the d-pad moves along the apron at the first speed, `side_input_check`
  picks the walk animation (11794) or the apron idle (11745), `wrestler_slide` (4.0) pushes it
  off other wrestlers and `keep_in_bounds_self` holds it to the apron line. The corner is passed through
  state **0x02** (`state_02_apron_corner_walk`, 11795 / 11796): sliding round the outer corner while
  holding the ropes.
- With pose_flags 0x20 (set on walking, without a weapon, into a dazed opponent, state 0x32, within 22 angle
  units of straight ahead), the d-pad within 256 of the facing and the opponent still dazed, the step is
  halved and both wrestlers move together.
- When the wrestler is up on the cage wall (location 0x400) `walk_move` runs instead
  (code 2026-11-02): its speeds come from `walk_vector` (pairs at 0x801451D0, {normal, finisher mode}),
  forward lowered by (4 - spirit / 20) steps outside finisher mode and the whole vector scaled by the
  legs' condition; animations 12807 + kind (12814 + in finisher mode) or 12818 + spirit level forward;
  idle plays 12804 after the countdown (spirit -2), an empty meter sends it to 0xC6 (12861).

## Climbing the turnbuckle (`input_climb_turnbuckle`)

From standing with a d-pad direction held (read 2026-11-02): in the ring, the nearest corner
(`nearest_corner`, kept in +0xCC) when the d-pad points at it (0x8014D228) and `corner_free` agrees:

- **C-down**: `climb_check` gives the move and the wrestler climbs into **0x0A**, perched on the
  turnbuckle (12092); from there the dives (0x79-0x7D).
- A with the has-move bit attrs +0x38 0x4000 (move 270) at an opponent down in the ring: 0x74 directly.
- The control stick pushed (stick_pushed): 0x1C, or 0x1B when holding a weapon.
- **On the perch (0x0A)** (first pass): it drops any weapon; the corner taunt is move 233 and runs
  `spirit_update` op 5, so a taunt up there turns SPECIAL into finisher mode; R and match_play_stopped
  manage climbing down; the tag checks (`tag_try_partner`, `apron_partner_start`) also run there; the
  attack is the move `climb_check` picks when the dive starts (states 0x79-0x7D).
- From the apron: C-down with the d-pad along the apron (0x8014DF6C by ring zone) climbs the corner
  beside it (one corner back when `side_input_check` says so) into 0x0A.

## Running

`run_start` (C-down) puts the wrestler into **0x03** (`state_03_run`); `run_step` moves it along
`dir`, `run_inputs` reads the buttons and `run_collide` / `run_target_downed` handle what it meets.
Rope rebounds go through **0x04** (`state_04_run_rebound`).

0x03's steps (read 2026-11-02): it sets action_flags 0x20 (running) and runs `tag_reach_flags_update` every
frame. **Step 0:** `run_start` picks the run direction (per slot at 0x801590D0); with none it stands (on
the apron with the apron idle 11745); a run started close to the ropes, facing away from them (run_flags 0x1000), goes
straight to 0x04 at step 5. Otherwise the start-up animation (`anim_pick` 4) plays and the facing turns by
(direction − facing) / frames each frame, so it ends facing the run (+0x298 holds the turn per
frame). **Step 1 on:** once the start-up ends the facing snaps to the direction; on the apron the run
follows the apron line (`anim_pick` 5, keep_in_bounds); otherwise `run_step` moves it every frame and
`run_exit_check` handles leaving the ring (C-up / C-down at an exit segment -> 0x9A / 0x9B, see
`symbols/nomercy/bulk.toml`) and the cage (C-right at the wall -> 0xC8). `stand_flags_update` can stop it.

**Run speed** (read 2026-11-02): `run_start` sets the step (`step_vec`, +0x288) from the run direction
at `walk_speed(w, 8)`, the fast column doubled: **9.0 / 10.5 / 12.0 / 13.5 a frame** for speed classes
0-3, one class lower per leg-condition threshold. `run_step` moves the wrestler by it every frame, then
`run_collide` and `keep_in_bounds_self`; meeting the ropes head on (the step against the bound's normal
past about 92°, dot < −0.035) rebounds through 0x04, and a whipped
runner into another wall goes by its +0x28 flags: 0x01 (at ringside the barricade, the announce table, the steps and the
ring's side from the floor; also some backstage walls) 0x15, or 0x16 at a ring side within 55 of one of the ring's outer
corners (0x80146160); 0x02, a full-height wall, generic move 92 and 50 / 50 0x35 (knocked back) or 0x2D (down); 0x400,
the edge of a raised place, 0xC1. In the hop-over it can go over the ropes (0x70).

**Buttons while running** (`run_inputs`, 0x80110410, read 2026-11-02; in this order): a whipped runner
(run_flags 0x20) uses `whip_run_inputs` instead. On the apron, A at an opponent on the floor → 0x76 (the
apron dive). In the ring, with the opponent on the floor or at place 0x40, A at 168-180 from the ropes ahead (378-390
with the long-reach traits) → 0x71; `run_side_stop` → 0x78; B at an opponent in reach and within 512 angle units
of the facing → 0x2A when it is pinning or holding someone (or is a guest referee counting or at a hold),
0x62 (`run_attack_input`) when it is down. Then, somewhere it can act (location & 0x3C5), by the **held** buttons: **R →
0x06** (the wrestler's own move 208), **L → step 4** of the run, **B → 0x07** (the running strike, for
most a shoulder block; **0x08**, generic move 109, with a weapon; in a cage match at an opponent up on the cage
wall **0xCB**), **A held for a second frame with attrs +0x38 0x1800000 → 0x50 at step 8** (the running grapple
attempt). (**0x08** is the weapon version of the running strike.)
A whipped runner (run_flags 0xA0) reaching a corner (`run_step`, `nearest_corner`) goes to 0x19 (run_flags
0x400), **0x1A** (run_flags 0x800: own move 207 struck out of the corner) or, in a free corner, the slump 0x18; running into
the corner it is heading for with the stick pushed gives **0x1C**, the corner taunt (own move 232; it
runs the taunt rule, spirit_update op 5, and holds a downed opponent down while it plays), and C-down there climbs
(0x0A). A newly pressed d-pad direction sends the run to step 3: the stop (`anim_pick` 6, a slide, B still
checked for a running attack, then 0x30). **L, step 4**, is **a side-step dodge out of the run** (11850, sliding with
`wrestler_slide`). At frame 11, with L no longer held, it goes on to **11851** (step 6), completing the spin;
with L still held 11850 plays out and the run goes on (step 2). No opponent is needed for either (animations
named by Andrew). Separately, from the active frame on, an opponent's strike in its hit window, within 120 and
roughly placed (683 / 1308 angle units), is marked as dodged (the opponent's contact_flags 0x40).

**The rope rebound (0x04, read 2026-11-02; animations named by Andrew):** the rebound animation (from the
move set) plays with `rope_rebound_slide` moving the wrestler off the ropes and `wrestlers_knock_off_apron`
running. In its **first 3 frames**, for a **whipped** runner on its first rebound (not after a hop-over, no
weapon, with trait bit attrs +0x34 0x2000, and not while only the opponent is in finisher mode), pressing
A, B, L or R rolls `chance_roll` kind 3 (by spirit). On success:
- **B, L or R** (without A) **stops the whip at the ropes**: 11955 (step 3), then 11956 (step 4, facing back
  into the ring), ending through `move_event` 0x44. The runner does not relaunch.
- **A** only marks run_flags 0x200 (`RopeReversal`) and the rebound goes on. At the relaunch the mark makes
  the run the wrestler's own: Whipped is cleared and ToSide | Directed set, so `run_inputs` reads its
  buttons again instead of `whip_run_inputs`. The opponent's moves at a whipped runner still accept it
  (they test 0x220).

(Asm re-read 2026-12-20, 0x8010F780-0x8010F7D0: buttons 0xC030, then 0x8000 chooses the mark. This
paragraph had the two the other way round, with 11956 after A. In the emulator the same day: B / L / R
stopped the runner at the ropes; A left run_flags 0x221, then 0x203 after the relaunch.) Otherwise at the end it relaunches at
`walk_speed(w, 8)` along the new direction and goes back to the run (0x03); a whipped runner
stands (0x01) instead on its second rebound. A run started close to the ropes (steps 5-7) first turns
toward the ring over **6 frames** (a sixth of the difference a frame) while it backs into them.

**Run direction** (`run_start`, 0x8010FF78; code, checked in RAM 2026-12-13): a single d-pad direction at
the start runs to that side (UP +z, RIGHT +x, as in the whip); a diagonal in the ring runs **straight at
that corner's turnbuckle point** (`angle_to` the corner, run_flags 0x0A), not along a fixed angle, and
does not start at all toward the corner the wrestler is nearest. With no d-pad the run goes at the
opponent, and when the point on the ropes in that direction falls in a corner area (`nearest_corner`
mode 0) it becomes a corner run too. The bot ran at a slumped opponent from every reachable corner with
the diagonal. In RAM (bot): the run takes no buttons during its start-up (step 1), so a press there is
lost.

What the run can turn into:

| From the run | State |
|--------------|-------|
| A near the opponent | the running grapple 0xA0 / 0xA1 (`grapple_start_pair`, grapple_flags 0x40), moves 104 / 105. At one slumped in the corner the run gives 108 (130 from behind) and at one on the apron 145, through the lock-up's own move states (`lockup_input`) |
| A at a target within 390 units | 0x71 (a running move toward a target): in the ring with the opponent outside, moves 265 / 266 / 267 by has-move bits (attrs +0x38 0x200 / 0x400 / 0x800, undirected / directed / directed but not at a corner), only when the ropes ahead (`side_point` along the facing) are within the reach, 180 (390 with the long-reach bit 0x04 / 0x08), and at most 12 short of it: a 12-unit window |
| A at a run's end, `run_side_stop` | 0x78 (`state_78_running_move`, move 278) |
| A running along the apron at an opponent on the floor (has-move bit attrs +0x38 0x10000) | 0x76 (a dive off the apron) |
| B at a downed opponent in the same place | `run_attack_input`: a running attack on the downed opponent |
| whipped on the floor into the barricade, the announce table, the steps, the ring's side or some backstage walls | 0x15 (`state_15_run_into_wall`, 12003 / 12005) |
| whipped into a ring corner after the B / L / R reversal (run_flags 0x400): a quick turn to a stop | 0x19 (12055) |
| over a wrestler dodging it with L (0x1D) | 0x1E (a hop over, 11978) |
| whipped on the floor into the ring's side near one of its corners | 0x16 (falling as if knocked out, 12625) |
| B, not at a downed opponent | 0x07 (`state_07_running_shoulder_block`), every running strike: slot 192 at the opponent, 196 on any other run, and with both in the ring 200 at one whipped to a corner or slumped there, 204 at one hung upside down; + 2 with A (not 204). Slot 192 is the shoulder block 15256 for most wrestlers |
| whipped to the edge of a raised place (wall flag +0x28 0x400) | 0xC1 |

**Running collisions** (`run_collide`, 0x801112F0): two runners both bounce (0x05), or both fall
(0x2D) from the apron; a blocker facing the runner (0x4C / 0x4D) bounces it (runner 0x05, blocker
0x4D step 2). With a whipped run (run_flags 0x20 Whipped): a wrestler slumped in the corner (0x18) is knocked
down (0x2D) and the runner bounces; one with frame_flags 0x10 goes over the ropes (0x70); one on a
ladder is knocked off (0xB2) while the runner is knocked down 10% (0x2D) or back 90% (0x35).
`run_target_downed` 1 is the runner's jump over a downed wrestler in its path (0x9F `RunningLeapOverDownedOpponent`; `SideStepRunner` until 2026-12-20). From the apron into a standing wrestler both go down.
An object stops the run, shaken by an unwhipped one (`object_set_motion` 0); a whipped run into a ladder tips it.

**Responses to a runner:** L starts 0x1D (`state_1D_l_vs_runner`) — with the leap-runner trait (attrs +0x34 0x100000, or 0x400000 with the d-pad held) a leap over them (11976), else 11975 —, a blocker stops it, and the CPU has its own modes for
it (`ai.md`). The whip (0x0B / 0x0C) is a run the defender did not choose; its reversal is in
`grapples.md`.

## Where a wrestler is: location (+0x82)

| Bits | Meaning |
|------|---------|
| 0x01 / 0x02 / 0x04 | ring / apron / floor |
| 0x08 | on a ladder (0xAA sets, 0xAB clears) |
| 0x10 | at the top of a ladder (0xAF / 0xB0) |
| 0x20 | up on top of the raised place (plus its place bit) |
| 0x40 / 0x80 / 0x100 / 0x200 | at one of four raised places; 0x40, 0x100 and 0x200 are the three breakable tables (`g_tables_intact` bits 0x04 / 0x08 / 0x10), 0x80 is not breakable |
| 0x400 | up on the cage wall (the cage family 0xC2-0xCF) |
| 0x800 / 0x1000 | per frame: cleared by `wrestler_update`, set again by the turnbuckle perch 0x0A and the apron partner 0x95 (0x800) and the whip, shove, cheap-shot and chain states (0x1000); read by collisions and landings |

Animation end places (`anim_end_location`) move a wrestler between them: 1 ring, 2 floor, 3 apron,
6 0x400, 7 on top of the current raised place (keeps the place bits, adds 0x20). Bits 0xF800 survive.
`state_6F_climb_onto` picks the raised place from scratch_flags bits 0x01 / 0x02 / 0x10 / 0x20 and needs the
table's intact bit; `move_table_break` breaks a table when a move lands on it.

## The zone record (`zone_info`, +0x348)

It is `struct Wall` in `symbols/types.h` (typed 2026-12-24).

The record of the wall the wrestler last touched, written by the bounds code (`nm_bounds.cpp`; of two walls, the one it
faces more squarely). Only two cases in `state_01_stand` set it from the ring side (0x8014D3B0[ring_zone]): the winner
of the fall climbing in from the apron, and one who is out dropping off it (read 2026-11-02 by scanning its users, the
setters 2026-12-31): +0x00 / +0x04 / +0x06 / +0x0A positions the CPU walks to for a weapon (AI mode 39);
**+0x24** an s16 used as a direction or place id (`area_change`, `input_c_up`, `lockup_place_move`, the
shove, the climbs); **+0x26** the d-pad directions that do something here (the d-pad bits 0x0100-0x0800,
plus 0x02-0x20 and 0x1000 / 0x2000: tested by `input_c_up`, `input_apron_moves`, the weapon grabs, the
cage checks and `lockup_place_move`); **+0x28** what the zone offers (named from the code
that tests each bit and the ROM's walls, 2026-12-21): 0x01 a whipped runner into it goes to 0x15 / 0x16 (ringside and
some backstage walls); 0x02 a full-height wall (0x35 / 0x2D); 0x04 a way down or out; 0x08 a way up or in; 0x20
something to take with C-left (the crowd's weapons, the ring steps, two boxes in area 24); 0x40 an edge a loose object
can be picked up over (0x91); 0x80 an edge for the lock-up's place moves; 0x100 a whip can slam a head into it; 0x200 a
way to another area; 0x400 the edge of a raised place or a backstage ledge (0xC1). **27 walls have 0x400** (ROM,
2026-12-29): 78-81 (the announce table, place 0x40), 320 (one wall of place 0x80's set), 325-328 (place 0x100),
201-204 (the default set 0x8014C500, which is what holds a wrestler on raised place 0x200), and the ledges of two
entrance-stage floors, all with flags 0x0C20: 298-300 and 312-314 (floor area 1, arena 10: the sides x ±1070 and the
front z −440 out to the ramp mouth at x ±210) and 88-91 and 99-102 (floor area 3, arena 12: x ±590, the front running
in to x ±150). None of
the ring's own walls has it, so the edge test in `state_35_knocked_back`, which is reached in the ring too (after the
corner test), cannot pass there.
**Type bit +0x26 0x02 (the ropes) is on walls 1-4 only**, and the ring's set holds only those four: for a wrestler in
the ring without a per-state set (+0x350), "location InRing" and "the wall touched is the ropes" are the same test.

## Staying inside (`keep_in_bounds`, 0x8012CB8C)

The wrestler's radius is half its joint spread, or 30 on the apron, on the cage wall, on raised places
(location 0x340) and in state 0x49 step 1. The collision set is the state's override (+0x350, cleared on every state
change) or by location: ring 0x80146BF0; apron by ring zone (0x8014D390); floor by zone and area (0x8014D290 + 16 ×
area, backstage areas from g_arena 10); 0x40 0x80147E20; 0x80 0x8014BC8C; 0x100 0x8014B704; the cage
wall (0x400) by zone (0x8014D3A0); otherwise 0x8014C500. Each set is a list of groups of wall quads;
the wrestler is tested against each as a sphere (`sphere_touches_wall`). The touched wall with the least overlap
pushes it back, then the same among the others.
`keep_in_bounds_pair` does the same for two wrestlers in a paired move.

**The collision data** (read 2026-11-02; static data in the match overlay, so a converter can take it
from the ROM). A set is a 0-ended list of pointers to **groups**; a group is a (first, last) pair of
**walls**; walls are 48 bytes: four s16 corner points (x, y, z; 24 bytes), a normal (3 floats,
zero in the ROM, filled in at run time), +0x24 a u16 wall id, +0x26 two type bytes, +0x28 u16 flags (0x0094
on the ropes; +0x2A is 0), and +0x2C the next-wall link (filled at run time). **A group is walked along the links,
not by address** (`keep_in_bounds`: from the first wall by +0x2C until the last). `collision_segments_init` builds the
links at match start from the 75 0-ended lists of wall pointers at 0x8014D06C, each wall to the one after it in its
list; 72 of the lists end by naming their first wall again, so the chain is a ring and a group can run past the
list's end back to its start. 21 groups of the sets below do (their last wall has the lower address): floor area 3
zone 2 is (100, 90), which is walls 100, 101, 102, 87, 88, 89, 90. A reader that takes a group as the addresses from
first to last misses 61 walls over the sets below (with all 16 floor areas) and takes in five that are not in their
groups (16, 33-36), where a list is not in address order. `sphere_touches_wall` tests the wrestler as
a sphere: the plane distance minus the radius, then whether the pushed point lies inside the quad
(`quad_contains_point`, radius × 0.98) or near its first two corners; the hit with the least overlap pushes it back by
that overlap.

The ring's walls (0x80146A20-0x80146BCF): **1-4 the ropes**, x / z = ±230 from **y = 90 (the mat) to
220 (the top rope)**; 5-8 full-height planes at ±230 (y 0-1000, ±530 long) used by other groups; **9 the
mat**, the y = 90 square. The ring set (0x80146BF0) is the rope group. The other sets (all decoded 2026-11-02;
`nomercy_models.py collision` prints every wall):

| Set | Where it is | Extent (x / y / z) |
|-----|-------------|--------------------|
| apron, by ring zone (0x8014D390) | 4 walls along each apron, between the ropes and the outer edge | e.g. zone 0: x ±208, y 90-220, z 235-295 |
| cage wall, by zone (0x8014D3A0) | 4 walls per side, up on the cage | x or z ±225, y 270-465 |
| raised 0x40 (0x80147E20) | the announce table | x ±113, z −690 to −530 |
| raised 0x80 (0x8014BC8C) | the unbreakable raised place | x −395 to −125, z 435-1345 |
| raised 0x100 (0x8014B704), default (0x8014C500) | 4 walls each | small boxes |
| floor, by area and zone (0x8014D290 + 16 × area; 16 areas: 0 ringside, 1-10 arenas 10-19, 11-15 arenas 20-24) | the ringside floor (area 0: 30 walls, 17 / 11 / 17 / 11 by zone, the barricades about x ±530, z −690 to 530) and the 15 backstage areas (8 to 36 walls each, 3 to 21 a zone; counted along the links 2026-12-29, the earlier 3-12 and 3-17 over 9 areas were by address) | y 0-100 ringside, 0-1000 backstage |
| object surfaces (0x80147BB4, 8 sets by `arena_area_lookup`) | what thrown objects land on: the floor (y 0, x ±530, z −690 to 800), the ring block (x / z ±280, up to 220) and the barricades by side; ladders use a variant with the ring block's sides only up to the mat (90) | |


**The backstage areas** (seen in play 2026-12-26, doors from the walls with flag 0x200 and table 0x80145140):

| Area | What it is | Doors |
|---|---|---|
| ringside (0-9) | | the top of the ramp, z 800 → n + 10 |
| 10-19 | behind ring n: the entrance stage (10 seen) | z −600 (area 10) → back to the ring; z 130 → 20 |
| 20 | a hallway | z −960 → back to n + 10; x 180, z 420-540 → 21; x −180, z 372-588 → 22; x 180, z −348 to −132 → 23; x −180, z −300 to −180 → 24 |
| 21 | a bar; the pool table is the breakable raised place 0x100 | x −400 → 20 |
| 22 | a parking garage; the car is the unbreakable raised place 0x80 | x 625 → 20 |
| 23 | a boiler room | x −620 → 20 |
| 24 | a locker room; the table is the breakable raised place 0x200, with two boxes beside it | x 480 → 20 |

**Pushing apart** (`wrestler_slide` -> `wrestler_push_apart`, every walk frame): each wrestler is an ellipse
(33 x 33 standing; lying and cage bodies come from lying_body_axis) round point_120; everyone within the
two radii (+20 for a downed one) pushes it straight out of the overlap, each push divided by the scale, a sum of 15 or
more cut to 7.5; ladders standing on the floor count as 60 x 60 bodies. The walk's result is kept in +0x68 (the slot it
touched). **The walls** (`keep_in_bounds`): a sphere of radius 30 round point_120 (10 above the feet),
the touched wall with the least overlap, then the same among the others, each pushing out by its overlap; the wall the
wrestler faces more squarely becomes zone_info (+0x348), the other +0x34C.

## Open

- Nothing major; the run's frame-by-frame timings come from the animations' file 703 records.
- The dive over the ropes (0x71) by the code's window is 168-180 from `side_point`; the bot (RAM
  2026-12-13) found A worked 190-210 short of the rope line (x or z = 230), measured from the body
  centre (+0x120). Not checked: where `side_point` puts the point (on the ropes, or about 196 in, where
  a wrestler stops), which would make the two agree.
