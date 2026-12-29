# Annotation review: the Prone AI code and nm_wrestler.cpp (2026-12-21)

75 No Mercy functions were checked against their machine code and against recorded calls from the
replays: names, prototypes, descriptions, comments, constants and the C++ itself. This lists every mistake
found, what was renamed, and what is still open. Other text here uses the names as they were at the time
of the review; the renames are in the table below.

## Result

- **No behaviour difference.** The C++ matched the machine code in all 75 functions.
- **115 findings in 46 functions**, all in names, descriptions, comments or data notes. A second reviewer tried to
  disprove each one and confirmed all 115.
- **104 edits applied** (two findings on the same enum became one edit), **10 renames proposed, 8 made**.
- The compiled code of all five games is the same before and after (`codegen_diff.py`, run with this Mac's
  compiler flags).
- Nearly all of these functions were already marked `confirmed`. That status was right about the C++ but not about
  the prose: descriptions carried over from another game, or written before the code was fully read, were
  the usual source.

## How it was done

`tools/decomp/dj_batches.py` groups the functions by where the replays run them, `dj_evidence.py` records real
calls from instruction traces, and `dj_packets.py` puts each function's symbol entry, C++, machine code and
calls on one page. The two batches were the functions only the Prone replays run (50, nearly all
`nm_ai.cpp`) and the ones most replays run in `nm_wrestler.cpp` (25). Blocks no replay runs were checked from
the machine code alone.

## Mistakes that keep coming up

| Mistake | Examples |
|---|---|
| Sides swapped: the one carrying or holding for the one carried or held | `ai_focus_switch_check`, `ai_tag_help_check`, `ai_tag_reach` |
| A test described backwards | `state_move_step`, `match_play_stopped`, `ai_focus_switch_check`, `ai_mode_41_approach` |
| Match type 0x1000 called "team play"; it is Singles, with ringside or run-in allies in slots 2 and 3 | `ai_tag_reach_check`, `ai_teammate_slot`, `ai_focus_switch_check` |
| Wrong chance: `chance_check` is out of 1000, so `chance_check(50)` is 5%, not half | `ai_mode_32_wait`, the `down_list` enum |
| Wrong table address | `ai_pick_strike_move` (0x80145C74, not 0x80145C54), `ai_vs_runner_armed` |
| "Grapple" for a running attack or a strike | `ai_decide_standing`, `ai_pick_strike_move` |

## Renames made

Applied to the code, symbol files and docs of every game that uses the name; `provenance/` logs keep the old
one. Only No Mercy's ROM was at hand, so the other games were checked in their C++, not their machine code.

| Old | New | Why | Games |
|---|---|---|---|
| `match_can_interrupt` | `match_play_stopped` | returns 1 while play is stopped, 0 in normal play | No Mercy, Revenge, WM2000, VPW2 (World Tour only mentions it) |
| `ai_pick_grapple_move` | `ai_pick_strike_move` | all eight No Mercy lists hold strikes (moves 172-204); WM2000 and VPW2 use the same kinds in the same modes, but their lists were not read | No Mercy, WM2000, VPW2 |
| `ai_mode_119_keep_running`, `KeepRunning` | `ai_mode_119_stop_run`, `StopRun` | the d-pad press sends the run to its stop step | No Mercy; VPW2 as mode 132 |
| `g_cpu_flags` | `g_human_flags` | 1 for a slot the CPU does not control | No Mercy (the others only mention it) |
| `ai_decide_special` | `ai_decide_vs_opponent_down` | the decision against a downed opponent, with or without SPECIAL | No Mercy, WM2000, VPW2 |
| `ai_decide_vs_down` | `ai_decide_at_distance` | the decision beyond 200, whether or not the opponent is down | No Mercy, WM2000, VPW2 |
| `ai_tag_partner_check` | `ai_focus_switch_check` | decides whether to switch focus, in every match type | No Mercy, WM2000, VPW2 |
| `CircleInRing` | `LockupWalkToRing` | only set in a lock-up outside the ring; walks it toward the ring | No Mercy (103), WM2000 (97), VPW2 (114) |

`ai_decide_vs_down_b`, `_far` and `_near` keep their names. In the `AiSituation` enum, five values were renamed
as part of the edits: `HIT_28_61` -> `GROUND_ATTACK` (9), `RUNNING_C` / `RUNNING_D` -> `WHIPPED_TO_CORNER` /
`WHIPPED_TO_CORNER_STRONG` (30, 31), `APRON_GRAPPLE` -> `REAR_LIFTING` (39), `TURNBUCKLE` -> `CAGE_TOP` (60).

## Renames not made

| Name | Proposed | Why not |
|---|---|---|
| `ai_tag_reach` (and `ai_tag_reach_check`) | `ai_help_partner_in_hold` | one of its paths really is a walk to tag |
| `tag_rules_check` | `tag_timer_tick` | it only counts the legal man's time in, but the name was chosen on 2026-12-10 over `tag_time_tick` |

## What was corrected, function by function

### The Prone batch

