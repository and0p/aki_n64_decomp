# No Mercy: strikes, blocks and counters

Read from the code (2026-11-01 / 02) with RAM checks from Andrew's save states (a caught kick, an R
counter of a punch, an L deflection of a grapple). Names in `symbols/nomercy/`; World Tour's
equivalent is `../../worldtour/docs/strikes.md`. Frames are game frames (30 a second).

## Starting a strike: state 0x22 (`state_22_strike`)

B (or A) from standing goes to 0x22, which asks `input_press_kind` how the button was pressed
(the 20-entry input history: a **tap** is a recent press, a **hold** is the button held through the
last 8 entries, A+B held is its own kind):

- **The A button alone** becomes the grapple attempt 0x50 (`grapples.md`).
- **Held** (strong): 0x23 (`state_23_strong_strike`), or 0x27 with a weapon.
- **Tapped**, it picks by place and target:
  - 0xC9 at an opponent up on the cage wall (location 0x400) within 100 and lying toward its own side of the ring;
  - 0x26 with a weapon (`state_26_weapon_swing`);
  - 0xBF from a raised place (location 0x3C0) at an opponent on the floor below;
  - 0x24 (`StrikeAtRunner`; `StrikeAtReturningWhippedRunner` until 2026-12-20) at a **runner coming head-on** (its action_flags 0x20 Running, whipped or running by itself, and
    the two facings 1537 or more apart): own move 205. This is not a strike from behind: B behind a
    standing or dazed opponent is the ordinary weak strike (in the emulator 2026-12-20: 0x22, move
    172), and "from behind" is only a mark on the hit (`relative_facing`);
  - 0x2B at an opponent slumped in the corner (its frame_flags 0x01): moves 176 / 177;
  - 0x2C at an opponent with frame_flags 0x08 (set by 0x34): moves 178 / 179;
  - otherwise the **weak strike** itself: move 172 close / 174 far, +1 with a d-pad direction; the hit
    test runs at step 2.
- **Strong strike** (0x23): move 186, 188 with a direction, **190 with A+B held** (the long-press
  lunge); step 1 plays the follow-up of the move that chained into it (`move_chain_check`).
  0x23 is also the counter-strike after an
  R counter (0x64).
- Other strike states: 0x1A own move 207, 0x06 move 208, 0x25 the get-up attack (move 217), the
  ground attack at a downed opponent (0x28 with a weapon, generic move 110; 0x61 bare-handed and
  0x62 from the run, own moves 209-216, or generic move 104 for 0x62 with a weapon), 0xB7 across the top of a ladder.

Strike moves come from the wrestler's own move set; their animations from `move_anim_id`
(`frame_loop.md`). Distance close / far comes from `opp_distance` (+0x2B8).

## Does it hit? (`strike_hit_test`, 0x8012069C)

Returns the target slot (or 100 + object index), -1 for none. Only inside the move's active window
(anim_frame between anim_player +8 and +9), except for a thrown object (kind 24). Candidates come from
`hit_candidates`. The height window runs from the target's lowest joint to 180 above it (the f32 at
0x8016B778 + 112 × slot, which `wrestler_bbox`, its only writer, always sets to 180.0); for an object from its y + 126. By strike kind:

- kinds 1, 3, 17-19, 21, 22, 24-27, 29, 30 (and 5-16, 28, 31 with another joint list): the two
  wrestlers' joint 0 within **460**, then each attacking joint (the move's bytes +0x0D-0x0F: joint numbers, or for kinds
  5-16 / 28 / 31 indices of the lists at 0x80146844: lists 6-19 are the limb joint j is on, hand or foot first (6-8 are
  8, 6, 7; 9-12 are 9, 11, 12; 13-15 are 15, 13, 14; 16-19 are 17, 16, 19), 1-5 the trunk joint and its
  neighbours (1: 1, 2, 7, 14; 2: 2, 1, 3; 3: 3, 2, 5; 4 and 5: 5, 3), 20 both arms (17, 16, 19, 9, 11, 12) and
  21 both legs (8, 6, 7, 15, 13, 14), used by 4 and 13 records; the weapon's middle, with half its length as the reach, for kinds 3
  / 24) against the target's joints 5 and 1 (list 0x8014689C): distance at most the sum of the two radii (a joint's at
  0x8016B728 + 112 × slot + 4 × joint) and height inside the window;
