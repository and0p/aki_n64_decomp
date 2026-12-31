# No Mercy: match types, falls, count-outs, the clock and run-ins

Read from the code (2026-11-02); the guest-referee bit was confirmed in RAM. Names in
`symbols/nomercy/`; World Tour's equivalent is `../../worldtour/docs/match_end.md`. The per-frame order of
these checks is in `frame_loop.md`.

## The rule words

Both are set by the menus before the match; readings come from the functions that test each bit.

**g_match_type (0x80097EC0)** (re-checked 2026-11-02 by scanning every test of each bit in the match
overlay; `match_load` tests nearly all of them while setting up)

| Bit | Meaning (from its users) |
|-----|--------------------------|
| 0x1 - 0x800 | set-up, per slot: 0x1-0x8 CPU-controlled, 0x10-0x80 on team A, 0x100-0x800 the guest referee |
| 0x1000 | **singles**; slots 2 and 3 hold the ringside / run-in allies, each on the side of slot ^ 2 (`ai_decide_in_ring`, `ai_decide_tag`, the lock-up tag checks, mode 143); run-ins with rule 0x200 (`run_in_check`) |
| 0x2000 | tag rules (`wrestler_may_act`, `tag_reach_flags_update`, `illegal_man_may_be_in_ring`, the tag deciders; the partner from 0x8016B92C) |
| 0x4000 | elimination: **Survival** (with rules 0x100000, slot 0's fall ends it) and **Royal Rumble** (`elimination_record`, AI mode 144, the next entrant through 0xA3) |
| 0x8000 | **triple threat** (`wrestler_out_ends_match`, `ai_decide_tag`, `ai_decide_floor`, the HUD panels; its own count-out and time-limit results in `match_result`, shared with elimination as types 0xC000) |
| 0x10000 | cage (`cage_shake_check`, `run_exit_check`, the lock-up's C-right whip into the cage, the camera) |
| 0x20000 | set by the **handicap** style (2 vs 1, with 0x40); it enables `run_in_check`'s `run_in_try(3, 2)` slot-3 entrant, state 0xA3, `match_events` and the start places |
| 0x40000 | **Ironman** (with rules 0x80000) |
| 0x80000 | guest referee (RAM: 0x00081403 in a guest-referee match; the pause menu, camera, HUD) |
| 0x100000 | **Ladder match** (the menu's Ladder category: the prize and ladder objects, `area_change`, crowd weapons without types 14 / 22, the ladder AI `ai_think`) |
| 0x200000 | a time-limit **decision** (the healthier wrestler wins: `match_result`, `match_record_fall`); never set by the menus or the story script (2026-11-02), so unused in the retail game |
| 0x400000 | regen and elimination with the clock (run-ins at half chance; the pause menu, camera) |
| 0x800000 | camera / pause menu only |
| 0x1000000 | **title match**: a title is at stake (`match_rules_build`, title index 0x800AA084 not negative); the ladder match's prize is then the belt (`objects_match_init`); the camera |
| 0x2000000 | the attract-mode **demo**: no pad input, random health and spirit (`match_init_wrestlers`), HUD panels hidden, no end replay (`match_end_start`); any button (`match_frame`) or the time limit (`match_clock_tick`) ends it without a result |
| 0x4000000 | line-ups with falls left (survival / gauntlet: `falls_left`, `elimination_record`, `wrestler_out_ends_match`) |
| 0x8000000 | **headless**: the match runs without being shown (`match_frame`: no opening or closing white fade, pause menu, `match_draw` or music) |
| 0x10000000 - 0x80000000 | no use found |

**g_match_rules (0x800A9950)**

| Bit | Meaning |
|-----|---------|
| 0x01 | TKOs allowed (`move_aftermath_check`'s TKO stagger, `match_end`) |
| 0x02 | rope breaks (pins and holds near the ropes are broken: `state_45_pin_defender`, `state_49_held`) |
| 0x10 | submissions count (a hold's give-up is a fall; also `input_c_left`) |
| 0x20 | pins count (the referee counts: `state_45_pin_defender`, `ai_finisher_check`, `input_c_left`) |
| 0x40 | **no tag rules** (tornado): `wrestler_may_act` lets everyone act, and the CPU's tag checks are skipped |
| 0x200 | run-ins |
| 0x400 | over-the-top elimination: standing or lying on the floor eliminates (end_flags 0x10; `state_01_stand` and `state_31_down` step 2); no whips over the ropes in the ring |
| 0x800 | **bleeding on** (`move_aftermath_check` rolls `chance_roll` kind 4 only with it) |
| 0x1000 | **first blood**: a cut ends the fall (see "Bleeding and first blood"; matches the 2026-12-25 replays) |
| 0x2000 | the CPU does not use C-left on a downed opponent; weapon DQs (`strike_dq_check`) |
| 0x4000 | falls count anywhere (pins and submissions outside the ring), with longer count-out waits for the CPU |
| 0x40000 | an elimination entrant's run-in is played from its start; without it the run-in begins at step 4 (`run_in_check`, `match_init_wrestlers`) |
| 0x80000 | falls are counted (`fall_count_add`) instead of ending the match; the clock counts down |
| 0x100000 | with g_match_type 0x4000, slot 0's fall ends it; also the HUD result text, `wrestler_tick` |
| 0x200000 | no leaving for another area (`area_change` and the drag from `lockup_place_move` refuse), and other scenery files for areas 20-24; set by the story script's matches and some Championship matches (0x801064C4 bit 0) |

## How the menus set them (`match_rules_build`, ovl_c 0x80135EE8)

Read 2026-11-02 in the ovl_c menu overlay (the recomp's `func_80135EE8`; ovl_b's 0x8010D29C is the story
mode's script interpreter, whose "start a match" opcode sets rules 0x200000 and a cage type for one arg).
It clears both words and builds them from the **match category** word 0x800A957C and the **rule option
bytes** 0x800AA045-0x800AA04F, which follow the order of the rule menu's names in ROM file 17524 ("Time
Limit, Count Out, Pin, Submission, TKO, Rope Break, DQ, Bloodshed, Interference, Tag Help Time").

**g_match_type bits 0x1-0x8 are the CPU slots:** bit k is set when slot k has a wrestler but no controller
(0x800A6028[k] ≤ 0 and its pad 0x800A4038[k] ≠ −1); in tag and handicap matches the partner slot copies
its team-mate's bit. (A guest-referee match with two players read 0x00081403: bits 0 and 1.)

**The category word** is written by the menu code at 0x8012D9xx-0x8012DC9C from the selected item id
(34076 on) together with the number of wrestlers (0x800A9582). The low bits are the match style, named by
the Exhibition text in ROM file 17525:

| Category bits | Style | Wrestlers | g_match_type added |
|---------------|-------|-----------|--------------------|
| 0x01 | Single match (1 vs 1) | 2 | 0x1000 (and rules 0x200, interference, unless that option is off) |
| 0x02 | Tag match (2 vs 2) | 4 | 0x20C0 (tag); tag help time option 0x800AA04E; its 6th value ("No Tag") adds rules 0x40 |
| 0x04 | Triple threat (1 vs 1 vs 1) | 3 | 0x8000 |
| 0x08 | Handicap (2 vs 1) | 3 | 0x20040 and rules 0x40 |
| 0x10 | Cage match (1 vs 1) | 2 | 0x11000 |
| 0x20 | **Survival** (Single Play) | | 0x4000 and rules 0x100000 (the player's first fall ends the run) |
| 0x40 + style | **Ladder match** | | 0x100000, plus 0x1000 / 0x20C0 / 0x8000 / 0x20040 by style |
| 0x80 + style | **Guest Referee** (the referee is a 3rd / 4th wrestler: 129 → 3, 132 / 136 → 4) | | 0x80000, plus 0x1400 / 0x8800 / 0x20840 by style |
| 0x100 + style | **Ironman match** | | 0x40000 and rules 0x80000 (falls counted) |
| 0x200 | **Royal Rumble** (4 in the ring; 0x800A958C = 4; the word read 0x20200) | 4 | 0x4000, and rules 0x40000 unless option 0x800AA04F |

The rule options (0 = on unless noted):

| Byte | Menu name | Effect |
|------|-----------|--------|
| 0x800AA045 | Time Limit | index into 0x801500BC → the time-limit byte 0x8009FE6C (none for categories 0x220) |
| 0x800AA046 | Count Out | 0 → 10 counts, 1 → 20 counts, 2 → "Hardcore": no count-out and rules **0x4000** (falls count anywhere); in categories 0x220: 0 → rules 0x400 (over the top), 1 → 0x4000 |
| 0x800AA047 | Pin | rules 0x20 |
| 0x800AA048 | Submission | rules 0x10 |
| 0x800AA049 | TKO | rules 0x01 |
| 0x800AA04A | Rope Break | rules 0x02 |
| 0x800AA04B | DQ | rules 0x2000 |
| 0x800AA04C | Bloodshed | 0 → rules 0x800 (blood); 1 ("First Blood", outside category 0x100) → 0x1800 |
| 0x800AA04D | Interference | with style 0x01, 0 → rules 0x200 |
| 0x800AA04E | Tag Help Time | tag matches; the "No Tag" value → rules 0x40 |

Afterwards, for the game mode returned by `0x801091F0`: mode 8 adds g_match_type 0x400000 and rules 0x200000
/ 0x200 from 0x801064C4; mode 3 copies a line-up byte. **The modes were named in the emulator** (2026-11-02, a headless run driven through the
menus, reading 0x800A957C after choosing each): Multi Play → Royal Rumble 0x20200, King of the Ring 0x01
(a single match), Guest Referee 0x81, Ladder Match 0x41, Ironman Match 0x101; Single Play → Survival
0x20. Exhibition gives the styles 0x01-0x10. (Pay Per View starts with text entry and was not walked.)

## Bleeding and first blood (code 2026-11-03, `move_aftermath_check`, `state_2F_bleeding`)

Seen in `nm_p2_struck_with_ladder_starts_bleeding` (rules 0x833: bleeding on, no first blood), which replays
identically. First blood, a cut without it, and the guest referee's version all match the 2026-12-25 replays
(the random numbers were set there so the blow cuts).

- **When a blow cuts:** at the end of a landed strike or move, with rule 0x800 on, a move whose byte +9 (its bleed
  class) is not 0, a defender whose attribute 2 (bleed trait) is not 0, not the attacker's partner or itself.
  `chance_roll` kind 4 is 1000 / (15 - attribute 2 - move +9 - attacker's spirit / 30) in 1000.
- **Once only, normally:** a wrestler with `bonus_flags` 0x02 (set by the first cut) does not cut again unless first
  blood applies. That flag also changes its health regen and spirit exchanges.
- **The cut:** `tko_flags` 0x02 and state 0x2F. The stagger is 12621 / 12622 (12622 slumped or with pose_flags 0x02), or
  from a move's end pose the pose's animation (0x8014DA98) and then the get-up. The blood on the textures
  (`blood_stamp_apply`) is cosmetic: two texture stamps, the host's job, and the model's flag 0x20.
- **First blood (rule 0x1000):** when both fighters are in the match (`role_flags` 0x10), or the attacker is the guest
  referee (0x04), `tko_flags` also gets 0x80, unless it is a guest-referee match (type 0x80000). Then 0x2F rings the
  bell 2 frames before its end and sets `end_flags` 0xC0 on its last frame, which ends the fall.
- **Guest referee:** the cut only sets misc_flags 0x800 at the end of 0x2F; the referee ends it by holding C-left
  (`input_c_left_held`): `end_flags` 0x200 on the bleeders, then 0xA9.

## How a fall ends (`match_end`, 0x80116CDC)

Each wrestler's `end_flags` (+0x94) says how it lost (or, for 0x100, won). `match_tick` hands
`match_end` each cause in turn, in this order, until one returns non-zero:

| end_flags | Set by | Result code |
|-----------|--------|-------------|
| 0x08 pinned | `referee_count_tick` at three | 0x4000 |
| 0x40 TKO | the TKO check | 0x10000 |
| 0x20 submitted | the ground hold 0x49 | 0x2000 |
| 0x10 out over the top | standing (0x01) or lying (0x31 step 2) on the floor under rules 0x400, while not already out (end_flags 0x01) | 0x80000 |
| 0x100 last one standing (a win) | standing, entered under elimination rules, everyone else out | 0x800 |
| 0x200 guest referee's call | `input_c_left_held` | 0x800000 |
| 0x400 disqualified | `strike_dq_check`, `input_c_left_held` | 0x20000 |
| 0x800 lost the ladder match | the opponent grabbed the prize (0xBD) | 0x40000 |
| 0x1000 the opponent escaped the cage | `state_C5_cage_escape` | 0x2000000 |

end_flags 0x01 / 0x04 are set by `match_record_fall` (0x01 = has lost a fall: such a wrestler leaves the
ring, 0x96 / 0x6E / 0x99).

What happens then:

- **0x800 (last one standing):** the first slot with the flag clears it and is recorded the winner.
- **0x800000 (guest referee's call):** `match_result(0x800000)` and the bell: the whole match ends.
- **0x80000 (over the top / count-out):** waits while a wrestler in play (role_flags 0x10) is on
  its way to the floor, or outside without the flag (unless its next entrant or a run-in is due); records a fall for
  each flagged one, then `match_result` if that decides the match; with elimination rules slot 0's fall ends it
  outright.
- **The rest:** for each loser the flag is saved (+0x90) and cleared; under rules 0x80000 a fall is
  counted (`fall_count_add`; for a DQ the slot in the loser's `dq_victim`, +0x6C) instead; otherwise `wrestler_out_ends_match`
  decides whether the fall ends the match (`match_record_fall` with 0x400, then `match_end_start`, except
  for the cage escape) or play goes on.

## The count-out (`countout_tick`, 0x801166B8)

- On when the option byte 0x800A9462 is not 0: **10 or 20 counts** (table 0x80146568).
- Every frame, in the ring arenas (g_arena < 10): if any wrestler in play is off the ring and apron
  (location & 3 == 0) and `match_play_stopped` allows, the referee counts: **a count every 2 seconds,
  3 seconds once 5 or fewer are left, 4 once fewer than 3 are left**; paused while a pin count runs; the
  count restarts when everyone is back in.
- At 0 with a wrestler still outside: a count-out (the bell; under rules 0x80000 a fall **for each legal man
  still inside** whose opposing side has a legal man outside (so nobody scores when both are out), then the
  count restarts and play goes on; otherwise `match_result(0x80000)`, the same result code as over the top).
- Only legal men (role_flags 0x10) are counted, and only in a ring arena; a pause (`match_play_stopped`) holds
  the count. Decompiled 2026-11-03 from the asm (`games/nomercy/src/nm_frame.cpp`); every tick of the
  2026-12-26 count-out replays is the same, with the 2 and 4-second counts seen.
- In guest-referee matches the count only moves when the guest referee counts (C-left,
  `state_A8_referee_countout`, one count per gesture).

## The clock (`match_clock_tick`)

g_match_minutes / seconds at 30 frames a second. With a time limit (byte 0x8009FE6C → 60 / 5 / 10 / 15 /
30 / 60 / 3 / 1 minutes, 0x80146574) it shows the clock (counting down under rules 0x80000) and at the limit
either only flags the end (the attract demo, g_match_type 0x2000000) or ends the match (`match_result(0x8000)`:
a draw, or decided by falls or health).

## Run-ins

- `run_in_check` (every frame) with g_match_type 0x1000 and rules 0x200: `chance_check(500)` picks the
  order and tries `run_in_try(2, 0)` / `run_in_try(3, 1)`; a second path (types 0x20000 / 0x4000) tries
  slot 3 for side 2 and looks for wrestlers on the floor.
- `run_in_try` brings a run-in into an empty slot (roster_id −1, role_flags 0x02) for a side when its
  condition word allows (0x800AA078[side]: 0 any time; 0x100 | t once the clock reaches t seconds; 0x200
  | n when g_arena is n) and its run-in is **armed**: one per side (bit 0x10 << side in 0x8016B650).
- **The handicap match's run-in (type 0x20000)** (read 2026-11-02): `run_in_check` also tries `run_in_try(3, 2)`
  every frame: slot 3 for side 2, whose condition is the single word 0x800AA07C (not the per-side table);
  `match_init_wrestlers` arms it at the start (0x8016B650 bit 0x40) when that word is non-zero, so the
  ally arrives when the clock reaches its time (0x100 | seconds) or in its arena (0x200 | n); with 0 it is not armed.
- **Elimination / survival line-ups (type 0x4000):** when no one is leaving for another area (misc_flags 0x8000), each
  slot whose wrestler has dropped out (entrant_flags 0x01) and is on the floor (location 0x04), standing or lying (state 0x01 /
  0x31) clears that flag and its end_flags 0x01 and starts **0xA3**: the next member of its line-up
  (`team_member`, `elimination_record`) runs in.
- Arming: **a side's wrestler reaching 0 health** (`wrestler_add_health`: chance_check(500), or 250 under
  type 0x400000), and **each second from minute 10 on** (`match_clock_tick`: chance_check(500), 250 once under
  0x400000).
- The run-in takes the side wrestler's `ally_id` (+0xD8) as its roster id, marks that wrestler's
  entrant_flags 0x08, and starts state 0xA3 at step 13.
- **State 0xA3** (`state_A3_run_in`, first pass 2026-11-02): the entrance title on the HUD and its music
  (clock-timed steps of 30 frames), loads the wrestler (`slot_load_b`, `moveset_unpack`,
  `wrestler_reset`, `move_metrics_measure`, `wrestler_model_set_costume`, the name text), shows the
  model, and gives it **spirit + 100 and `spirit_update` op 5: a run-in arrives in finisher mode**. It
  then runs in from its start point at 1.25 times the doubled walk speed (`walk_speed(w, 8)`), at the ramp's
  height. In a ring arena it slides up into the ring under the ropes (11853) once its z is under 320, or
  ends the run (`anim_pick` 6) on bumping into someone (not under rule 0x400); backstage it ends the run at
  a wall or wrestler, within 400 of its opponent, or when the opponent is 171 or more angle units off its
  line. `move_event` then plays the animation out.

## Special matches

- **Cage:** `cage_shake_check` (cage match, in the ring): C-right, or A / B at an opponent up on the cage
  (location 0x400), starts 0xC8, shaking the wall at the climber. `state_C4_cage_climb`: a mash count of 20 in finisher mode, else 30,
  minus 5 plus rand 0-9 (so **15-24 or 25-34 presses**) for each of **two halves**; the 2026-12-26 replays took 22 and 20, and 32 and 29. SPECIAL only
  shortens it: `Escape Over The Top` wins with 25-30 spirit and no SPECIAL; each loop of the
  climb animation costs 5 spirit; holding d-down 21 frames (or d-down + C-up) climbs back down; with
  meter_flags 0x01 it falls (0xC6). At the top `state_C5_cage_escape` drops to the floor (2.61 a frame until
  y < 218) and gives the opponent end_flags 0x1000. Hanging 0xC6, hit while hanging 0xCA, attacks from
  the top 0xCF, a running B at an opponent up on the cage 0xCB, the cage whip 0xC2 / 0xC3.
  On the wall (location 0x400, y 311 at the bottom to 437 at the top) the d-pad climbs: 5 spirit a step up, 3 a
  step along, 2 a loop at rest, 10 for getting on; at the top or bottom C-up, or 21 frames of the d-pad, goes on.
  A drops the elbow (0xCF), B strikes down (0xCC; R just before it lands catches the leg and yanks the climber
  off, 0xCD / 0xCE, as A from below does while the climber is under y 320). All seen in the 2026-12-26 replays.
- **Ladder:** the prize is object 3, the ladder object 6; ladders are objects (type2 25) climbed with C-up
  (`input_ladder_climb`: a free side, held_obj, ladder_side, state 0xAA). States 0xAA-0xBD: climb, steps,
  top, strikes and shoves across the top, pulling a climber off (0xB4), jumping off (0xB6), knocked off
  (0xB2 / 0xB3), the prize grab 0xBD (end_flags 0x800 for the other).
- **Battle royal / Rumble:** rules 0x400 (over the top), type 0x4000 (elimination, the next entrant through 0xA3), last one standing
  (end_flags 0x100).
- **Guest referee:** the referee slot (role_flags 0x04) calls falls and DQs with C-left (0xA9), counts
  pins (0xA6) and count-outs (0xA8), and checks holds (0xA7). Each C-left is one count or one check: a pin is over
  at the third count, a hold at the third press (two checks, then the call). All of it is seen
  in the replays of 2026-12-25 and 26: the count-out ends at the tenth press, the DQ gives cause 0x20412.
- **Tag:** `tag_reach_flags_update` / `apron_partner_start`, tagging with C-up (`input_tag`; `tag_exchange` puts the partner on the apron in 0x93 and the legal man in 0x94), the
  partner waiting on the apron (0x01, 0x95), the double-team finisher (A+B in a strong grapple). In full below.

## Tag matches (code 2026-11-03, `games/nomercy/src/nm_tag.cpp`)

Tag rules are g_match_type 0x2000 without g_match_rules 0x40 ("No Tag"). The legal man has role_flags 0x10;
role_flags 0x20 picks the team, whose corner is the (+x, +z) one (corner 0 of 0x8014D1A8) for 0x20 and the
(-x, -z) one (corner 2) for the other. CPU tags run in the longer 4-CPU chunks (k0004, k0009-k0011), which replay identical; the first 1,500 frames
had none (`tag_state` counted up for the two legal men, as `tag_rules_check` says).

- **Where a tag can be made from** (`apron_side_ok`): perched on the own corner in the ring (0x0A with dir 0 /
  2 by team), or on the apron in the own team's quarter (|x| and |z| past 20 on the team's side). **Reach**
  (`dist_between`): the two point_120 within **130**.
- **C-up** (`input_tag` → `tag_try_partner`): the legal man in the ring tags a partner who is on its apron
  quarter within reach and either holds its hand out (tag_place_flags 0x08) with the d-pad held toward the
  partner's apron side (0x8014D218 by the partner's ring_zone), or (tag_place_flags 0x10) with both d-pad bits
  toward the own corner held (0x900 for team 0x20, 0x600 for the other). The partner can also tag in: on its
  apron quarter within reach of the legal man standing (0x01) in the ring, from the apron or from the corner
  perch.
- **The tag** (`tag_exchange`): the legal man goes to **0x94** (12924, placed against the partner) and the
  partner to **0x93** (12923 on the apron line facing in; from the corner perch 12926 / 12927 from step 2);
  `tag_in` then moves role_flags 0x10 to the new man (the old one gets tag_place_flags 0x04), restarts its tag timer
  (`tag_state` +0xDC) and stores its health in `tag_health` (+0xDE, compared with health by the CPU's
  tag-out wish), re-picks its opponent (slot ^ 2, or ^ 3 when that one is out or illegal) and points both
  opponents at it. A tag from the corner ends perched there (0x0A, 12092); one from the apron ends standing on it.
- **The illegal man**: he may be in the ring (`illegal_check`, whose tag case is `tag_may_be_in_ring`) while his partner
  is in a hold (partner_action_flags 0xC0, unless the hold has action_flags 0x400), while he may act
  (`wrestler_may_act`: a legal man is outside), or while another illegal man is in the ring with
  tag_place_flags 0x04 and not 0x02 (`may_stay_inside`). Separately, when he may not act and is not on the apron
  at his own corner, `out_of_place_timer` counts, and past its limit `stand_flags_update` sends him into **0x92**: in the ring he walks
  to his own corner (170 angle units off its line) and steps out to the apron (0x6E) at the corner's ring
  wall; on the floor he walks to a point by side and team and climbs up (0x6F, within 10) along that side's
  path. On the apron the partner is in **0x95** (12919, 12920 with the partner down; C-up while the partner is
  in a hold jumps into the ring to help).
- The partner's readiness (`tag_reach_flags_update`, every frame for a wrestler with a partner): tag_place_flags
  **0x08** while it stands (0x01), taunts (0x1B step 1), dodges (0x09) or runs (0x03 before step 4) on the
  apron, or is in 0x95's first two steps: then the legal man tags it with the d-pad toward its side; **0x10**
  when perched in the air on the corner (0x0A with act_flags 0x0A) or in 0x95's later steps: then the d-pad
  must point at the corner.
- `pair_scripted_place` (the placement for 0x94 and many paired states) is in `games/nomercy/src/nm_tag.cpp`.
- **Tables:** three breakable tables (location 0x40 / 0x100 / 0x200, `g_tables_intact`); a move landing
  on one breaks it (`move_table_break`).

## The result (`match_result`, 0x80117438)

Read from the code 2026-11-02 (a first pass: the per-side sums are clear, some stat arrays are not
named yet). It builds two slot lists on the stack (side A and side B; a third stays empty) and ends with
`match_record_fall(winners, losers, code, ...)`; for **a draw** the empty list is passed for both and the
code carries 0x1000. For each slot in play (roster_id not −1, role_flags 0x10)
it adds to its side: health, the count of its wrestlers **outside** (location & 3 == 0), a per-slot score
(0x80159218) and a per-slot statistic (0x8009FDF8). The side comes from a per-slot bit (0x10 << slot,
table 0x8014636C).

- **The guest referee's call (0x800000):** with every legal wrestler flagged (end_flags 0x200), the
  guest referee is recorded as the winner over them (0x810400); otherwise the flagged one loses.
- **Count-out (0x80000):**
  - triple threat (g_match_type 0x8000) and elimination (0x4000): nobody inside → **a draw** (0x81400); one
    inside → he wins (0x80400); more inside → those outside lose and play goes on;
  - type 0x1000: equal numbers outside → **a draw** (0x101400); otherwise the side with more wrestlers
    outside loses;
  - types 0x20000 / 0x2000: both sides with someone outside → **a draw** (0x101400); otherwise the side
    outside loses.
- **Time limit (0x8000):**
  - elimination (type 0x4000), or neither type 0x200000 nor rules 0x80000: **a draw** (0x9400);
  - with rules 0x80000 (falls counted): the sides' scores are compared (sorted for more than two) and the
    higher wins (0x1008400), equal is a draw;
  - type 0x200000 without rules 0x80000: **the healthier wrestler wins** (0x8C00); equal health → the
    higher statistic at 0x8009FDF8; equal again → `chance_check(500)`, **a coin flip**.

Decompiled 2026-11-03 from the asm (`games/nomercy/src/nm_frame.cpp`), which corrects three details: in triple threat
and elimination matches (types 0xC000) side A is the wrestlers **inside** and B those outside, so a
count-out with one wrestler inside gives it the win (0x80400) and with several inside only records the
ones outside as losers (play goes on); both lists of a draw are empty (nobody is recorded as
winner or loser); and with every legal man flagged by the guest referee the referee is recorded over
them (0x810400). The guest referee's call with one beaten fighter is seen in the 2026-12-25 replays (cause 0x810421):
the other fighter wins.

Every triple threat and handicap count-out above is seen in the 2026-12-26 replays (all wrestlers human):
- Triple threat, one outside: cause 0x80040. The loser is no longer legal (`role_flags` 0x10 clear), so
  `illegal_check` keeps him out: C-up at the apron does nothing. Two outside: 0x80461. All three: 0x81400.
- A triple threat pin ends the match at once (0x4421), with the third man neither winner nor loser.
- Handicap: one partner outside loses it for both, also for the one in the ring (0x80534); the lone man outside
  loses to both (0x80643); one from each side is a draw (0x101400).
- Falls count anywhere (rules 0x4032): a pin (0x4421) and a submission (0x2421) on the floor end the match.

So a normal one-fall match that runs out of time is a draw, an ironman / falls-counted match is decided
by the score, and the 0x200000 type (probably a "decision" setting) goes to health, then a coin flip.

## Open

- Decompiled and trace-checked through a singles pin 2026-11-02 (`games/nomercy/src/nm_frame.cpp`): match_end
  (the cause -> code map, saved_end_flags, the loser falls to its pair_other), wrestler_out_ends_match
  (1 in singles: the fall is recorded with 0x400 and match_end_start is called), match_record_fall (the fall
  times 0x8009FE58, the cause word 0x800A10EC with the winner / loser bits 0x8014637C / 0x80146384,
  the health gap 0x80159208 x 100 / 255, the fall count 0x800A8784), match_events, match_tick's
  phases 3 (the event slot 0x801591E8, the end timer) and 4 (a button from frame 91 or frame 271 ends
  it; with an end-of-match replay on offer, frame_bits 0x100, only a button does: the first starts the replay, one while
  it plays ends it; then match flag 0x80 and the results copy to 0x80097FB8). The tag / elimination / multi-fall
  branches and match_result are decompiled since, and recordings run them.
- `match_result`'s words (code 2026-11-02): 0x80159218 is the per-slot **falls won** count (`fall_count_add`:
  a TKO, a count-out under rule 0x80000, a submission, `match_end`); 0x8009FDF8 is the first of three 4 x 4
  u16 tables kept by `stats_count(w, other, table)`: table 0 counts **attacks landed** by w on other and in
  w's own cell (strikes, moves, dives, double teams), table 1 (0x8009FE18) is counted by the receiving or
  countering side (move defenders, counters, reversals, the ground grapple), table 2 (0x8009FE38) by
  `move_event` codes; `match_result` compares each side's own table-0 cell, i.e. attacks landed. Still open:
  the menu names of types 0x200000 / 0x2000 / 0x1000.
- ~~Pay Per View and Smackdown modes' category words~~ (settled 2026-11-02 in the ovl_c IDA build, `py
  tools/ida/nomercy_build_idb.py --overlay c`): the **game mode** byte is 0x800A9578 (`0x801091F0` returns it),
  set when a menu screen (0x8015B9E0) is entered by `0x8010DAF8`: screen 1026 -> 0, 1028 -> 1 (Royal Rumble:
  0x8012D918's items 34082-34084 give 0x20200 / 0x10200 / 0x40200), 1032 -> 3 (King of the Ring, the
  line-up byte), 1037 -> 4 (Guest Referee), 1038 -> 5, 1039 -> 6, 1027 -> 7 (Survival, category 0x20),
  1036 -> 8 (Championship, the story: g_match_type 0x400000 and rules 0x200000, the script opcode in ovl_b
  adds the rest), 1031 -> 10, 1043 -> 15 (16 entrants), 1120 -> 2 (**Pay Per View**). Pay Per View builds
  its card as 34-byte entries at 0x800BD5A8 (wrestlers at +2, kinds at +10, the match kind at +14) and
  `0x8013AA48` sets the category word from the kind through the table at 0x8014FFAC: 0 single 0x01, 1 tag
  0x02, 2 Royal Rumble 0x20200 (40 entrants), 3 triple threat 0x04, 4 handicap 0x08, 5 cage 0x10, 6-9
  ladder 0x41 / 0x42 / 0x44 / 0x48, 10-12 guest referee 0x81 / 0x84 / 0x88, 13-16 ironman 0x101 / 0x102 /
  0x104 / 0x108. The Smackdown Mall is the shop, not a match mode. The mode order in the help text (ROM
  file 17525): Exhibition, Royal Rumble, Pay Per View, King of the Ring, Guest Referee, Ladder, Ironman,
  Championship, Survival, Smackdown Mall, Options. Still open: the exact menu screens behind modes 5 / 6 /
  10 / 15. ~~The menu names of types 0x200000 / 0x2000 / 0x1000~~: 0x1000 is every single-wrestler style
  (Single, and the ladder / guest referee / ironman singles) and 0x2000 every tag style, from
  `match_rules_build`'s category table above; **g_match_type 0x200000 is set by nothing**: neither ovl_c (the
  menus) nor ovl_b (the story script, which sets only g_match_rules = 0x200000, the rule against leaving for another
  area) writes it, so the time-limit decision path in `match_result` is dead code in the retail game (ovl_b and
  ovl_c IDA builds, 2026-11-02).