| Function | File | What was wrong |
|---|---|---|
| `ai_update` | src/nm_ai.cpp | The test is opponent != partner: its opponent is not its own partner. It does not require a partner (one whose partner is its own slot passes). Where-class 0x10B is ring/ring, ring/apron, apron/ring or the catch-all 0x100; the apron cases are left out and nothing tests nearness. |
|  | src/nm_ai.cpp | flags_e9 0x01 is RingsideAlly in the enum and in the C++ just below; 'CPU-limited' is an old reading. The flag tested is the CPU's own, not the opponent's, which the sentence leaves open. |
|  | symbols/match.toml | Reversed: the timer counts frames in state 0x03 (without flags86 0x28) or 0x04 under any mode, and at 151 it sets mode 0. It does not limit mode 0. The same desc says it correctly later (+0x5C). |
|  | src/nm_ai.cpp | The only place that sets 0xA5 is the settle state (0x30) for end pose 12, after a move or animation ended in that pose. Nothing found says it is a get-up. |
|  | symbols/types.h | In type 0x1000 (Singles) that holds only for a wrestler whose ally slot is a run-in, and in cage and guest-referee matches. The slot 2-3 allies have partner = slot & 1, and a main wrestler with a ringside ally has slot \| 2. |
| `ai_choose_mode` | symbols/match.toml | This contradicts the machine code and the desc's own later 'Corrections'. The count runs only for flags_e9 0x01, and it takes the first of two fixed slots (!(slot & 1), then \| 2) whose opponent is the CPU and which is within 120, not the nearest. |
|  | symbols/match.toml | Stale names. Where-classes 0x2000 / 0x4000 / 0x8000 are the cage wall (location 0x400) and the functions are ai_decide_vs_cage_wall, ai_decide_cage_wall_vs_ring and ai_decide_both_cage_wall; sub_800FCAFC is ai_objects_near. |
|  | symbols/match.toml | 'Its' reads as the CPU's. The end_flags tested are the opponent's, and ai_one_fall_left must also hold (two out, the CPU not one of them). |
|  | src/nm_ai.cpp | It is not the same: this branch has no hurt-state count, focus flags or search for an attacker. It only runs ai_decide_ring_simple in ring arenas, or C-right elsewhere when its opponent is its partner. flags_e9 0x02 is a run-in slot (RunIn), not a 'line-up' wrestler (line-ups are match type 0x4000000). |
|  | src/nm_ai.cpp | The range also covers standing opponents: 16 dazed, 17 knocked back and 18 off balance (20 is slumped in the corner or held upside down). Only 15 and 19 are lying. |
| `ai_decide_in_ring` | src/nm_ai.cpp | Situation 30 is an opponent running from a whip into the corner (flags86 Whipped and ToCorner, not a strong whip); a rope rebound is 4. Situation 38 is state 0x82, being carried, not on the ropes; ai_decide_ropes answers it with mode 67 RunAtCarriedOpponent. So the name ai_decide_ropes and its header (nm_ai.cpp:3438) are wrong in the same way. 40, called 'carried' here, is state 0x80, lifted from behind. |
|  | symbols/bulk.toml | Same misreading as the C++ header: 30 is whipped into the corner, 38 is being carried (state 0x82), 40 is lifted from behind (state 0x80). |
|  | src/nm_ai.cpp | Mode 36 (LeaveRingThroughRopes) takes the CPU out of the ring toward the opponent's side. It does not knock the opponent off the apron. |
|  | src/nm_ai.cpp | The two branches are merged wrongly. The teammate branch tests that the teammate is in the ring but never the shared place, and for another target it measures to the teammate. Only the any-wrestler branch tests the shared place and measures to the target, and it does not test the ring. 'Team' for type 0x1000 is also wrong: that is Singles, where slot ^ 2 is the ringside or run-in ally. |
|  | symbols/ai.toml | 30 / 31 are an opponent whipped into the corner (normal / strong whip), not plain runs. 60 is state 0xC4, climbing over the cage top, not the turnbuckle (the perch is 25). / Three AiSituation names do not fit the states that give them: 9 is the wrestler attacking a man on the ground, not being hit; 39 is the rear-lift attacker; 60 is climbing over the cage top. |
| `ai_decide_standing` | src/nm_ai.cpp | flags80 0x01 is Busy (in an action that is not free), not a rope bounce. The C++ itself uses flags80::Busy. 'bouncing' on lines 584 and 586 is the same error. |
|  | src/nm_ai.cpp | As line 574: flags80 0x01 is Busy. |
|  | src/nm_ai.cpp | As line 574: flags80 0x01 is Busy. |
|  | symbols/bulk.toml | The flag is flags80 0x01 Busy, not a bounce. |
|  | src/nm_ai.cpp | ai_try_running_attack sets mode 10 or 3, a run with a planned running attack; it is not the grapple. 'the grapple roll' on lines 590-591 refers to the same roll. |
| `ai_decide_engage_chance` | symbols/bulk.toml | The x1.5 applies when the opponent is not facing the CPU. The C++ comment has it right. |
| `ai_vs_runner_armed` | symbols/bulk.toml | The table is 0x801453CC, which is g_ai_mode_tables (0x80145298) + 308. The offset 216 is relative to 0x801452F4. |
| `ai_tag_partner_check` | src/nm_ai.cpp | Inverted: it switches when some other wrestler (not itself, not its opponent) is also finished, or is within 160. The C++ code is right. |
|  | symbols/bulk.toml | Same inversion as the C++ comment. |
|  | src/nm_ai.cpp | 0x80 and 0x82 are the lifted / carried side (RearLiftDefender, CarryDefender); the carriers are 0x7F and 0x81. The first such wrestler decides: if it is the CPU, its opponent or its partner the function returns 0 at once. |
|  | symbols/bulk.toml | Same as the C++ comment: these are the carried side. |
|  | src/nm_ai.cpp | Distances are never compared. The loop stops at the first slot in order 0-3 that gives a non-zero chance. |
|  | symbols/bulk.toml | Same as the C++ comment: first by slot, not nearest. |
|  | src/nm_ai.cpp | Type 0x1000 is match_type::Singles, one-on-one with ringside or run-in allies in slots 2-3. Tag is 0x2000. The desc has the same words, as does ai_teammate_slot's comment (nm_ai.cpp:527). |
|  | symbols/bulk.toml | As the C++ comment: 0x1000 is Singles. |
|  | src/nm_ai.cpp | The test is 'not on the floor', so the apron and the other places count too. |
| `ai_tag_help_check` | src/nm_ai.cpp | The tested states are the carried side: the function gives up while the opponent is itself being lifted or carried, not while it carries someone. |
|  | symbols/bulk.toml | The tested states are the carried side: the function gives up while the opponent is itself being lifted or carried, not while it carries someone. |
| `ai_tag_reach_check` | src/nm_ai.cpp | Type 0x1000 is the one-on-one style, not team play. The branch lets a ringside ally or run-in man use the team-mate helper in a singles match. |
|  | symbols/bulk.toml | Type 0x1000 is the one-on-one style, not team play. The branch lets a ringside ally or run-in man use the team-mate helper in a singles match. |
|  | src/nm_ai.cpp | Same mislabel in ai_teammate_slot (shown with packet 24): 0x1000 is Singles and slot ^ 2 is the ringside ally or run-in slot of that side. |
| `ai_tag_reach` | src/nm_ai.cpp | flags80 0x40 is the side applying the hold. This branch is the partner being held and the opponent doing the holding; "held 0x40" says the reverse. |
|  | symbols/bulk.toml | flags80 0x40 is the side applying the hold. This branch is the partner being held and the opponent doing the holding; "held 0x40" says the reverse. |
| `ai_decide_close_b` | symbols/bulk.toml | Only one skill roll is made per call. The perceived distance selects the table: +1136 within 160, +1116 beyond, so it is not only the close case. The C++ comment has it right. |
| `ai_decide_vs_down` | symbols/bulk.toml | The two outcomes are swapped. 75% is ai_try_running_attack(1), the rest is the plain run (40), as the C++ and its comment say. docs/ai.md:381 has the same reversal. |
|  | docs/ai.md | Same reversal in the doc. |
|  | symbols/bulk.toml | Mode 39 walks to the opponent round walls. It was renamed from FetchWeapon on 2026-12-09 because nothing in it reads a weapon; this text was left behind. docs/ai.md:385 (also 170, 399, 609, 679, 758) and docs/README.md:198 still say it. |
|  | src/nm_ai.cpp | Only SPECIAL (0x02) and finisher mode (0x04) count. The third meter mode, spirit empty (flags_ee 0x01), does not take this branch. |
| `ai_decide_special` | symbols/bulk.toml | The function is the decision against a downed opponent (situation 15) and has no finisher-mode or SPECIAL precondition. ai_finisher_check is called when flags8c has 0x04 outside ladder matches; the 49 / 113 / 55 rolls run only when NOT in finisher mode, and the usual end is ai_decide_move_list. |
|  | src/nm_ai.cpp | Mode 113 is gated on type 0x1000, the one-on-one style (Singles), not team play. |
|  | src/nm_ai.cpp | flags8c 0x04 is GrappleFinisher (the current move is 70 or 81). The finish plan is a separate byte, A_AI_FINISH_PLAN, which the same function tests later as "the plan". |
| `ai_decide_move_list` | symbols/enums.toml | The trait list is taken when chance_check(400) succeeds, about 40% of the time; the random list is the 60% case. The function comment (40%) is right, the down_list enum desc is not. |
|  | src/nm_ai.cpp | attrs +0x3C 0x400 is the has-move bit for move 262, a turnbuckle dive (states 0x7B), not a ground special. That is why the same step checks 262 as a favourite and sets mode 65, run to the corner and climb. |
| `ai_third_party_active` | src/nm_ai.cpp | None of the listed states is a run-in or a tag. They are the turnbuckle perch, ground attacks, and apron, rope and turnbuckle dives: a third wrestler already attacking the opponent. |
|  | symbols/bulk.toml | None of the listed states is a run-in or a tag. They are the turnbuckle perch, ground attacks, and apron, rope and turnbuckle dives: a third wrestler already attacking the opponent. |
| `ai_objects_near` | symbols/bulk.toml | The desc of its callee objects_near (0x80142CB4) starts with a fragment of another function's text. |
| `ai_pick_mode_weighted` | symbols/bulk.toml | The tables start lower than that: callers pass 0x801452F4 and 0x80145330. |
|  | src/nm_ai.cpp | The code accepts a -1 terminator, but the lists end with threshold 1000 and have no -1, as the symbol desc says. |
| `ring_quadrant` | symbols/bulk.toml | It reads point_120, the body centre, not joint 0. types.h describes +0x120 as the midpoint of model joint 1 and another point; joints[] starts at +0x12C. |
| `ai_faced_by` | symbols/bulk.toml | The first sentence says it returns an angle; it returns a 0 / 1 test, and it is about b facing a, not a facing b. |
| `ai_perceive` | symbols/match.toml | 45% ignores the cap the same description states. With ai_update_perception's caps (0.1-0.3) no reading is off by more than 5-15% at any skill. games/nomercy/docs/ai.md line 41 repeats the 45%. |
| `ai_mode_1_engage` | symbols/ai.toml | The order is reversed: A is pressed first and unconditionally, and the skill roll and reactions come only afterwards, once it stands again. When there is no reaction it goes to mode 0; it does not press A. |
| `ai_mode_6_strike` | symbols/ai.toml | Situation 20 is the corner slump / held upside down, not a carried opponent (that is 38). R applies only when holding a weapon, and the unarmed case always uses the move list (kind 0 by default), not plain B. |
|  | symbols/ai.toml | A / L 50 / 50 is only for situation 11. Against 1 and 14 it presses nothing and sets mode 1. The where test also accepts both on the floor (0x100), not only the ring. |
|  | src/nm_ai.cpp | Mask 0xE0FE is not 'outside the ring'. It leaves out 0x100 (both on the floor, or backstage), where the CPU uses the weapon test and the move list as in the ring; and it includes 0x02 / 0x04 / 0x2000, where the CPU itself is in the ring. |
| `ai_pick_grapple_move` | symbols/bulk.toml | The moves are strikes, not grapple moves; kind 0 exists and is the one ai_mode_6_strike uses; the first list is at 0x80145C74, not 0x80145C54. |
|  | src/nm_ai.cpp | The strike lists start at 0x80145C74. 0x80145C54 is another table (d-pad bits then side numbers, passed to ai_line_up_side), and nothing uses this constant. The header comment at line 1224 has the same wrong address. |
|  | src/nm_ai.cpp | The first list is at 0x80145C74; 0x80145C54 is a different table. |
| `ai_mode_25_lockup_choose` | symbols/ai.toml | The tables are at 0x80145D84 and 0x80145D90 and are indexed by the size class, attrs +0x15 / 3, not a style. |
|  | src/nm_ai.cpp | Situation 32 is not a grapple attempt (that is 11). It is the attacker's push in a lock-up across the ropes. |
|  | src/nm_ai.cpp | The plan's special is not an alternative to the wait being over. It is tried only once the wait is over, and when it acts the choices listed below are skipped. |
|  | src/nm_ai.cpp | The test is not whether the specials are ruled out: the 20% L happens when the wrestler has both the front (0x01) and rear (0x02) specials, or neither, and is skipped when it has exactly one of them. The local `ruled_out` has the same wrong sense. |
|  | src/nm_ai.cpp | Flag 0x10, which mode 25 and ai_lockup_* branch on, is also set when only the CPU has the trait and is in finisher mode. The comment of ai_update_perception already says so. |
| `ai_lockup_move_list` | symbols/bulk.toml | flags78 0x100 is CornerSlumped, a grapple on an opponent slumped in the corner, not a staggered one. The same description later says '2 in the corner'. |
|  | symbols/bulk.toml | Same: these are the corner lists. |
| `ai_mode_32_wait` | symbols/ai.toml | The roll is chance_check(50), and chance_check counts in thousandths: 5%, not half. |
|  | src/nm_ai.cpp | The roll is chance_check(50), 5%, not half. |
|  | src/nm_ai.cpp | ai_try_running_attack does not try a grapple. It starts a run with a planned attack (mode 10) or a run-in (mode 3); it was renamed from ai_try_grapple because the old name did not match. |
| `ai_mode_40_run` | symbols/ai.toml | 3840 = 0x0F00 is the d-pad, not the C buttons (0x000F). |
|  | src/nm_ai.cpp | A newly pressed d-pad during a run stops the run itself, not its steering. |
| `ai_mode_119_keep_running` | src/nm_ai.cpp | Pressing the d-pad ends the run (see the name finding). |
|  | symbols/ai.toml | +0x0E is the pressed field, not held, and in a rebound nothing is written to the pad: only the mode is kept. |
| `ai_mode_41_approach` | symbols/ai.toml | The distance test is reversed: it acts when farther than 170, not when close. 0x101 also covers both outside the ring, and the callee starts a running attack, not a grapple. |
|  | src/nm_ai.cpp | The callee is ai_try_running_attack (mode 10 or 3, a run with an attack), not a grapple. |
| `ai_mode_45_back_off` | symbols/ai.toml | The turn is not by chance, only its side is; and the condition is that the way back points away from the ring centre, not 'the same way'. |
| `state_29_break_up` | src/nm_strike.cpp | flags_e9 0x04 is tested on the wrestler's opponent (ctx->rec_a), the guest referee. stay_flags 0x05 on the wrestler hit does not mean staying down: 0x01 is set by a referee counting a pin (0xA6) and 0x04 by the guest referee at a hold (0xA7). The mark is state_counter 0x04, the referee chased off. |
|  | symbols/states.toml | flags_e9 0x04 is tested on the wrestler's opponent (ctx->rec_a), the guest referee. stay_flags 0x05 on the wrestler hit does not mean staying down: 0x01 is set by a referee counting a pin (0xA6) and 0x04 by the guest referee at a hold (0xA7). The mark is state_counter 0x04, the referee chased off. |
|  | src/nm_strike.cpp | The carrier does not get a new carried wrestler. Its pair_other is set to the striker's slot, and state_81_carry then takes damage from that wrestler; the carried slot is kept separately at 0x80159280. |
|  | symbols/states.toml | The carrier does not get a new carried wrestler. Its pair_other is set to the striker's slot, and state_81_carry then takes damage from that wrestler; the carried slot is kept separately at 0x80159280. |
|  | symbols/states.toml | A recording does reach it now, so the note is out of date. The recorded calls agree with the C++. |
| `music_select` | symbols/bulk.toml | A recording does reach it now, so the note is out of date. The recorded calls agree with the C++. |