- kinds 2 / 4: the current opponent in the same place (location & 0x3C5);
- kinds 20 / 23: any wrestler.

**The radii** (`wrestler_bbox`, at the bell and when a newcomer has run in): per joint 1-19 the wider of the x and z
extents of the part's mesh box times half a scale from 0x801467A0: 2.6 pelvis, 1.5 waist, 1.25 chest, 1.0 neck, 1.5
head, 3.0 the forearms (11, 16), 1.5 the right foot (15) and 2.0 everything else, the left foot (8) included, so
the right foot reaches three quarters as far as the left. The boxes are measured on the meshes the attire uses, so
the radii are per wrestler and attire (The Rock's fourth attire has narrower upper arms than his other three).

## Landing (`strike_land`, 0x80121330)

- **Hitting an object** (target 100 + object; read 2026-11-02): it is knocked along the line from the
  striker with `object_set_motion` cause 4 or 5 (by strike flags 0x4418), 6 (flags 0x106) or, for a
  weapon swing (flags 0x200), 8 from the heavy swing (state 0x27), else 7: so a ladder topples always, at
  25% or at 50% when someone is on it (`objects_and_weapons.md`).
- **Who can be hit:** a wrestler in a pin or hold (its action_flags 0xC0) only when its action_flags also has 0x200 (the rear
  lift), and none with stay_flags 0x05 (a guest referee counting or at a hold). The defender then records the striker as
  its pair_other and, unless they are partners, its opponent, takes the strike flags, drops any weapon (`weapon_release`
  0) and gets the side it was hit from (`relative_facing`; flags 0x100000 also sets hit_flags 0x4000000).
- Resets the defender's hit_flags and copies the move into it (`hit_move_copy`).
- **A blocking defender** (state 0x4C): if it started blocking **less than 3 frames ago** (its
  count_timer < 3) and `strike_counter_check` accepts, the strike is **countered** (below); otherwise
  the block holds (state 0x4D) unless the strike is unblockable: strike_flags 0x100600 (0x600 a
  weapon), from behind (pose_flags 0x02), or 0x40 at location 0x10 (the ladder top).
- Defenders in 0x32 / 0x33 / 0x35 can counter with a timed R press (`timed_press_check` op 2, then
  `strike_counter_check`); 0x17 / 0x18 (with frame_flags 0x01) / 0x34 / 0xC1 add their strike_flags bit
  (0x80000 / 0x20000 / 0x40000 / 0x400000).
- Stats, DQ checks (`strike_dq_check`: weapon hits by a legal man in the ring on another legal man under
  g_match_rules 0x2000), a hit on a ladder climber (location 0x08) gives 0xB2, which may knock it off (0xB3).
- The **reaction** comes from hit_flags (+0x74), chosen with chances (700, 800, 500, 300) and
  `chance_roll` kind 18: 0x100000-0x1000000 pick one of five reaction kinds, 0x2000000 mirrors it,
  others pick falls. Then `apply_damage` (`damage_and_spirit.md`) and the reaction state: 0x17
  (knocked onto the ropes, 12147-12150), 0x70 (over / through the ropes), 0x2D (knocked down), 0x32
  (dazed), 0x35 (knocked back), 0x18 (slumped in the corner)...

**The reaction roll** (read 2026-11-02, end of `strike_land`): when the strike has no special outcome,
the defender's `health_eff` picks a band (≥ 128, ≥ 64, ≥ 32, else; thresholds 0x801468A0) and a table of
two per-mille weights per band is chosen by the defender's condition (running action_flags 0x20, off balance
0x33, dazed 0x32, otherwise standing) and the strike's weight (strike_flags 0x100202
heavy, 0x04, 0x01; tables 0x801468E8-0x80146980, plus one indexed by hits_taken +0xE3). A
`rand_pool_next` roll walks the two weights to outcome 0 or 1, and **heavy strikes (strike_flags
0x100306) add one**: outcome 0 → hit_flags 0x40000 and a knockdown (0x2D), 1 → 0x10000 knocked back
(0x35), 2 → 0x20000 and a knockdown (0x2D). For example one table gives 70 / 30, 60 / 40, 50 / 50, 30 /
70 down the bands, so a hurt wrestler more often gets the second outcome. Before that: strikes into the
ropes (strike_flags 0x80000) roll `chance_roll` kind 18 for going over (0x70) or being draped (0x17 step
6); a strike from the cage wall (strike_flags 0x1000000) gives outcome 0 at 800 and else a knock-back, or with the
attacker in finisher mode outcome 0 at 300, else a knock-back at 850, else outcome 2; hits_taken (+0xE3) counts up to 4
and decays (`hits_taken_decay`); several strike_flags bits map straight to hit_flags bits (0x20010 → 0x10020, 0x44000 →
0x02, 0x8000 → 0x40 plus 50% 0x10000 ...).

**Over the ropes** (0x70, `state_70_over_ropes`): from the apron down to the floor (12908-12911 by
hit_flags 0x1000 / 0x400 and position); from the ring **20% straight to the floor** (12143 / 12144) and
**80% onto the apron** (12145 / 12146), location changed to match; one hit while draped over the ropes
(scratch_flags 0x01, set by `strike_land`, `dive_land_hit` and `run_collide`) plays 12151 instead (12152
in a cage match); then a slide (8.0) with pose_flags 0x6000. The draped fall keeps the wrestler in the ring's place
until its animation ends, where the other two change the place at once: 12151's record ends on the floor, and
12152's has no end place, so in the cage he stays in the ring. The landing damage (generic move 18 on the apron,
else 23 / 24 / 17) is applied whatever hit_flags NoDamage says: 0x70 never reads it, so the bit
`wrestlers_knock_off_apron` sets does nothing.

## L from standing (`input_l`, read 2026-11-02)

In order: with a held weapon, state 0x8B; for a wrestler with the trait bits 0x700000, at a **whipped**
runner in the ring (action_flags 0x20 and run_flags 0x20: an opponent running by itself does not count) whose
facing is within 113 of the line between them, **0x1D**;
at a dazed opponent (0x32) within **85** in the same place, the pair **0x97 / 0x98**;
at a downed opponent, `body_in_reach` or the cover **0x42 / 0x43** (L pins); both in the
ring and within **120**: an opponent slumped in the corner (frame_flags 0x01, not 0x02) → **0x3C / 0x3D**,
turning it round in the corner, or one with frame_flags 0x08 (set while held upside down, 0x34, or knocked down, 0x2D) → **0x40 /
0x41**, the yank down; otherwise the evade **0x6B** in the
ring, on the floor or on a raised place (not a ringside ally), or 0x09 on the apron.

## Strikes from the apron (0x1F-0x21, read 2026-11-02)