### nm_wrestler.cpp

| Function | File | What was wrong |
|---|---|---|
| `state_move_step` | symbols/bulk.toml | The animation test is inverted: flags8a 0x2000 is set while the animation has NOT passed +0x2F9, and that case returns without any push. The 0x8000000 case is also gated by 0x4000000 being clear. |
|  | src/nm_wrestler.cpp | Same inversion in the header comment. '(no push)' is also true only of the opponent-state case: the lying and 0x8000000 cases set the bit and still push. |
|  | src/nm_wrestler.cpp | The zone bit read is not that of a leader: it is the zone of whichever wrestler is on the apron (flags78 0x200 the defender, else 0x400 the attacker), for both states. |
| `wrestler_tick` | symbols/from_revenge.toml | The toggle limits are wrong. With A_CPU_TOGGLE_UNLOCK bit 0 clear, 0x400000 (Championship) blocks it for everyone under 0x1000 instead of allowing it; elimination is blocked only with g_match_type 0x600000 or rule 0x100000; the other blocked types are 0x3A000 = tag, triple threat, cage, handicap. Ladder (0x100000) is not tested. |
|  | symbols/globals.toml | The values are 1-4 / 0 only between match_load and match_init_wrestlers, which then subtracts 1 in place. While wrestler_tick reads it, it is a 0-based index into g_pads (0 is the first pad, not 'none'). |
|  | symbols/globals.toml | 0x1000 is Singles, not team; and 0x3A000 (tag, triple threat, cage, handicap) is the set that contains the team types. docs/frame_loop.md:91 has the same 'team matches (type 0x1000)'. |
|  | symbols/types.h | Stale: 0x02 is 'already updated this frame', set by wrestler_tick itself (and by the pair setters, so the partner is not ticked again); nothing means 'in the match'. 0x04 marks only the pair's leader, and 0x01 is confirmed as run again. Contradicts enums.toml flags88. |
| `match_can_interrupt` | symbols/bulk.toml | The sense is reversed: the function returns 1 when any of the listed conditions holds (play is stopped) and 0 when none does. The desc lists 'none of these' as the condition for true. |
| `wrestler_joints_update` | src/nm_wrestler.cpp | No offset is involved: point_120 is the midpoint of two posed world points, joint 1 (joint[0]) and node 22 (joint[21]). The symbol desc and the inline comment have it right. |
|  | symbols/types.h | +0xAA8 is the start of joint record 22 (its rot), not the point read. The point is that record's pt_a_world at +0xAFC. |
| `wrestler_update` | symbols/types.h | in_0e is not a release flag: it is held_prev, the buttons held the frame before, whether or not they are still held. |
|  | symbols/types.h | in_0c is pressed2 (newly pressed this frame or the frame before), not the same as in_0a, which is held2 (held this frame or the frame before). |
| `airborne_fall_step` | src/nm_wrestler.cpp | No turnbuckle case exists in the decompiled code: flags8a 0x8000 and fall_vy / fall_accel are set in one place only, when a table breaks under the wrestlers on it. enums.toml names the bit FallingThroughTable. |
| `spirit_update` | symbols/match.toml | Op 3 shortens only SPECIAL and finisher mode; the empty mode (flags_ee 0x01), which this desc also calls a mode, is not touched. |
| `hits_taken_decay` | symbols/types.h | The function does not lower the count step by step; it clears it to 0 once 60 frames pass without a strike landing. |
| `pose_lying_set_flags` | symbols/bulk.toml | The two line references are stale: the calls that use the result are now at nm_aerial.cpp:493 and nm_down.cpp:278. Function names do not go stale. |
| `idle_timer` | symbols/bulk.toml | Not idleness: idle_flags 0x01 is OutOfPlace (a wrestler that may not act and is not on the apron at its own corner), and it is counted whatever the wrestler is doing. The name has the same problem (out_of_place_timer would fit), as do idle_count and idle_flags. |
| `tag_rules_check` | symbols/types.h | The field is not a state but a frame count: the time since this legal man came in. |