A strike started on the apron goes through `apron_strike_start`: **0x1F** into the ring (the d-pad
toward the ring for the ring zone, table 0x8014D220, or an opponent in the ring), **0x20** down at the
floor or a raised place (table 0x8014D218, or the opponent's location & 0x3C4), **0x21** along the apron
at an opponent on the apron. One handler serves all three.

## B from standing (`input_b`, asm re-read 2026-12-20)

`input_b` (0x8013E4C4) is the **B** handler (buttons 0x4000). It was named `input_cup_opponent` until
2026-12-20, after World Tour's C-up handler, which is a different function. In a place shared with the opponent, in order: at a **downed** opponent (action_flags 0x08)
within **120** of its body and facing it within 341, the ground attack, **0x28** holding a weapon or
**0x61** bare-handed (`state_28_weapon_ground_attack`; the one hit goes to 0x63, `pins_and_holds.md`);
at a guest referee **counting or at a hold** (stay_flags 0x05) or one **holding** (action_flags 0x40 without 0x200) within 120 and facing
within 512, the break-up **0x29**; otherwise the strike **0x22** above. On the apron it is
`apron_strike_start`, on the cage wall **0xCC** at an opponent in the ring. The bare-handed move is the
wrestler's own, by how the opponent lies: 209 / 210 flat face up / down, 213 sitting up, 214 on all
fours (211, 212, 215, 216 from the run, 0x62). The machine code loads these states as decimal 40, 97,
41, 34 and 204; 0x40 / 0x41 (the yank-down) and 0x97 / 0x98 (spinning a dazed opponent) are other
things, reached with R / L and L / C-left.

## R from standing (`input_r`, read 2026-11-02)

`input_r` (0x8013E9C4, called `input_strike` before; it tests R held, buttons 0x10) runs in order: nothing at
location 0x400; on the apron state 0x09; holding a weapon 0x8B; at a downed opponent in the same place,
`body_in_reach` → **0x38 / 0x39**; both in the ring and within **120**: an opponent slumped in
the corner (frame_flags 0x01, not 0x02) → **0x3A / 0x3B**, pulling it out of the corner (12066 / 12068), or
one with frame_flags 0x08 → **0x40 / 0x41**; otherwise the block **0x4C**.

## Blocking: states 0x4C / 0x4D

R from standing starts **0x4C** (`state_4C_block`). Each frame it turns toward the opponent (341)
and counts count_timer (+0xB2) up from 0 (capped at 100). It holds at least **5 frames**; after
that, letting go of R, or `match_play_stopped` while it is held, plays the release and stands. A strike that
hits the block puts the blocker in **0x4D** (`state_4D_block_hit`) and back. Steps 5-7 of 0x4C and step 4 of 0x4D are
the **ladder** version (12989 / 12990 / 12991, and it ends when the ladder falls, object flags 0x4000).

## The timed R counter (`strike_counter_check`, 0x8012201C)

Called from `strike_land` for a defender that started blocking less than 3 frames before the hit, or one in
0x32 / 0x33 / 0x35 with a timed R press:

- Not against the defender's own partner, unless the strike's flags have 0x100000 (a thrown object); not on a ladder
  (location 0x08), except that a strike across the ladder top (attacker state 0xB7) gives the ladder
  counter pair **0xBA / 0xBB** (shove / yank).
- The attacker must be in a strike state (7, 8, 0x20, 0x22, 0x23, 0x26, 0x27, 0xBF, 0xCC); all but 0x20,
  0xBF and 0xCC must also be in the same place (location & 0x3C5).
- The attacker's move number picks a counter bit (stored in the defender's +0x7C): 174 / 175 (the far
  weak strike, the **kick**) → 0x01; 186 → 0x02; 188 → 0x04; 190 (lunge) → 0x08; 192 → 0x10; 194 → 0x20;
  196 → 0x40; 198 → 0x80; 200 → 0x100; 202 → 0x200; 219 → 0x400; 107 → 0x800; 108 → 0x1000; 109 → 0x2000;
  73 → 0x4000.
- Then:
  - weapon swings (moves 107-109, bits 0x3800): **0x66 / 0x67**, the weapon counter;
  - moves 73 / 219 (bits 0x4400): **0x86 / 0x87**, a grab out of the counter (grapple_flags 0x4000000, plus
    0x20000 for 219);
  - the kick (0x01): **0x69 / 0x6A, the kick catch**;
  - anything else: **0x64 / 0x65, the R counter** (most wrestlers' move 180 has the follow-up 186, 188 or 190, so the
    counterer strikes back through 0x23 while the attacker sits off balance in 0x33; a few have a throw there that ends
    the exchange). **The counter move mirrors the strike** (read 2026-11-02 in
    `state_64_counter_strike`): bits 0x02-0x200 give the counterer's move **187, 189, 191 ... 203**, one
    above each countered move (186 → 187, 188 → 189 ... 202 → 203), from the attacker's move set; the kick
    bit (0x01) gives 183 or 184 at random, but no strike brings it here (a kick goes to 0x69): `move_chain_check` sets it
    for a move whose follow-up is 183 (record 861, a counter to a strong kick, and some grapple moves: 13 of the named roster have one in slots 6, 21, 41, 46
    or 61); with no bit set, move 180 (181 when `finisher_full_spirit_roll` is non-zero)
    from its own set;
  - an attacker in 0xCC (on the cage): 0xCD / 0xCE with sound 278.

When the defender is attacked from behind (its pose_flags 0x02) the check gives the dodge 0x68 instead
(not from the block 0x4C): for a thrown object (strike_flags 0x100000), for attackers in states 7-8,
0x22-0x23, 0x26-0x27 in the same place, and in 0x20, 0xBF, 0xCC wherever they are. A thrown object that
does not come from behind gives 0x90.

## The kick catch: 0x69 / 0x6A

The blocker holds the leg (0x69 `state_69_catch_holder`), the kicker hops (0x6A). In step 2, before
count_timer runs out, **A starts move 183, B move 184** (state_flags 0x10 gives move 185): the
kick-catch follow-ups. count_timer is 90, or 30 when the held wrestler is in finisher mode, and a press still counts at 0,
so there are 91 or 31 frames. With no input the caught wrestler reverses: the two swap 0x69 / 0x6A (15454 / 15455, move
182). It also does by holding the same button as the holder's press, and not the other, on the frame of that press (not
against 185). The CPU waits a time from its style tables and presses A or B 50 / 50 (AI mode 69).

## L against grapples and runners

- L from standing starts the evade **0x6B** (11877 / 11878). A grapple attempt that reaches a defender
  in 0x6B with count_timer 4 or less (a **5-frame window**) in the same place is **deflected**: 0x6C /
  0x6D, and the grappler is off balance (0x33, about 50 VIs). Against a running grapple the defender
  counters instead: 0x5B with move 90 against 0x5C (`grapples.md`).
- L at a whipped opponent running along the line between you (trait bits 0x700000 only) starts 0x1D;
  L at a dazed opponent (0x32) close by starts 0x97 / 0x98 (spins it round).

## Dives: state 0x79 (`state_79_dive`, first pass 2026-11-02)

From the turnbuckle perch (0x0A) or the ladder (0xB8); the aerial moves off the ropes and the apron (0x73-0x77) have their own
states and share the helpers:

- `dive_aim` picks the landing point against the arena geometry (segment tests; `dive_aim_target` is
  only the test that a dive from a ladder comes down on the table); the diver turns toward it (136 units a frame) and plays the move's parts (`move_anim_id`; 12091 for some).
- In flight `aerial_step` / `aerial_push_apart` move it; `strike_hit_test` runs with the **dive kinds 13, 14
  and 15**; a hit goes through `dive_land_hit`. The target can answer through `dive_counter`: with a
  timed R press, which only counts while dazed, off balance or knocked back (0x32 / 0x33 / 0x35), it stops a dive from in
  front (0x4C step 3) or rolls clear of one from behind (0x68), and a block under 3 frames old stops one from in front; or catch the flyer with a grapple attempt (0x88 / 0x89),
  and the CPU has modes 47 (block a
  dive) and 56 (step away from the corner).