No mistakes were found in: `ai_floor_timer`, `ai_mode_history_push`, `ai_chance_by_opp_health`, `ai_decide_tag`, `ai_tag_position`, `ai_try_pick_up`, `ai_wants_tag_out`, `ai_set_mode`, `ai_set_mode_if_new`, `ai_update_perception`, `ai_mode_0_think`, `ai_mode_19_pick_up`, `ai_mode_26_lockup_press_move`, `ai_mode_55_wait_long`, `angle_dir8`, `dir8_to`, `wrestler_set_state`, `wrestler_set_state_now`, `wrestler_set_state_free`, `wrestler_set_state_free_now`, `wrestler_unpair`, `wrestler_turn_toward`, `hit_flash`, `run_in_fresh_clear`, `state_move_step_auto`, `anim_end_location`, `pose_lying`, `input_remap`, `input_history_push`.

## Second pass: the same mistakes elsewhere

The reviewers had noticed the same kinds of mistake outside their 75 functions. Each was checked in the C++
on 2026-12-21; only comments, descriptions and docs changed.

| Was | Is | Where |
|---|---|---|
| "team play" for match type 0x1000 | singles, with ringside or run-in allies in slots 2 and 3 | `nm_ai.cpp` (modes 15, 111, 112, the lying and apron deciders), `nm_pause.cpp`, `nm_hud_panels.cpp`, `bulk.toml`, `docs/match_rules.md`, `docs/shared_addresses.md` |
| "in tag matches" for the 5% special move (113) | in singles | `docs/ai.md` |
| types 0x28000 "tag / handicap", 0x8000 "a tag variant" | triple threat / handicap, triple threat | `nm_hud_panels.cpp`, `docs/match_rules.md` |
| match type bits 0x1-0x8 "human players" | the CPU slots | `docs/match_rules.md` |
| the Z + C toggle limited in "team matches" | the actual conditions per match type | `docs/frame_loop.md` |
| mode 39 "fetch a weapon" | walk to the opponent round walls, taking the ring steps on the way | `docs/ai.md`, `docs/README.md`, `match.toml` |
| `ai_try_running_attack` "tries a grapple" | runs in for a strike (mode 10) or, with the running-grapple trait, sometimes the running grapple (mode 3) | `nm_ai.cpp`, `docs/ai.md` |
| "ground special" | the turnbuckle dives 262 and 257 | `nm_ai.cpp`, `bulk.toml` |
| `ai_tag_extra` "not carrying" | not being lifted from behind or carried | `nm_ai.cpp`, `bulk.toml` |
| `ai_decide_ropes`: an opponent "on the ropes" | an opponent being carried | `nm_ai.cpp`, `bulk.toml` |
| perception "off by up to 45%" | at most 5%, 10% or 15%, because every read is capped | `docs/ai.md` |
| lock-up: a 20% roll "tries the finisher path" | the 20% roll presses L, the side switch | `docs/ai.md` |
| mode 41: "a grapple at 40% when close" | a running attack at 40% from beyond 170 | `docs/ai.md` |
| table 0x80145794 "vs a downed opponent" | beyond 200, when nothing else was chosen | `docs/ai.md` |
| table 0x801452EC by health / 100 | by health / 50 | `docs/ai.md` |
| `stay_flags` 0x05 "staying down" or "pinning" | a guest referee counting or at a hold | `types.h`, `from_revenge.toml`, `nm_strike.cpp`, `nm_grapple.cpp`, `docs/strikes.md` |
| state 0xA7 "staying down" | the guest referee at a hold | `docs/pins_and_holds.md` |
| `g_last_anim`: the animation before the last `wrestler_set_anim` | the one that call asked for | `nm_state.h` |

One item was not a mistake: the "failed 20% roll" in `docs/ai.md` (the in-ring decider, an opponent on the apron)
matches the code. The line that was wrong is the lock-up one above.

**`decomp_status.py`** now skips the menu-side overlays (`nm_ovla_*`, `nm_ovlc_*`), which load at the match
overlay's addresses, and `static_checks.py` does the same. `model_animate`, `wrestler_health_low` and
`state_0D_shove` went from "partial" to "full": their guards were already gone.

## Three more renames, checked per game

Several mistakes above came from carrying a description from one game to the next, so these were checked in each
game's own C++ before the name was changed there. Only No Mercy's ROM was at hand, so the other games' machine code
was not read.

| Old | New | Games | What was checked in each |
|---|---|---|---|
| `ai_decide_ropes` | `ai_decide_vs_carried` | No Mercy, WM2000, VPW2 | every caller tests one situation (38 / 30 / 43), and `ai_situation` gives it only for the state of being carried on the shoulders (0x82 / 0x8D / 0x8B) |
| `idle_timer` | `out_of_place_timer` | Revenge, WM2000, No Mercy, VPW2 | it counts only while the `OutOfPlace` bit is set, and `stand_flags_update` sets that bit only for a man who may not act and is not at his own corner |
| `idle_count` | `out_of_place_count` | No Mercy, VPW2 | the field that timer counts in; Revenge, WM2000 and World Tour use a table per slot instead |
| `lying_timer` | `out_of_place_timer` | World Tour | same behaviour as Revenge's: counts only while `OutOfPlace` is set, and from 211 frames sets `OutOfPlaceTooLong` |
| `idle_check` | `tag_may_be_in_ring` | Revenge, WM2000, No Mercy, VPW2 | `illegal_check` calls it as its tag case, and WM2000's `ai_tag_help_check` reads it too. The old comments said `stand_flags_update` calls it to send a man back; it does not, in any of the four |
| `idle_flags` | `tag_place_flags` | WM2000, No Mercy, VPW2 | all five bits are set only in tag matches: `wrestler_may_act` answers yes in any other type, and the reach bits test for one. Revenge and World Tour keep theirs in `flags_hi` and `frame_flags2` |
| `ai_grapple_try_chance` | `ai_running_attack_chance` | No Mercy | a helper with one caller, which then calls `ai_try_running_attack`; WM2000 and VPW2 have it inlined |