- On a hit the damage is the move's, × **1.25** from a ladder only (dive_flags 0x80; constant 0x80151CB0);
  a target lying down goes to 0x63;
  some dives land straight into a **pin pair 0x44 / 0x45** (a diving cover); the landing steps call
  `move_table_break` (a table under the diver breaks at the animation's frame +0x15).
- On a miss a diver that lands lying takes generic move 25 itself (`special_move_land`), or move 26 when the
  target rolled clear face up from a move with record flag 0x10 (step 6); × 1.25 from a ladder only. Then it
  goes down (0x31) or settles.
- Objects can be knocked by the dive (`object_set_motion`).

## The reaction weight tables (ROM data, read 2026-11-02)

The end of `strike_land`, when nothing special happened to the strike. Health bands from `health_eff`
(0x801468A0: >= 128 band 0, >= 64 band 1, >= 32 band 2, else 3). Each table entry is a pair of per-mille
weights for outcome 0 / 1 (a `rand_pool_next` roll walks them); the strike's own flags then add one to
the outcome for heavy strikes (strike_flags 0x100306). Outcome 0: hit_flags 0x40000 and a knockdown
(0x2D); 1: hit_flags 0x10000 and knocked back (0x35); 2: hit_flags 0x20000 and a knockdown (0x2D); 3:
a plain knockdown (0x2D). Which table (strike_flags: 0x100202 "heavy", 0x04, 0x01 "light", else):

| Defender | heavy, bands 0-3 | 0x04 | light, bands 0-3 | other |
|----------|------------------|------|------------------|-------|
| standing | 900/100, 700/300, 500/500, 350/650 (0x801468E8) | 300/700 | by hits_taken (+0xE3, 1-4, this hit counted; 0x80146898 + 16 x hits): 1: 900/100, 800/200, 700/300, 550/450; 2: 800/200, 700/300, 550/450, 450/550; 3: 700/300, 550/450, 450/550, 400/600; 4: 550/450, 450/550, 400/600, 200/800 | 900/100 |
| running (action_flags 0x20) | 600/400, 500/500, 350/650, 250/750 (0x80146910) | 300/700 | 700/300, 600/400, 500/500, 300/700 (0x80146900) | 200/800 |
| off balance (0x33) | 400/600, 300/700, 200/800, 100/900 (0x80146938) | 0/1000 | 850/150, 700/300, 500/500, 400/600 (0x80146928) | 400/600 |
| dazed (0x32) | 300/700, 200/800, 100/900, 50/950 (0x80146968) | 0/1000 | three outcomes, 6 bytes a band (0x80146950): 850/150/0, 600/300/100, 300/500/200, 200/500/300 | 200/800 |
| any, strike_flags 0x40 | 750/250, 600/400, 350/650, 250/750 (0x80146980) | | | |

Before the tables: a hit move whose copied record byte +0x21 (Wrestler +0x331) is 4 always gives outcome 0
(hit_flags 0x40000); a strike with strike_flags 0x1000000 skips them: outside finisher mode 80% outcome 0
else knocked back, in finisher mode 30% outcome 0, else 85% knocked back, else outcome 2. So a hurt
wrestler (low band) and one that has taken several hits in a row is knocked down by light strikes more
often, and a running or staggered wrestler almost always goes down to a heavy one.

## Hit reactions (names from Andrew's viewer tags)

0x17 knocked onto the ropes and dazed over them; 0x32 dazed on its feet (12557 slapping the daze off;
on the apron 12558 / 12559, hanging on the ropes); 0x33 off
balance, shaking the head (12562 / 12563); 0x2D knocked down (12565 flat, 12579 onto the butt,
slouched); 0x35 knocked back; 0x18 slumped in the corner, then 12060 stumbling out; 0x16
falling as if knocked out (from a run); 0x2E failing to get up (12611-12616, the TKO check).

## Open

- Strike frame windows per move: record bytes 3 / 4 of ROM file 703 (`animation_data.md`); dump them per
  strike move once the converter reads that file.
- Decompiled and trace-checked 2026-11-02 (`games/nomercy/src/nm_strike.cpp`): the hit test, damage and
  spirit, the reactions 0x22 / 0x23 / 0x2D / 0x33 / 0x35 / 0x4C, the slide and the ropes. Later recordings and decomps added the weapon tip, chance_roll kind 6 and the running ground attack; which branches of these no recording has reached is not tracked below function level.