Wrong because of another game's text, corrected at the same time:

- WM2000 and VPW2 described `ai_decide_vs_carried` as "an opponent on the ropes"; WM2000 also read the `InRing`
  flag as "at the ropes".
- World Tour's `wrestler_update` said it had no counterpart of Revenge's out-of-place timer. It has: the function then called `lying_timer`,
  whose description said it was for a wrestler lying down.
- Revenge's `wrestler_update` listed `spirit_update`, the out-of-place timer and `run_in_fresh_clear` as missing, and calls
  all three.

## The wrestler record's unknown fields (2026-12-24)

Every load and store of the record was listed from the machine code (field_check.py's type following, plus a scan
of the match overlay for the gap offsets under any register). Three names below are No Mercy's only; the other
renames were made in every game that has the field.

| Offset | Was | Is |
|---|---|---|
| +0x04 | slot_d | third_slot: the other man of a double team, or the diver who hit a carried wrestler |
| +0x68 | _unk068 | bumped_slot: the nearest body it was pushed off this frame (No Mercy only) |
| +0x84 | state_counter | scratch_flags: per-state bits, never a count |
| +0xB8 | run_timer | hop_overs: hop-overs since it last stood |
| +0xBC | run_counter | rebounds_left: rope rebounds before the run ends, -1 no limit |
| +0xD6 | move_link | fall_move: the move the fall record names (Revenge / World Tour move_link_param: fall_move_param) |
| +0xE6 | ai_e6 | not a field: both loads are flags_ee (+0xEE) through a pointer 8 bytes in (No Mercy only) |
| +0xE8 | run_in_e8 | ally_attire (No Mercy only) |
| +0x114 | _unk114 | joint0: the base of the list indexed by joint number; never written |

- Never read or written: +0xC2, +0xFA, +0x305, +0x315 (alignment), +0xD4, +0xE6, +0x204-0x263, +0x294, +0x29C.
- Written but never read: prev_step, hit_by, zone_info2.
- Bits named: flags8c 0x20, hit_flags 0x1000 (never set here), state_flags 0x100, and all of stay_flags, call_flags,
  ground_side and press_kind. Every bit the match code sets or tests in a flag word now has a name, except the
  per-state meanings of scratch_flags and state_flags, which the state functions' comments give.

## The flag words and the other records (2026-12-24)

The flag words were renamed in all five games, with their enum namespaces, comments and docs. The older provenance
logs keep the old names.

| Was | Is | What it holds |
|---|---|---|
| flags78 | grapple_flags | the lock-up or move and its situation |
| flags80 | action_flags | what it is doing this frame: busy, down, running, holding, held (No Mercy) |
| flags86 | run_flags | runs, whips and rope rebounds |
| flags88 | update_flags | how wrestler_update runs the slot |
| flags8a | pose_flags | pose and motion |
| flags8c | misc_flags | a mix: move class, choices while down, fouls, taunts, area changes |
| flags8e | contact_flags | contact sounds, a dodged strike |
| flags_e9 | role_flags | ally, run-in, referee, CPU, legal man, team |
| flags_ea | dive_flags | dives |
| flags_ee | meter_flags | the spirit meter's mode, and the frame's damage marks |
| flags_ef | weapon_flags | the weapon held |
| flags_f0 | reversal_flags | reversals |
| flags_f1 | entrant_flags | run-ins and elimination entrants |
| flags_f7 | cage_flags | the cage wall |
| flags40 (WM2000), flags5c (VPW2) | place_action_flags | No Mercy's location and most of its action_flags in one word |
| flags_58 (WM2000), flags_72 (VPW2) | hold_flags | the hold and carry bits of No Mercy's action_flags |
| partner_flags80 | partner_action_flags; WM2000 / VPW2 partner_hold_flags | the partner's copy |

`flags_hi` / `flags_lo` (Revenge, World Tour) keep their names: they are two halves of one 64-bit word that mixes
role, place, posture and results. That word is also why those records have 8-byte alignment gaps.

Other records:

- WrestlerCtx: in_byte, in_s16_a / _b, in_0a, in_0c, in_0e are stick_pushed, stick_x / _y, held2, pressed2, held_prev,
  as InputSlot already called them. VPW2's context now has them all, and slot_b, slot_c and slot_d.
- Object (No Mercy): every word from +0x1C to +0xA4 has a name. +0x34 (four copied angles) is written, never read.
- ModelJoint: box_max / box_min (+0x30). ModelNode: vertices, display_list, display, draw_mode, vertex_count.
- MoveRecord: place is reach (No Mercy, WM2000).
- The joint lists of WM2000, VPW2, Revenge and World Tour have an unused entry 0 (joint0) and room for more joints
  than the 19 used.
- Still unknown: MoveRecord +0x19 (No Mercy, WM2000), and the attribute record's unread bytes (WM2000 +0x16, +0x28;
  Revenge +0x19, +0x1D, +0x1F, +0x21, +0x28). They have values but no reader was found.

## The records without a struct (2026-12-24)

A pass over every struct for unnamed fields. The declared structs had few left; the real gap was eight records the code used
only by raw offset. Each is now in `types.h`, with its accesses followed through the machine code: `AnimPlayer` (was a
28-byte array in `Wrestler`), `WrestlerAttrs`, `AiBlock`, `Wall`, `DisplayRec`, `MeshPart`, `ObjectModel`; `Wrestler.move`,
`attrs` and the three zone pointers now name what they point to.

- **The attribute record has the game's own names.** The create-a-wrestler editor's labels sit in the menu text; its 55
  choices are the record's fields. New from it: three rivals and their attires (+0x28, +0x30), and the "Accompanied by" id.
- **A correction.** attrs +0x34 0x1000 is not "can reverse": it is a weight of 400 lb or more. The limits 131 and 300 in
  `wrestler_set_size` are pounds less 100.
- `ModelNode` +0x9C is the node's world matrix times the camera's (`screen`), +0x19 marks full-screen nodes, +0x1A the lighting.
- `AnimPlayer` +0x0A is the frame the body touches the mat, +0x15 the frame a move comes down.
- Still unnamed, because nothing found reads them: `MoveRecord` +0x19 / +0x1A, `WrestlerAttrs` +0x3E, `AnimPlayer` +0x0B. The rest is padding, unused joint room, or 0 in every record.

## The attribute names in the other games (2026-12-24)

- WrestleMania 2000 and VPW2 fill the same record through the same choices (`wrestler_data_from_choices`, read from each
  ROM), and their editors' texts label the CPU settings No Mercy hides. VPW2's help texts (file 11) explain each one.
- That corrected No Mercy: +0x17 is `school`, +0x18 `ai_type`, +0x19 `ai_standing_list` (was read as "lying"), `finisher` /
  `finisher2` are for a standing / a downed opponent, trait 0x2000 is `IrishWhip`, 0x1000 `WeightSuperHeavy`.
- Checked against both rosters, by name in WrestleMania 2000. The trait bits from 0x2000 up sit one place lower there.
- Revenge and World Tour have an older record of their own; they took the struct name and `speed` only.
- The compiled code of all five games was the same before and after.

## The ladder replays (2026-12-24)

The 16 ladder match segments, two players and no CPU, were run in the emulator with the decompiled `match_tick` run beside
the real one from the same memory: 2,143 ticks.

- After the fixes below, wrestler records, models, objects and match state are the same as the game's at the end of every
  tick. What still differs is written by other threads or left to the host (sound, graphics, the ring and rope bounce).
- Two planted mistakes in ladder code that runs were both caught.
- **Fixed: code that read or wrote a host variable through the memory image** and so saw last frame's value. Two
  showed in the replays: `g_phase_wait` (the 30-frame wait before play) and the move reaches `move_metrics_measure` stores for
  the CPU. The same mistake was fixed in `ai_history_count`, `object_model_update`, `wrestler_bbox` and `objects_draw`.
- A held ladder's probe points, an old open question, match on every frame.

## The bot's ladder, first blood and guest referee replays (2026-12-25)

27 match segments (and three of menus), compared the same way: 4,142 ticks, all the same as the game's. No change to the code was needed.

- Now run: every ladder state 0xAA-0xBD, the failed reach (13001), and the ladder knocked by a strike, a charge, a dive and
  a thrown object; `state_2F_bleeding` with and without first blood; the guest referee's call on a beaten fighter (0xA9).
- Still not run then: the guest referee's counts (0xA6, 0xA8), place at a hold (0xA7) and DQ call.

## The last ladder replays and the tag replays (2026-12-25)

20 more match segments (13 ladder, 7 tag; one of menus), compared the same way: 3,352 ticks, all the same as the game's. No change to
the code was needed. Four planted mistakes were all caught.

- Now run: a whip and a strong whip into a ladder, a whip into one with a climber (falls and shakes), the set-up interrupted by
  a hit, and 0x8E. The tag states 0x92-0x95 with `tag_exchange` and `tag_in`.
- **0x8E is not a paired move:** it puts the held object into the ring from the floor. The notes are corrected; the names
  `ObjectPairedMove` / `state_8E_object_pair_move` are not changed yet.
- A tag from the apron leaves the new man standing on the apron, not perched on the corner.

## The guest referee count and hold replays, and the traces (2026-12-26)

- Two more segments (Guest Referee Pin Count, Guest Referee Submission Call): 554 ticks, all the same as the game's. They run
  0xA6 and 0xA7. Still not run: the guest referee's count-out (0xA8) and DQ call.
- Apron Partner Saves was recorded again (49f96e60): 254 ticks, all the same. The partner's break-up (0x29) lands at a count
  of 2 and sets the pinner's state_flags 0x10, so the pin ends as broken up, not by a kick-out.
- All replays since the first pass were traced with `dj_evidence.py`: 226 more frames, plus 28 for the guest referee
  segments. 10,847 of the 10,877 blocks match frames run have a recorded call. Most of the other 30 are menu code loaded
  at the same addresses.
- Corrected from it: 0xA6 counts pins only (not count-outs); `hud_result_message` cause 0x20000 is a disqualification
  and 0x680000 the count-out; 0xA8 is not a victory state.

## The objects' probe points against the draw (2026-12-26)

`objects_probe_points` was run alone at each `match_tick` of 23 weapon and ladder replays and compared, bit for bit, with the
points (+0x2C) and origin (+0x20) the game's own `objects_draw` had left.

- Live play: all 5,832 object-ticks the same. They include light, hard and ground weapon swings, light and hard ladder swings,
  thrown weapons, and a ladder carried, dropped and falling. A place moved by 1 unit was noticed every time.
- One tick differs, in an instant replay (Weapon Running Strike, frame 151): `match_draw` skips `objects_draw` there unless a
  new recorded frame is shown, so the game's points are one frame old. Play does not run during a replay.
- Not covered: an area change, and effect sprites (types 31 / 32). See `docs/QUESTIONS.md`.

## The 503-segment tree (2026-12-26)

The 448 new or changed match segments, compared the same way: 79,086 ticks. 14 ticks in 8 segments differed, all of them in an
instant replay or on the last frame of an effect sprite.

- **Fixed: an instant replay's starting pose.** `match_frame_extras` asked the host for `anim_load` without the start frame.
  The original (0x80131544) passes the recorded frame & 0x3FE, as the other three later trees already did. It now calls the
  decompiled `anim_load`. This may be the old open item of poses differing on 11 of 1,014 frames; that recording is gone, so it
  cannot be checked.
- **Fixed: object points during an instant replay.** `match_draw` skips `objects_draw` on frames that show no new recorded
  frame; `objects_probe_points` now skips them too.
- **Fixed: an effect sprite ended one tick early** when both `objects_probe_points` and `objects_draw` ran, since both count
  it down. `match_tick` now runs the first only in a build without the second (`g_host_has_draw`).
- **Fixed: an effect sprite was never started.** `object_model_update` left out `object_fx_start` (0x800250D4, 0x80025148),
  so without the game's draw a sprite began from the last one's frame count. Found by a run that puts back what the
  game's draw wrote, so that only the decompiled code counts. After both fixes the three sprite recordings (599 ticks) are the
  same with the draw and without it, and so are 16 weapon, ladder, table and drag recordings without it (2,302 ticks).
- Answered: the guest referee's count-out and DQ, both apron dives (0x75 standing on the apron, 0x76 running along it), a
  lock-up across the ropes, a rope break, a dive into a pin, 0x39's reversal, and a held man's region damage (0x49), which
  matches on every tick.
- 80 more match-overlay functions are marked `validated = "recording"`. Menu segments aside, the match functions no replay runs
  are 165 of the CPU's, match loading, and about 20 others: states 0x06 (R while running), 0x5D / 0x5E (a chained move),
  0x7E, 0x96, 0xA4 and 0xD2, and small helpers.

### 25 leftover-branch segments (2026-12-27)

The segments of `branch_cases.py`, compared the same way: 5,642 ticks, none differed, with the
game's draw or without it. No code fix was needed.

- First run by any replay: the chained move (0x5D / 0x5E), both handlers now marked `validated = "recording"` (`corner_run_step` too, missed earlier). A super heavy turns
  it around after one frame, and the pair is set again the other way round, as the code reads.
- About 660 more instructions in functions already covered ran for the first time, most in `state_04_run_rebound`,
  `state_79_dive`, `grapple_walk`, `lockup_input` and `move_chain_check`.
- Answered in part: a dive at the pinned man (0x45) ends the pin. The man on top, a ground hold and a move's own pin are
  still not recorded (`docs/QUESTIONS.md`).

## Still open

- **Names that do not fit, not renamed:**
  - The helper names in the VPW2 comments still call `ai_try_running_attack` "the grapple try".
- **The same wording in WM2000 and VPW2** ("team play", "ground special", "on the ropes", "try a grapple"), in
  `wm_ai.cpp`, `vp_ai.cpp` and their symbol files. Not checked.
- The other 36 batches have been reviewed since, and their corrections applied (2026-12-21). The 638 decompiled functions no
  replay runs were never in a batch and have not been reviewed; see the end of `proposed_renames.md`.
