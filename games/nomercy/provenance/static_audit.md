# Static audit of the No Mercy decomp (2026-11-20)

Every `// N64 0x...` function in `games/nomercy/src` (843 functions, 111 units of about 400 lines) was compared with the original's disassembly, instruction by instruction, by one agent per unit; a second agent then tried to refute each finding and wrote the exact replacement. Every ninth unit was audited a second time, blind, to measure what a single pass misses. No emulator, recording or interpreter was used. The units and the apply step are `tools/decomp/audit_units.py` and `tools/decomp/audit_apply.py`.

This file is generated from that run's results. It lists what was fixed, what is still open, the questions for Andrew, and the animations with no viewer tag.

## Totals

| | Found | Confirmed by the verifier | Applied |
|---|---|---|---|
| behavior | 42 | 42 | 38 |
| suspect | 60 | 58 | 25 |
| comment | 111 | 106 | 87 |
| question | 32 | 6 | 1 |

Annotations from the animation tags: 146 proposed, 134 applied.

## Behaviour differences fixed

Each was confirmed against the asm by a second agent. "Reach" is the auditor's note on whether play gets there.

| Function | File | What was wrong | Reach |
|---|---|---|---|
| `ai_mode_59_strike_facing` | nm_ai.cpp | The asm rounds the reach (list block +0x50 + +0x54 x 10.0, computed in double) to single with cvt.s.d and compares it with the perceived distance in single (c.lt.s); the C keeps the reach in double and compares (f64)dist < reach. | Yes in play (standing, facings differ by >90 deg); only changes the outcome when the perceived distance falls between the double reach and its single rounding; rare. |
| `ai_decide_move_list` | nm_ai.cpp | The favourite check before the 45%/20% roll for mode 65 reads the move-set record at offset 9464 = 262*36 + 0x20, i.e. move 262's flags. The C calls ai_move_flags(263), which reads offset 9500 (ai_move_flags is 36*m + 0x20; ai_mode_15_partner_decide's ai_move_flags(278) matches its asm offset 10040, so the helper is right and the index is wrong). | Yes: finisher meter mode (flags_ee & 4), spirit_timer >= 301, list 2, attrs+0x3C & 0x400; differs whenever moves 262 and 263 differ in the favourite bit 0x8000. |
| `ai_mode_8_go_pin` | nm_ai.cpp | Step 3: the asm advances the step only for situation 1. Situation 53 (and 47) returns and stays in step 3; anything else goes to Think. The C advances on 53 as well as 1. | Step 1 always writes step 4 (or goes to Think) and step 0 only advances to 1, so steps 2-3 are reached only if something outside this handler writes AI_STEP 2/3 while mode 8 runs. If reached, step 2 sends situation 53 to step 3 and the C then moves to step 4 (holds L, Think) a frame or more early wh |
| `ai_mode_133_head_for_ladder` | nm_ai.cpp | Step 5 keeps the mode only while the CPU is in state 56 (0x38, PickUpDownedOpponentAttacker); the C tests state::MoveDefender (0x56 = 86), so the C drops to Think in the pick-up state and stays in the mode as a move defender. | Yes, every time the mode reaches step 5 (step 3/4 walked to an opponent at sit 15 and held 0x10): the C drops to Think on the first frame of the pick-up. |
| `ai_mode_135_ladder_match_climb` | nm_ai.cpp | Step 7 compares the CPU's state with 56 = 0x38 (PickUpDownedOpponentAttacker); the C compares it with state::MoveDefender = 0x56 (decimal/hex mix-up). In the C the CPU drops to Think the frame after pressing R unless it is a move's defender, so it never keeps R held through the pick-up. | Yes: ladder match, CPU reaches step 5 (0xA0 > 40 when a wrestler with flags80&0x18 is touched in steps 1/3/4, or 31 frames in step 4), opponent situation 15 and AI_BODY_DIST >= AI_DIST, then step 6 holds R; next frame step 7 tests the state. |
| `ai_mode_135_ladder_match_climb` | nm_ai.cpp | The face offset is computed entirely in double and rounded to f32 once: (f32)(((f64)ladder_x + (f64)nx*100.0) - (f64)self.x). The helper ai_ladder_face_delta rounds ladder_x + nx*100 to f32 first, then subtracts self.x in single precision, which can differ in the last bit (affects the face choice in step 2, the < 20 arrival test and the 5-unit d-pad thresholds in step 3). Same for dz. | Every frame of steps 2-3 in a ladder match; only matters within an ulp of the 20.0 / 5.0 / 0.0 thresholds or the face comparison, but breaks bit exactness. |
| `state_44_pin_attacker` | nm_down.cpp | Step 3 zeroes the y component of the joint-0 delta before translating (the attacker follows the defender only horizontally); the C translates by the full 3D delta. | Every frame of state 0x44/0x4A step 3; any vertical difference between the two joint-0 positions moves the attacker vertically in the decomp only. |
| `state_A6_referee_count` | nm_frame.cpp | After each count (hud_count_show) the asm plays sfx_play_slot(def->slot, s16 table 0x8014635E[4*count]) when the defender's health is under 50; the C count() lambda only mentions it in a comment. Audio only. Table values: count 1 -> 84, 2 -> 85, 3 -> 86. | Yes, every count with the defender under 50 health (audio only). |
| `state_A6_referee_count` | nm_frame.cpp | In step 6 with state_counter 0x01 at anim_frame 1, after hud_near_fall_message the asm plays sfx_play_slot(def->slot, 73) then sfx_play_slot(def->slot, -1) when the defender's health is under 50; the C only mentions one of them in a comment and makes neither call. Audio only. | Yes, a kick-out during 12938 with defender health under 50 (audio only). |
| `wrestler_set_size` | nm_frame.cpp | The asm divides the full 32-bit size value by 42 (signed magic-number divide on a1) and stores the low byte; the C truncates the value to s8 before dividing, so any value >= 128 (including the 140 and 300 the 501 / 502 codes map to) gives a wrong (negative) quotient. | Yes: match set-up of any wrestler whose size value is >= 128, always for the 501 (140) and 502 (300) codes. |
| `wrestler_reset` | nm_frame.cpp | The asm stores -1 to +0xBC (run_counter); the C stores 0xFFFF to state_counter (+0x84). run_counter is left unreset and state_counter is wrongly set to 0xFFFF (its bit 0x04 is what state_A7 tests to jump to step 8, for example). | Yes: every wrestler_reset (match start, run-ins). run_counter keeps a stale value; state_counter becomes 0xFFFF until the next wrestler_set_state (for a run-in the state is not reset, so its bits, e.g. 0x04 tested by state_A7, are wrongly set). |
| `match_init_wrestlers` | nm_frame.cpp | Under match type 0x2000000 the asm stores the random (u8) value to health (+0xAA) and health_max (+0xAC); the C stores it to health and tag_health (+0xDE). health_max is left unset in the C and tag_health is wrongly written. | Yes: g_match_type bit 0x2000000, for each wrestler with flags_e9 & 0x10. |
| `match_init_wrestlers` | nm_frame.cpp | run_in_e8 for slot i (2 or 3) is loaded from 0x800A8960 + 4*(i-2) (0x800A8960 for slot 2, 0x800A8964 for slot 3, matching the 0x20000 branch which reads 0x800A8964 for slot 3); the C subtracts an extra 8 and reads 0x800A8958 / 0x800A895C. | Yes: tag matches (type 0x1000) with a run-in ally (flags_e9 & 2) in slot 2 or 3. |
| `match_init_wrestlers` | nm_frame.cpp | In the area-change 0x400 case (second of a pair walking in) the asm copies step_vec from g_wrestlers[0] (s7 = wrestlers base, never advanced), not from the lead wrestler; the C copies lead->step_vec. point_at_offset does use the lead's pos and facing. | Yes when moving between areas with an order entry carrying 0x400 whose preceding entry is a slot other than 0. Original-game quirk; decomp must match. |
| `match_frame_extras` | nm_frame.cpp | When record bit 0x2000 is set: arena < 10 calls crowd_update, arena == 24 calls arena_spin_update (0x8001F088), other arenas >= 10 call arena_lights_update. The C sends arena_lights_update for arena 24 too. Rendering only. | Replay playback in arena 24 with record bit 0x2000 set. No game state. |
| `grapple_attempt_resolve` | nm_grapple.cpp | When the three-way double team starts (third in state 0x50 step 4, states 131/132/133 set), the asm returns 1; the C falls out of the block and returns 0. The caller (state 0x50 step 4, nm_grapple.cpp:1214) then keeps running for a wrestler that is already in state 131: wrestler_slide(w, 2.0f), keep_in_bounds_self, the possible state_step++ and move_event(ctx, 0), none of which the original does. | Yes: grab (flags78 0x08) with 0x1000 while the partner at att->slot_d is in GrappleAttempt (0x50) step 4. The caller then runs its not-caught path for a wrestler already in state 131. |
| `finisher_effects` | nm_grapple.cpp | When a table breaks, the asm ORs 0x8000 into each standing-on-table wrestler's flags8a (+0x8A); the C ORs it into flags8c (+0x8C). | Yes: any finisher that breaks a table (location 0x40/0x100/0x200 with its g_tables_intact bit at player frame 0x15) while someone has location 0x340. |
| `state_56_move_defender` | nm_grapple.cpp | In state 0x56 the across-ropes bounds mask (0xC00 vs 0x300) is chosen from the attacker's (rec_a) dir parity; the shared helper move_across_ropes_follow uses ctx->self->dir, i.e. the defender's. State 0x55's inline copy (0x800E8FE0) uses self, which for it is the attacker, so the helper is right for 0x55 only. | When the defender's dir parity differs from the attacker's during a move with attacker flags78 0x600. Not settled whether play produces it. |
| `floor_grapple_anim` | nm_grapple.cpp | In the attacker path (state 0x86/0x9C, no flags78 0x20000) at an opponent with location & 0x3C0 and no flags78 0x4000000, the asm copies the target from w's own point_120 (a2 = ctx->self, loaded at 0x801336E8 and untouched on this path), so with target.y = w.point_120.y the 6-frame slide_vector is zero: the attacker does not move. The C copies o->point_120 and slides the attacker to the opponent's x/z. | Yes: floor-to-up grapple attacker (0x86/0x9C), no flags78 0x20000, opponent location & 0x3C0, no flags78 0x4000000 (anims 13072 / 13074). |
| `state_81_carry` | nm_grapple.cpp | Step 4 (case 4, table entry 0x801253F4) calls keep_in_bounds_self with scale 2.0; the C passes 4.0. | yes: carrier's step 4, entered from step 2 when state_flags 0x10 (12661 / 12663), every frame until the move ends |
| `state_82_carried` | nm_grapple.cpp | Step 4 (case 4, table entry 0x801256EC) calls keep_in_bounds_self with scale 2.0; the C passes 4.0. | yes: carried one's step 4 after being knocked off (12662 / 12664) |
| `move_walk_target` | nm_grapple.cpp | For a third wrestler with flags80 0x20, the asm blocks its corner only when flags86 has both 0x20 and 0x08; when flags86 0x20 is clear it branches to the loop increment without blocking. The C blocks when 0x20 is clear OR 0x08 is set. | only with a third/fourth wrestler in the ring (location&1) having flags80 0x20 while a 0x1000 corner-walk move picks its corner; changes which corner is chosen |
| `hud_count_show` | nm_hud.cpp | Before the second (shadow) hud_text the asm zeroes g, b and a of the style (colour 255,0,0,0); the C zeroes only g (255,0,255,15). | Pin-count HUD shadow colour only; nm_hud.cpp is not on the match logic path yet. |
| `hud_countout_number` | nm_hud.cpp | The style x is set from a u16 table before each digit's draws: two-digit path x = *(u16*)(0x80144B60 + 2*i) = {383, 416}; single-digit path x = *(u16*)0x80144B64 = 400. The C leaves x = 0 everywhere. | Count-out digit placement only; not on match logic path yet. |
| `hud_entrance_title` | nm_hud.cpp | node_set_xy's node is the address 0x80157E10 itself (lui/addiu), not a word loaded from it; the C passes mem_u32(0x80157E10), so the +32/+36 stores go to the wrong place. | Run-in title HUD only; the decomp currently writes to whatever the word at 0x80157E10 holds (+32/+36). |
| `model_animate` | nm_model.cpp | The second tilt (arg at sp+28, tilt_b) is turned into degrees as ((tilt_b + 4096) * 360 / 4096) % 4096, not (4096 - tilt_b) * 360 / 4096 like the first tilt. The C runs both through tilt_to_degrees, which negates, so tilt_z comes out with the wrong sign (mirrored about 360) whenever tilt_b != 0. | Yes: model_pose_in_place passes w->tilt_z when location bit 8 (ladder) is set; any nonzero z tilt is posed with the wrong sign in the decomp. |
| `run_step` | nm_run.cpp | The asm calls wrestler_translate(w, &step_vec) first and only then copies w->pos (+0xFC..+0x104) to the stack; that copy is what is written back when area_change succeeds. The C copies w->pos before the translate, so on that path it restores the pre-step position instead of the post-step one (off by one frame's step_vec). | Whipped runner (flags86 0x01 and 0x20, mode 1), keep_in_bounds_self nonzero, head on (normalize_two < -0.034899496), wall zone flags 0x200, flags_e9 0x10, area_change nonzero. Rare (area-change walls) but real play. |
| `state_04_run_rebound` | nm_run.cpp | Step 5 calls wrestler_move_anim with v1 still -1 (li v1,-1 in the prologue for the runner_slot store; jump-table dispatch does not touch v1), so the carry is -1 as in step 0; the C passes 0. When flags_ef has bit 0 but none of 0x02/0x04/0x08/0x10/0x20, the asm plays 11970 (and step 6 then anim_id-4 = 11966); the C plays 11971 / 11967. | only with flags_ef bit 0 set and none of 0x02-0x20 (weapon held with no kind bit) in step 5; otherwise identical |
| `state_30_settle` | nm_run.cpp | End pose 49 goes to the same case as 0/1/13 in both jump tables (step 0: weapon anim_pick / apron 11745 / cage 12804 / else 12745; step 1: flags8e 0x40 -> 12564 + GrappleAttempt step 5, else Standing). The C sends 49 to default: step 0 plays 12519 (49-20 >= 28) and step 1 always Standing. | as above |
| `timed_press_check` | nm_strike.cpp | In state 50 (Dazed) the asm ORs bit 0x20 when state_step == 1 and 0x40 otherwise; the C has them swapped (64 on step 1, 32 otherwise). The bit picks chance_roll kind 12 vs 13 in ops 2-4. | yes: state_32_dazed calls op 1 (nm_down.cpp:2057, 2073); a dazed wrestler's counter roll (ops 2-4 from nm_aerial.cpp:317/324, nm_grapple.cpp:957/969, nm_strike.cpp:1166) uses kind 12 vs 13 the wrong way round |
| `state_2D_knocked_down` | nm_strike.cpp | The asm sets anim 12064 whenever hit_flags bit 0x4 is set: the `li s0, 12064` is in the delay slot of the second (non-likely) beq that tests bit 0x8, so it runs whether or not 0x8 is set. Only the 0x2000000 flip needs 0x8 as well. The C needs both 0x4 and 0x8 before it sets 12064, so with 0x4 alone it keeps the earlier anim (0 or a reaction anim). | Yes. Any entry to 0x2D with hit_flags 0x4 and no 0x8 (strike_land, nm_aerial.cpp, nm_run.cpp set 0x4). Later bits (0x10, 0x1, 0x2, 0x100, 0x8000000) override it; otherwise the C plays the wrong animation. |
| `state_2E_tko_check` | nm_strike.cpp | Step 6 (not interrupted) plays sfx_play(1) when anim_frames_left == 2 in BOTH rule branches: before fall_count_add under rule 0x80000, and unconditionally of the bell under the else branch (then end_flags 0x40 at frames_left == 1). The C makes no sound call at all (only a comment on the fall_count_add line; fall_count_add's decomp does not play it). Audio only. | Yes: every non-interrupted TKO stop reaches step 6 and passes frames_left 2 (unless the anim is shorter than that). |
| `state_A3_run_in` | nm_tag.cpp | Step 13: the asm scales the walk speed by 1.25 in double precision before building step_vec; the C passes walk_speed(w, 8) unscaled, so the run-in walks from the entrance at 80% of the original speed. | yes: every run-in, step 13 sets the step_vec used in steps 14-15 |
| `state_A3_run_in` | nm_tag.cpp | Step 15, arena >= 10 (backstage areas): the float scales of wrestler_slide and keep_in_bounds_self are swapped. The asm calls wrestler_slide(w, 4.0f) and keep_in_bounds_self(w, 1.0f, 0, 2); the C calls wrestler_slide(w, 1.0f) and keep_in_bounds_self(w, 4.0f, 0, 2). | yes, run-ins when g_arena >= 10 |
| `state_A3_run_in` | nm_tag.cpp | Step 15, ring arenas (arena < 10), not over-the-top rules: the asm calls wrestler_slide(w, 4.0f); the C calls wrestler_slide(w, 1.0f). | yes: ring-arena run-ins without rule 0x400, every frame of step 15 |
| `object_underfoot` | nm_walk.cpp | The asm walks the joint list at 0x8014E0AC until a -1 byte (bne v0, a1 where a1 is the -1 just returned by object_at_point); the C stops at a 0 byte. The table is {8, 15, -1, 0, ...}, so when neither joint 8 nor 15 touches an object the C makes a third object_at_point call with k = -1 (wrestler_joint(w, -2) -> joints[-3], i.e. the bytes at +0x108..0x113 tilt_x/facing/tilt_z read as a Vec3, roughly the world origin) and can play an object sound the original never plays; it also rewrites A_QUAD_SCRATCH via object_contact_faces. | Yes: whenever object_underfoot runs (nm_run.cpp:889, nm_walk.cpp:475) and neither joint 8 nor 15 finds an object; an extra object_at_point call (side effects in it) and a possible spurious object sound. |
| `state_C5_cage_escape` | nm_walk.cpp | At step 1 (anim_frames_left == 1) the original calls sfx_play(1) before setting the opponent's end_flags; the C only has it as a comment, so the crowd sound never plays (audio only). | Yes: every cage-match escape over the top (0xC5) reaches step 1's last frame. Audio only. |
| `run_in_fresh_clear` | nm_wrestler.cpp | The original compares health_max (Wrestler +0xAC) with 249; the C compares health (+0xAA). The run-in therefore stays fresh until its health_max (not its health) drops below 249. | Yes: health_max is lowered by damage (nm_strike.cpp:330, a quarter of the damage, floor 64), so for a run-in the C clears the fresh bit as soon as health < 249 while the original waits until health_max < 249. |

## Behaviour differences still open

Confirmed, but the fix needs something outside the function (a host hook, a prototype) or the verifier did not mark the replacement safe.

| Function | File | What is wrong | Reach |
|---|---|---|---|
| `move_texture_stamp` | nm_grapple.cpp | Rendering only. The asm calls texture_stamp_by_class(other->slot, (s16)w->held_obj) when anim_player[12] != 0 and anim_frame == anim_player[13] + 7. The C is an empty body with no host call, unlike other main-segment presentation calls (host_model_visible, host_anim_event_special), which are routed to the host. | Yes, on object-throwing moves; presentation only. |
| `hud_countout_number` | nm_hud.cpp | Before each second (shadow) hud_text the asm zeroes g and b (colour 255,0,0,0) and never restores them, so in the two-digit loop, if digit 0 was redrawn, digit 1's first draw also uses g=b=0. The C never changes the colour (all draws 255,255,255,0). | Count-out digit colours only; not on match logic path yet. |
| `banner_text_set` | nm_hud.cpp | Create path: asm calls string_get_a((s16)name, (s16)bank), then text_create(str, 48), and stores the returned handle at 0x8015319C. The C sends host_hud("text_create") and never writes 0x8015319C, so a later call with a different name takes the create branch again instead of the release branch (the asm alternates create / release). | Banner text HUD only; match logic currently calls host_hud("banner_text_set") from nm_tag.cpp instead of this function. |
| `state_A3_run_in` | nm_tag.cpp | Step 12: once wrestler_model_set_costume returns 0, the asm calls name_text_load(slot) (0x800E1930, rebuilds the slot's name bitmap) before step++; the C drops the call. HUD / name text only. name_text_load is decompiled in nm_hud.cpp:349 but has no prototype in any header, so one must be added (nm_funcs.h). | yes, every run-in reaching step 12 |

## Suspects left as they are

Real differences that cannot matter with the game's data (a leftover register the callee always overwrites, an out-of-range case), or that could not be settled from the code.

| Function | File | Note |
|---|---|---|
| `state_75_apron_dive` | nm_aerial.cpp | The asm calls special_move_kind without setting a2 (the `kind` argument), so kind is whatever the state dispatcher left in a2; the C passes 0. special_move_kind overwrites kind for move_num 271/272 (8) and 75 (28), which are the only moves this state sets (wrestler_start_move 271/272, wrestler_set_generic_move 75), so the value cannot matter unless move_num is changed between step 0 and the landing test. |
| `state_CF_cage_top_attack` | nm_aerial.cpp | Both special_move_kind calls leave a2 unset (step 2: whatever keep_in_bounds_self left in a2; step 3: the dispatcher's a2); the C passes 0. move_num is 61 (generic move set in step 0), for which special_move_kind forces kind 31, so the value cannot matter unless move_num changes mid-state. |
| `state_0A_turnbuckle_perch` | nm_aerial.cpp | Two default paths use callee-saved registers this function never set (the caller's s1 / s3): getting down with aux_timer outside 0..5 (sltiu on the lh value, so negatives too) calls wrestler_set_anim(w, s1, 1) with the caller's s1; a climb_check result outside 256/257/261-264/279/280 calls wrestler_set_state_now(w, s3) with the caller's s3. The C has NM_UNDECOMPILED on both. |
| `state_77_apron_to_ring_move` | nm_aerial.cpp | The asm calls special_move_kind(w, o, a2) without setting a2, so `kind` is the handler's entry a2. The dispatcher 0x800E5890 last calls angle_to before its jalr. angle_to leaves a2 = its sp+16 for vec_sub, which is the dispatcher's sp-24, a stack address. vec_xz_angle, atan2f, atanf and float_to_angle do not write a2. The C passes 1. special_move_kind overrides kind for moves 61, 75, 265, 266, 268-275, 278 and 281, b |
| `state_73_apron_move` | nm_aerial.cpp | Same leftover as aerial_04-1: special_move_kind's a2 is the dispatcher's stack address, but the C passes 1. move_num is always 269 or 270 here (step 0 start_move), so special_move_kind sets kind 6 or 7 and the value is discarded. |
| `state_72_rope_taunt` | nm_aerial.cpp | Same leftover as aerial_04-1: the asm passes the handler's entry a2 (the dispatcher's stack address) as kind; the C passes 0. The move is always 268 here (step 2), so special_move_kind sets kind 5 and the value is discarded. |
| `mash_count` | nm_down.cpp | In the pin states (0x45 / 0x4B) with g_pin_counts[slot][1] negative or above 2 the asm leaves the threshold in a3 untouched (the caller's leftover a3) and compares the count with it; the C uses 4. |
| `match_result` | nm_frame.cpp | The original's falls sort (time limit, rule 0x80000, type 0x8000) uses A[3] (sp+28) and score[3] (sp+76) as the swap temporaries, so every swap leaves A[3] = the old A[j] and score[3] = the old score[j]; the C uses a local and leaves A[3] / score[3] untouched. Not observable: after the sort A[1] = -1 ends the winners list, match_record_fall reads only indices 0..2 and result_stats_record stops at the terminator, and  |
| `match_end` | nm_frame.cpp | The cause-to-code mapping is a chain of `li/lui s3` in branch(-likely) delay slots with no default: for a cause outside the nine listed values, s3 keeps the caller's s3 and that value is used as `code` (compared with 0x800 / 0x80000 / 0x800000 / 0x20000 / 0x2000000 and passed to match_record_fall / match_end_start). The C uses code = 0. |
| `match_frame_extras` | nm_frame.cpp | anim_load is called with three args (slot, anim, frame & 0x3FE from the record's u16 +10); the C host call passes only slot and anim, dropping the frame. Rendering only; host_hud has only two int slots. |
| `grapple_anim_defender` | nm_grapple.cpp | The asm never initialises the animation register s2 (callee-saved, so it holds the caller's s2) and only zeroes off.x (sp+32); off.z (sp+40) is written only by the 0x800/0x100/0x200 branches (off.y at sp+36 is never written, but point_at_offset ignores offset y). The C starts anim = 0 and off = {0,0,0}. With flags78 having none of 0x800/0x100/0x200/0x400/0x200000 the original plays the caller's leftover s2 as the ani |
| `grapple_defender_anim` | nm_grapple.cpp | The animation register s3 is callee-saved and only set under the attacker's 0x800/0x100/0x200/0x400/0x200000 bits; with none of them the original plays the caller's leftover s3, the C plays animation 0. |
| `grapple_timer` | nm_grapple.cpp | On time-out the break animation register s1 (callee-saved) is only set under 0x800/0x100/0x200/0x400; with none of them wrestler_set_anim gets the caller's leftover s1, the C passes 0. |
| `grapple_reversal_start` | nm_grapple.cpp | With flags78 lacking 0x800, 0x100, 0x200 and 0x400 the asm calls wrestler_start_move(def, def->slot, a2) with a2 the caller's leftover third-argument register; the C passes move = 0. |
| `double_team_place` | nm_grapple.cpp | The asm sets the turn angle a1 only inside the flags78 0x1000 / 0x2000 / 0x4000 branches; with none of them set, angle_add(o->facing, a1) uses whatever a1 the state handler was entered with (the dispatcher 0x800E5890 calls the handler right after angle_to, so a1 is what angle_to / vec_xz_angle left). The C uses a = 0. |
| `state_83_double_team_a` | nm_grapple.cpp | Without flags78 0x08 the move is s1 set by bnel only for 0x1000 (163), 0x2000 (164), 0x4000 (165); with none of them s1 is the caller's s1 (leftover callee-saved). The C defaults to 163 (no 0x1000 test). |
| `state_11_apron_lockup_c_down` | nm_grapple.cpp | walk_speed is a leftover-v1 callee (speed class 0 starts its threshold walk from the caller's v1). At this call v1 = 0x8014D1D8 (the side-angle table base, set by lui/addiu right before the jal), so a class-0 wrestler would read the angle table's s32 words as f32 thresholds. The C's walk_speed hits NM_UNDECOMPILED for class 0 and has no way to receive this value. |
| `object_set_motion` | nm_ladder.cpp | For kind >= 12 (or negative, via sltiu), the jump-table bounds check branches straight to chance_check with a0 = a3, and a3 is never set in this function: the chance is whatever the caller left in a3. The C stops at NM_UNDECOMPILED. Callers seen pass 0, 1, 2, 3, 9 and variable kinds (nm_ladder.cpp:516, nm_run.cpp:270, nm_strike.cpp:1112); if those can never exceed 11 this is unreachable. |
| `state_B8_ladder_climb_top` | nm_ladder.cpp | For move_num outside {256,257,261-264,279,280} (258-260 and 265-278 via the table, or anything outside 256-280 via sltiu) the asm jumps straight to wrestler_set_state_now(w, s1). s1 is never set in this function, so it is the state dispatcher's (caller's) leftover s1. The C hits NM_UNDECOMPILED. Same pattern as state_0A's dive switch. |
| `state_C2_cage_whip` | nm_ladder.cpp | In step 2, when dir is not 0-3 the asm compares 149.0 against f20 without setting it (f20 is callee-saved, so it holds whatever the state dispatcher's caller chain left there); the C uses 0.0f. Only matters if dir can be outside 0-3 here. |
| `weapon_tip_point` | nm_object.cpp | The asm never initialises the near / far point buffers (sp+16 and sp+32); the C zeroes them. If no probe is nearer than 1000 to w->point_120 (or none farther than 0, or the probe count is 0), the asm builds out->x/z and the return value from leftover stack contents, the C from (0,0,0). |
| `object_hit_check` | nm_object.cpp | On an object hit the asm copies the thrown object's pos (+0x44..0x4C) to +0xA8..0xB0 after object_set_motion(t-100, 9, ...), re-reading memory; the C stores the copy `from` taken before angle_to / object_set_motion. Differs only if object_set_motion moves this object, i.e. t-100 == obj. |
| `state_05_run_collide_hit` | nm_run.cpp | strike_reaction_anim's fallback (a1) is whatever chance_check(500) / rand_pool_next left in a1 (a1 was 11861 before those calls); the C passes 0. It cannot matter here: hit_flags was just set to 0x100000, so strike_reaction_anim always overwrites a1 with 12565 (0x200 clear, 0x100000 set). It would matter only if hit_flags lacked all of bits 0x100000-0x1000000. |
| `input_weapon_use` | nm_stand.cpp | wrestler_move_anim reads v1 as its fallback result; input_weapon_use never sets v1 before the call, so the carry is the v1 it was entered with. The C passes 0. The result only differs when flags_ef has 0x01 and none of 0x02/0x04/0x08/0x10/0x20, and only matters if that carry is 3 (LadderSetUp instead of WeaponThrow). |
| `state_6E_drop_down / state_6F_climb_onto` | nm_stand.cpp | wrestler_move_anim returns the caller's leftover v1 when flags_ef has 0x01 and none of 0x02-0x20. The C passes carry 0 at both sites. In 6E v1 is whatever dist_to_ring_point (via vec_normalize_two / vec_normalize / vec_len / absf) left; in 6F it is whatever illegal_check left (g_match_type, a 0/1 flag, the wrestler's state, or idle_check's v1, depending on path). Cannot matter with ROM data: every weapon type 0-25 in |
| `timed_press_check` | nm_strike.cpp | The roll kind is in t1, set only when bits has 0x20/0x40/0x80/0x100; with none of them the asm passes the caller's leftover t1 to chance_roll, the C passes 12. |
| `chance_roll` | nm_strike.cpp | For kind >= 20 (unsigned compare, so negative kinds too) the asm goes to the clamp with s0 never set, so it rolls the caller's leftover s0 (clamped 0..1000); the C uses p = 0. |
| `state_2D_knocked_down` | nm_strike.cpp | strike_reaction_anim returns its a1 (+14 when health < 100) when none of hit_flags 0x100000-0x1000000 are set. state_2D never sets a1 before that call, so a1 holds a leftover: 3 when apply_damage ran (its last call, spirit_update(w, 3), takes jump-table case 3 at 0x8011D2AC, which never writes a1), or the wrestler's N64 address (set at 0x80124AF8) when hit_flags 0x80000 skipped the damage. The C passes `anim` (the ju |
| `state_2D_knocked_down` | nm_strike.cpp | The function never initialises s0, the anim register. On paths that set no anim it plays the caller's s0. The only caller, the state dispatcher 0x800E5890, holds s0 = &g_wrestler_ctx (0x80159080) at its jalr (0x800E5D88). The C starts anim at 0. Two paths are affected: (a) a weapon hit (strike_flags 0x800) whose move_num is not in the kind 0/1/3 lists, i.e. 258-260, 267, 270, 276, 277 or any other number, when the 10 |
| `state_28_weapon_ground_attack` | nm_strike.cpp | wrestler_move_anim (0x80142E24) returns the caller's leftover v1 when flags_ef has 0x01 but none of 0x02/0x04/0x08/0x10/0x20. At these call sites v1 holds w->state in state_28 (0x62 path: 98; 0x28 path: 40) and w->state_step (0) in state_26. The C passes st and 0, which match. It would matter only if a weapon holder had no family bit: state 0x28 would play 12693 (5*40+12493) and 0x62 12984 (5*98+12494). The 0x28 path |
| `pair_scripted_place` | nm_tag.cpp | For a state outside the table (state-10 >= 199, or any of the 163 in-range states whose table entry is 0x80135110) the asm does not return: s5 is 1 (set in the delay slot at 0x8013447C), so it runs the mode-1 tail with the caller's leftover s2/s3/s4 (face, frames, along) and zeroed base/offset: wrestler_move_pos_to_pelvis, point_at_offset(&0, &0, s4, &t), slide_vector(w, pos, t, s3), turn_step = angle_diff(s2, facing |
| `state_A3_run_in` | nm_tag.cpp | walk_speed reads the caller's leftover v1 as its threshold-list pointer for speed class 0 (attrs byte 0). At this call site v1 is whatever wrestler_set_anim (0x8012F848, the call just before) left in v1 (on its fall-through tail lbu v1,748(w), a small byte, not a pointer). The C cannot model it (walk_speed has NM_UNDECOMPILED for class 0). Matters only if a run-in wrestler has speed class 0. |
| `anim_style_variant` | nm_walk.cpp | The asm starts from the caller's leftover a1 (a1 &= -((t & 8) == 0)): with bit 0x08 set it becomes 0, else it keeps a1. The C starts from 0. It cannot reach the result: reaching that code needs t & 0x3F8 != 0, so with 0x08 clear one of 0x10-0x200 is set and overwrites it. |
| `walk_step` | nm_walk.cpp | walk_speed reads its caller's v1 for speed class 0 (or any class other than 1-3). At walk_step's first call v1 = ctx->self (lw v1,44(s0) at 0x80131E28, untouched), so the threshold list starts at the Wrestler record (f32 view of pair_other at +0); at the second call v1 = 0 (walk_speed leaves v1 = flags & 8 at 0x80131D14, flags 2 -> 0), so the original would lwc1 from address 0 (TLB miss). The decomp stops at NM_UNPORTE |
| `input_remap` | nm_wrestler.cpp | The original never initialises the button register a2 before the loop: a configuration byte >= 9 keeps whatever a2 held (on the first slot of the first call, wrestler_tick's caller's a2; on the second call in wrestler_tick, the last button of the first call). The C starts `bit` at 0. |

## Questions for Andrew

Things the code cannot answer: they need a look in the viewer, a save state or a running game.

1. **`dive_counter`** (nm_aerial.cpp:307): The header comment calls state 0x82 'mid-roll', but the state enum names 0x82 CarryDefender (state_82_carried, being carried on the shoulders). The asm only shows that a dodging defender with flags8a 0x02 in state 0x82 (130) cannot dodge. Which is right?
2. **`dive_land_hit`** (nm_aerial.cpp:344): The fallback state is 0x2D (li a1,45; wrestler_set_state_free_now). The header comment calls it 'the stagger (0x2D)' but the enum names 0x2D KnockedDown; one of the two is wrong.
3. **`ai_decide_standing`** (nm_ai.cpp:646): Mode 48 is named WalkToDownedOpponent, but these deciders also pick it for an opponent that is not down: a far opponent bouncing off the ropes (flags80 0x01) on a skill roll, a carried opponent (situation 40) 130-170 away in ai_decide_in_ring, and an apron opponent while the CPU is in finisher mode beyond 130. The code matches; the enum name may be too narrow.
4. **`ai_mode_39_fetch_weapon`** (nm_ai.cpp:2722): Nothing in the function reads a weapon. The target is always the opponent: step 0 aims at g_ai_opp->pos - self->pos (the wall check), or at the opponent point copy 0x8016B9C0 (ai_dir8_to_target), and step 1 stops within 180 of AI_DIST_P (the distance to the opponent). The header ('heading for the opponent or a weapon on the floor') and the enum name FetchWeapon only fit if something else writes a weapon's position into 0x8016B9C0 / g_ai_opp while this mode runs.
5. **`ai_try_grapple`** (nm_ai.cpp:2830): The function never grapples: it only sets mode 10 (with ai_set_mode_b when kind & 2) or mode 3. The header calls mode 10 'the run with a planned attack' and mode 3 'a plain run', but the enum names them EvadeAndCounter (10, documented as C-down with a direction from ai_evade_direction) and RunInAndCounter (3). One of the two descriptions is wrong, and the name ai_try_grapple does not describe it.
6. **`ai_decide_apron_jump`** (nm_ai.cpp:3945): The header calls mode 88 a long dive and mode 87 'the near dive' from the apron at an opponent on the floor of the same zone, but the enum names them RunningAttack (88) and WalkToOpponentZoneAxis (87, documented as 'walks to the opponent's zone axis when in a different zone'), which does not fit a call site that requires the two zones to be equal (asm 0x800F6820). Likewise ai_decide_apron_vs_ring's header calls mode 67 a springboard / top-rope move while the enum is RunAtCarriedOpponent. One of the two descriptions is wrong.
7. **`ai_decide_floor`** (nm_ai.cpp:4222): The header describes state 129 as 'Climbing out of the crowd', but state 0x81 is named CarryAttacker in state_enum.toml (the C uses state::CarryAttacker). In that state the CPU, when more than 130 from its own quarter's ring corner, holds the d-pad toward that corner (A_RING_CORNERS + 12*quad). Which is it: carrying the opponent toward the ring corner on the floor, or something else?
8. **`ai_decide_vs_cage_wall`** (nm_ai.cpp:4680): The opponent state compared against 204 (0xCC) is named state::CageWallStrike in nm_state_ids.h, but that enum entry's own doc says 'state_CC_cage_climb_idle'. The header comment for this function also calls 204 'idle on the wall'. In the same way, 196 (0xC4) is called 'climbing' in the header, but its enum is CageTopClimbOver ('On top of the cage: the mash to get over').
9. **`ai_mode_56_dodge_dive`** (nm_ai.cpp:6973): Step 1 indexes the CPU's own corner distances (AI block +0x6C, f32[4]) by the opponent's Wrestler.dir (lh +0xCC). The C matches. The comment reads this as 'the corner it is within 380 of', which only holds if dir is 0-3 (a corner index) while the opponent is in situation 25. If dir is a 0-7 direction or an angle index, values 4+ read AI_BODY_DIST (+0x7C), AI_FLAGS (+0x80) and so on.
10. **`ai_update`** (nm_ai.cpp:11027): The header calls state 0xA5 'on the cage top', but state_enum.toml names 0xA5 RunToSidePoint ('Running toward a point at the ring's side, then the run'), and the mode it forces is 116 RunOffRopes. The asm only shows: self state == 165, AI_WHERE bit 0x01, opponent state 0x31 (LyingDown) with state_counter bit 0x02 -> ai_set_mode_if_new(116). Which description of 0xA5 is right?
11. **`state_44_pin_attacker`** (nm_down.cpp:575): The header calls step 3 'the roll-up from 0x4A' and the step plays 12268 (dir 1) / 12298 (dir 3) before returning to the pin hold at step 1, but the owner's tags describe 12268 as 'on all fours, dazed, idle' and 12298 as the same offset. Which is it: does the pinner play a roll-up/kneeling cover here, or are these all-fours pinner poses?
12. **`state_39_pickup_defender`** (nm_down.cpp:1506): On the attacker's 0x10 (its state_flags 0x02 from this side's chance_roll kind 11, with the victim face down) the attacker plays 11909 'squating rear grapple' and this side 11910 'being grappled in a squat', yet it is this side (the one being picked up) that starts move 0x54/0x55 from its own slot and takes CarryMoveAttacker 0x5F while the picker gets 0x60. Is state_flags 0x02 really a reversal by the victim, and what do moves 0x54 / 0x55 look like (who ends up doing the move)? Look at a face-down pick-up where the victim breaks out.
13. **`state_3E_corner_hang_flip`** (nm_down.cpp:2174): The attacker in 0x3E plays 12074, tagged 'being lifted up onto something chest height', while the defender's side (12075, untagged) leads to HeldUpsideDown 0x34 (12076, 'being held upside down'). Either the attacker is the one lifted or the tag describes the partner's motion. In the viewer, which wrestler of the 12074/12075 pair is lifted?
14. **`state_32_dazed`** (nm_down.cpp:2028): 12557 is played only when location bit 0x02 is clear (after 12556, the dazed idle), yet its tag says 'waking up from leaning on ropes, doing a comical head smack'. The rope-lean pair is 12558 / 12559 with location & 2. Does 12557 start from a rope-lean pose (which would cast doubt on what location 0x02 means), or is the tag's rope mention incidental?
15. **`grapple_attempt_start_anim`** (nm_grapple.cpp:1106): The header calls the second slumped-opponent branch 'from behind (facings within 20 degrees ...)'. The asm needs |angle_diff(w->facing, a->facing)| >= 1821 out of 4096, which means the two facings differ by at least about 160 degrees (nearly opposite). That reads as face to face unless a slumped wrestler's facing points away from its body. Which way does the opponent face in this case? Check moves 86 / 88 against a slumped (flags80 0x20) opponent who is not draped.
16. **`whip_direction`** (nm_grapple.cpp:1891): NM_UNDECOMPILED path. When self flags78 0x100 is set (opponent slumped in a corner), the loops are skipped, so s4 (best_side) and s6 (best_corner) are never written. d = 2*((rec_a->dir+2)&3)+1 is always odd, so if |angle_diff(0x8014D238[d], facing)| < 768 the function returns the caller's s6 unchanged. Neither direct caller (state_0B_whip_attacker 0x8011A6DC, lockup_place_move 0x8011C5D4) writes s6, so the value comes from further up the call chain (the state dispatcher). To decomp it: find s6 at the state dispatch, or check whether this case can happen at all (a whipper with flags78 0x100 facing the corner opposite the opponent's dir).
17. **`whip_target`** (nm_grapple.cpp:1902): The header glosses the wall bit +0x28 0x100 as '(the ropes)', but this branch plays 11999, a head slam into something behind the whipper, which does not fit ropes. Question for the owner: in the viewer or in play, with a strong grapple pulled toward a ringside wall (barrier, steps, post), does 11999 play? Which zone types carry +0x28 0x100?
18. **`state_11_apron_lockup_c_down`** (nm_grapple.cpp:3018): The code makes 12024 (0x2EF8) the first animation of state 0x13 (C-down, attacker on the apron side) with state_flags 0x01 clear, and 12032 the same with 0x01 set; 12008 / 12016 are state 0x11's pair. The tag for 12024 says it continues 12016 (a 0x11 start), which the code never chains: 0x11 after 12016 plays 12018, then 12020 or 12022. Is 12024 really a separate start (state 0x13), only looking like a continuation of 12016 in the viewer?
19. **`state_81_carry`** (nm_grapple.cpp:3139): The state_flags 0x04 ending plays 12657 (untagged) on the carrier while the carried plays 12658 ('escaping a shoulder carry, landing behind them'), and on the carrier's anim_frames_left == 1 apply_damage(ctx->rec_c, carrier) runs. Is 12657 the carrier being hit by the escaping opponent landing behind? Look at 12657 in the viewer.
20. **`state_BB_ladder_top_yank`** (nm_ladder.cpp:696): 0xBB is set on the striker of a top strike (0xB7), and its target goes to 0xBA (nm_strike.cpp:716: pair_set_state_move(d, LadderTopShove, w, LadderTopYank)). The header says 'yanked at the top', but 12994 is tagged 'yank from top of ladder', which reads as doing the yank. In a ladder match, have one wrestler punch the other across the top (12992). In 12994, does the striker yank, or is the striker yanked or knocked off balance by the target's 12993 shove?
21. **`state_BD_ladder_grab_prize`** (nm_ladder.cpp:797): The asm plays 13000 in step 5, which is entered only after the grab succeeded (opponent's end_flags |= 0x800, held_obj = 3, weapon_pick_type 8), and 13001 in step 2, the give-up / not-under-the-prize / someone-lost step. The tags read the other way round: 13000 'fail to grab belt from top of ladder', 13001 'big grasp at top of ladder'. The C comments follow the asm.
22. **`state_8A_crowd_weapon_grab`** (nm_object.cpp:688): Which places are zone ids 174-187, 367-379 and 147, and walls with +0x26 0x08 (barrier, steps or table)? And what does 13062 show, the grab used everywhere else?
23. **`rope_rebound_slide`** (nm_run.cpp:974): For w->dir outside 0-3 (NM_UNDECOMPILED in C) the asm still calls wrestler_translate with a vector whose y is 0 and whose x and z are uninitialized stack words (sp+16, sp+24 are not written on that path). Can w->dir ever be out of 0-3 while 11953-11956 plays? If never, the NM_UNDECOMPILED can stay.
24. **`state_04_run_rebound`** (nm_run.cpp:979): The header calls steps 3/4 'the grab of the ropes'. The owner tags 11955 (step 1 -> 3, on chance_roll(3) with B/L/R but not A newly pressed in the first 3 frames of the first rebound) as 'running rope rebound', and step 4 ends with move_event 0x44 (generic move 0x8014DB00[4], hit_move_copy(w,w), apply_damage(rec_a, w)). What do 11955 and 11956 look like compared with the plain rebound 11953/11954 (untagged), and is step 4 a self-damaging rope stumble or taunt? (2026-12-20, emulator: with B / L / R the runner stops at the ropes and does not relaunch; `movement.md`. What the two animations look like is still open.)
25. **`state_0D_shove`** (nm_run.cpp:1589): Undecompiled path (state_counter & 0x3FF == 0): the asm skips all bounds setup (w->bounds_override keeps whatever it had), copies w->bounds_override to the other, and calls wrestler_set_anim(w, s0, 2) where s0 is never set in this function on that path, i.e. the dispatcher's callee-saved s0 leftover; then state_step++ and falls into step 1. The C calls NM_UNDECOMPILED and then uses `a` uninitialised. To decomp it, the dispatcher's s0 at the state-handler call must be known. Can state 0x0D ever be entered with state_counter bits 0x3FF all clear? (Check who sets state 0x0D and its counter.)
26. **`state_99_roll`** (nm_run.cpp:1961): NM_UNDECOMPILED path: when anim_id at step 1's end is < 12135 or >= 12139, the asm still calls wrestler_set_anim(w, s2, 1) and angle_diff(s1, facing) / anim frames, with s1 / s2 the callee-saved registers as the dispatcher (wrestler_update / wrestler_tick) left them, then sets step_vec by dir and step++ as usual. Step 0 always starts 12135-12138, so this needs anim_id to change between step 0 and the end of step 1. Can anything (a hit or anim_end_apply chaining) change anim_id while in 0x99 step 1 without leaving the state?
27. **`state_1B_taunt`** (nm_stand.cpp:1276): Who reaches state 0x1B with call_flags 0x01, and what do 12958-12961 show? Watch 12958, 12960 and 12961 in the viewer, and in a match with a guest referee press each d-pad direction while call_flags 0x01 is set. The point is to tell whether these are referee gestures or taunts, since 12959 is tagged as a head-slam.
28. **`state_00_pre_bell`** (nm_stand.cpp:1893): At the bell a wrestler with flags_e9 0x04 plays 12959 and goes to state 0x1B (Taunt) at step 1 with state_counter 4. The C comment calls it 'a corner start'; the owner's tag for 12959 is 'slamming two peoples heads together', which does not fit a lone pre-bell start. Which matches set flags_e9 0x04 (from the match-type table 0x80146450 in nm_frame.cpp), and what does 12959 look like when it plays here?
29. **`state_92_illegal_return`** (nm_tag.cpp:661): For a floor wrestler (location 0x44) whose ring_zone (+0x60) is not 0-3, the asm jumps to 0x8011FC6C with path (s0) = 0 and target y = 0 (sw zero,20(sp)), but target x/z are whatever is left at sp+16 / sp+24 from earlier calls; it then runs segment_distance, the <10 climb check (zone_info = 0, state 0x6F) and walk_to_angle(trunc seg[7]) exactly as for a valid side. The C stops at NM_UNDECOMPILED.
30. **`walk_vector`** (nm_walk.cpp:331): In finisher mode dir 1 (step_vec.y = 0x801451E4 = -2.61, i.e. down) returns 12815, and nm_walk.cpp:653-675 also plays 12815 while going down; the owner's tag for 12815 reads 'climbing up cage, looping animation'. Which is it? Look at 12814-12817 in the viewer: is 12815 the downward climb (played as a loop it may look like climbing up), and are 12814 / 12816 / 12817 up / along / along?
31. **`walk_speed`** (nm_walk.cpp:26): NM_UNDECOMPILED path: for a speed class (lb attrs+0) other than 1, 2, 3 (0, negative, or above 3) the asm sets the threshold pointer s0 = the caller's v1 and then runs the same loop (compare *(f32*)s0 <= region_condition(w,3), s0 += 4, class--) and indexes the speed table 0x8014DBB0 + 8 x class. Does any wrestler have speed class 0 (attrs byte +0)? If so, each caller's v1 at the call is needed (callers: nm_run, nm_frame, nm_grapple, nm_tag, nm_ai).
32. **`state_C5_cage_escape`** (nm_walk.cpp:670): The tag for 12815 says 'climbing up cage, looping animation', but the code plays it only while moving down: here after going over the top with step_vec.y = -2.61 (descending the outside), and in walk_move / walk_vector as 12814 + dir with dir 1 = down in finisher mode (step_vec.y = 0x801451E4 = -2.61). Finisher-mode up is 12814. Does 12815 look like a down-climb when watched closely (or is it an up-climb the game plays while sliding down)? Compare 12814 vs 12815 in the viewer.

## Animations with no viewer tag

589 animation ids the decomp starts that `anim_tags.json` does not describe, with the function and step that plays each. Tagging these lets the state handlers that use them be annotated.

| Animation | Played by | When |
|---|---|---|
| 11737 | `anim_pick_hurt_b` | style 0 idle |
| 11738 | `anim_pick_hurt_b` | style 1 idle |
| 11739 | `anim_pick_hurt_b` | style 2 idle |
| 11740 | `anim_pick_hurt_b` | style 3 idle |
| 11741 | `anim_pick_hurt_b` | style 4 idle |
| 11742 | `anim_pick_hurt_b` | style 5 idle |
| 11743 | `anim_pick_hurt_b` | style 6 idle |
| 11746 | `anim_pick_hurt_b` | hurt idle, weakest region 0 under 15 |
| 11747 | `anim_pick_hurt_b` | hurt idle, weakest region 1 under 15 |
| 11748 | `anim_pick_hurt_b` | hurt idle, weakest region 2 under 15 |
| 11749 | `anim_pick_hurt_b` | hurt idle, weakest region 3 under 15 |
| 11752 | `anim_pick_hurt` | style 0 walk set, +0..+5 by direction sector (11752-11757) |
| 11758 | `anim_pick_hurt` | style 1 walk set, +0..+5 by direction sector (11758-11763) |
| 11764 | `anim_pick_hurt` | style 2 walk set, +0..+5 by direction sector (11764-11769) |
| 11770 | `anim_pick_hurt` | style 3 walk set, +0..+5 by direction sector (11770-11775) |
| 11776 | `anim_pick_hurt` | style 4 walk set, +0..+5 by direction sector (11776-11781) |
| 11782 | `anim_pick_hurt` | style 5 walk set, +0..+5 by direction sector (11782-11787) |
| 11788 | `anim_pick_hurt` | style 6 walk set, +0..+5 by direction sector (11788-11793) |
| 11797 | `anim_pick_hurt` | hurt walk set, weakest region 0 under 15 condition, +0..+5 by sector (11797-11802) |
| 11803 | `anim_pick_hurt` | hurt walk set, weakest region 1 under 15 condition, +0..+5 by sector (11803-11808) |
| 11809 | `anim_pick_hurt` | hurt walk set, weakest region 2 under 15 condition, +0..+5 by sector (11809-11814) |
| 11815 | `anim_pick_hurt` | hurt walk set, weakest region 3 under 15 condition, +0..+5 by sector (11815-11820) |
| 11821 | `walk_step` | flags8a 0x20: walking into a dazed (0x32) opponent, facing it within 23 and the d-pad within 257 of facing |
| 11835 | `anim_pick` | default |
| 11836 | `anim_pick` | traits 0x200 |
| 11837 | `anim_pick` | location 0x02 (apron?) with flags8a 0x04 |
| 11838 | `anim_pick` | location 0x02 without flags8a 0x04 |
| 11839 | `anim_pick` | traits 0x200 with flags86 0x20; also table 0x8014DB30 styles 0-3 |
| 11840 | `anim_pick` | table 0x8014DB30 style 4 |
| 11841 | `anim_pick` | table 0x8014DB30 style 5 |
| 11842 | `anim_pick` | table 0x8014DB30 style 6 |
| 11843 | `anim_pick` | location 0x02 with flags8a 0x04 |
| 11844 | `anim_pick` | location 0x02 without flags8a 0x04 |
| 11845 | `anim_pick` | traits 0x400 |
| 11846 | `anim_pick` | default |
| 11847 | `anim_pick` | traits 0x200 |
| 11848 | `anim_pick` | location 0x02 with flags8a 0x04 |
| 11849 | `anim_pick` | location 0x02 without flags8a 0x04 |
| 11863 | `anim_pick` | table 0x8014DB40, styles 0,4,5,6 |
| 11864 | `anim_pick` | table 0x8014DB40, styles 1,2,3 |
| 11865 | `anim_pick` | weakest region 0 under 15 |
| 11866 | `anim_pick` | weakest region 1 under 15 |
| 11867 | `anim_pick` | weakest region 2 under 15 |
| 11868 | `anim_pick` | weakest region 3 under 15 |
| 11870 | `anim_pick` | table 0x8014DB50, styles 0,4,5,6 |
| 11871 | `anim_pick` | table 0x8014DB50, styles 1,2,3 |
| 11872 | `anim_pick` | weakest region 0 under 15 |
| 11873 | `anim_pick` | weakest region 1 under 15 |
| 11874 | `anim_pick` | weakest region 2 under 15 |
| 11875 | `anim_pick` | weakest region 3 under 15 |
| 11882 | `state_6D_grapple_deflected` | step 0: deflector's 11881 + 1 |
| 11890 | `floor_grapple_anim` | step 0 (floor_grapple_anim): flags78 0x20000 and 0x4000000: the apron variant with no move, mode 3 |
| 11891 | `floor_grapple_anim` | step 0 (floor_grapple_anim): opponent flags78 0x20000 and 0x4000000, mode 6; state 0x87 step 2 move_event 591 |
| 11892 | `grapple_attempt_start_anim` | step 3, default reach, not finisher mode (flags78 0x01 clear), not strong |
| 11893 | `grapple_attempt_start_anim` | step 3, default reach, strong (flags78 0x04) |
| 11896 | `grapple_attempt_start_anim` | step 3, default reach in finisher mode (flags78 0x01), not strong |
| 11897 | `grapple_attempt_start_anim` | step 3, default reach in finisher mode, strong |
| 11902 | `grapple_attempt_start_anim` | step 3, attacker on the apron (location 0x02), not strong |
| 11903 | `grapple_attempt_start_anim` | step 3, attacker on the apron, strong (flags78 0x04) |
| 11904 | `state_50_grapple_attempt` | step 8 (running grab 0x68 / 0x69 from nm_run.cpp:533), unless both share a location bit 0x3C5 and the opponent's frame_flags lack 0x19 (then the move's style anim) |
| 11906 | `grapple_defender_anim`, `state_52_grapple_defender` | step 0 pose, attacker flags78 0x800 without 0x80 (front lock-up); step 10 end, a->anim_id + 1 when the attacker has gone back to the front hold 11905 |
| 11914 | `grapple_defender_anim` | step 0 pose, attacker flags78 0x100 without 0x80 (slumped in the corner, from the front) |
| 11918 | `grapple_defender_anim` | step 0 pose, attacker flags78 0x100/0x80 (slumped in the corner, from behind) |
| 11922 | `grapple_defender_anim` | step 0 pose, attacker flags78 0x200 (defender on the apron, across the ropes) |
| 11926 | `grapple_defender_anim` | step 0 pose, attacker flags78 0x400 (attacker on the apron), slides to 82.5 from it |
| 11929 | `state_51_grapple_attacker` | step 10, the walk round from the front lock-up (flags78 0x80 clear) |
| 11930 | `state_52_grapple_defender` | step 9, a->anim_id + 1 while the attacker plays 11929 (walk round from the front) |
| 11934 | `state_52_grapple_defender` | step 9, a->anim_id + 1 while the attacker plays 11933 (walk round from behind) |
| 11938 | `grapple_defender_anim` | step 0 pose, attacker flags78 0x200000 (the clash): the attacker's anim_id + 1, i.e. 11938 when the attacker already set 11937 |
| 11953 | `rope_rebound_slide`, `state_04_run_rebound` | step 0, no weapon: into the ropes; uses the same slide table as 11955 (0x80145060); a rebound variant |
| 11954 | `rope_rebound_slide`, `state_04_run_rebound` | step 1 end: anim_id + 1 after 11953 (off the ropes); uses the slower slide table 0x80145078 |
| 11956 | `rope_rebound_slide`, `state_04_run_rebound` | step 3 after 11955 ends; uses the slower slide table 0x80145078 |
| 11957 | `state_04_run_rebound` | step 0 weapon with move_anim -1 (2*-1+11959); also step 6 corner bounce 11958 - 1 |
| 11958 | `state_04_run_rebound` | step 5 no weapon: corner bounce turn |
| 11959 | `state_04_run_rebound` | step 0 weapon variants 11959/11961/11963/11965 (2*k+11959), each followed by +1 (11960/11962/11964/11966) in step 1 |
| 11971 | `state_04_run_rebound` | step 5 weapon variants 11970-11974 (11971 + move_anim), then step 6 anim - 4 (11966-11970) |
| 11982 | `state_0C_whip_runner` | step 0: whipper's 11981 + 1 (being whipped) |
| 11984 | `state_0C_whip_runner` | step 1 / step 3 end: whipper's 11983 + 1 (sent running) |
| 11988 | `state_0C_whip_runner` | step 1 end: whipper's 11987 + 1; step 2 tests for it (event 594) |
| 11990 | `state_0C_whip_runner` | step 0: whipper's 11989 + 1 (resisting the whip, then step 6) |
| 11992 | `state_0C_whip_runner` | step 0: whipper's 11991 + 1 (whipped out of the corner) |
| 11994 | `state_0C_whip_runner` | step 0: whipper's 11993 + 1 (resisting the whip in the corner, then step 6) |
| 11996 | `state_0E_shoved` | step 0, attacker's anim + 1 when attacker plays 11995 (counter 0x01) |
| 11998 | `state_0E_shoved` | step 0, attacker's anim + 1 when attacker plays 11997 (counter 0x02) |
| 12001 | `state_0C_whip_runner` | step 4: reversal at the corner / ropes on the impact frame with flags_f0 0x04, played by the runner (new whipper) |
| 12002 | `state_0C_whip_runner` | step 4: reversal at the corner / ropes, played by the original whipper |
| 12004 | `state_15_run_into_corner` | step 1 end of 12005 when the mash chance_roll succeeded (state_counter 0x02) |
| 12009 | `state_12_apron_lockup_pushed` | step 0: attacker's start anim + 1 |
| 12010 | `state_11_apron_lockup_c_down` | step 1: the walk, after the grab ends |
| 12011 | `state_12_apron_lockup_pushed` | step 1: attacker's walk anim + 1 (presumably; read when its own frames end) |
| 12012 | `state_11_apron_lockup_c_down` | step 2: end of the ropes (state_flags 0x02, opponent flags_f0 0x04 clear) |
| 12013 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x02 (its anim + 1) |
| 12014 | `state_11_apron_lockup_c_down` | step 2: someone there / pushed (state_flags 0x04) |
| 12015 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x04 (its anim + 1) |
| 12017 | `state_12_apron_lockup_pushed` | step 0: attacker's start anim + 1 |
| 12018 | `state_11_apron_lockup_c_down` | step 1: the walk, after the grab ends |
| 12019 | `state_12_apron_lockup_pushed` | step 1: attacker's walk anim + 1 (presumably; read when its own frames end) |
| 12020 | `state_11_apron_lockup_c_down` | step 2: end of the ropes (state_flags 0x02, opponent flags_f0 0x04 clear) |
| 12021 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x02 (its anim + 1) |
| 12022 | `state_11_apron_lockup_c_down` | step 2: someone there / pushed (state_flags 0x04) |
| 12023 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x04 (its anim + 1) |
| 12025 | `state_12_apron_lockup_pushed` | step 0: attacker's start anim + 1 |
| 12026 | `state_11_apron_lockup_c_down` | step 1: the walk, after the grab ends |
| 12027 | `state_12_apron_lockup_pushed` | step 1: attacker's walk anim + 1 (presumably; read when its own frames end) |
| 12028 | `state_11_apron_lockup_c_down` | step 2: end of the ropes (state_flags 0x02, opponent flags_f0 0x04 clear) |
| 12029 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x02 (its anim + 1) |
| 12030 | `state_11_apron_lockup_c_down` | step 2: someone there / pushed (state_flags 0x04) |
| 12031 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x04 (its anim + 1) |
| 12033 | `state_12_apron_lockup_pushed` | step 0: attacker's start anim + 1 |
| 12034 | `state_11_apron_lockup_c_down` | step 1: the walk, after the grab ends |
| 12035 | `state_12_apron_lockup_pushed` | step 1: attacker's walk anim + 1 (presumably; read when its own frames end) |
| 12036 | `state_11_apron_lockup_c_down` | step 2: end of the ropes (state_flags 0x02, opponent flags_f0 0x04 clear) |
| 12037 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x02 (its anim + 1) |
| 12038 | `state_11_apron_lockup_c_down` | step 2: someone there / pushed (state_flags 0x04) |
| 12039 | `state_12_apron_lockup_pushed` | step 2: attacker's state_flags 0x04 (its anim + 1) |
| 12040 | `state_D0_drag` | step 0 (start, while pair_slide_step brings the other into place) |
| 12050 | `state_18_corner_slump` | step 0, every frame while turning to the corner facing (flags8a bit 0 clear) |
| 12051 | `state_18_corner_slump` | step 0 turning, flags8a bit 0 set |
| 12052 | `state_18_corner_slump` | step 0 once turned (unless the 12060 branch); step 1 waits for it to end, then move 13 damage |
| 12053 | `state_18_corner_slump` | as 12052, flags8a bit 0 set |
| 12056 | `state_18_corner_slump` | step 3, the slump held through step 4's escape count (mode 0) |
| 12057 | `state_18_corner_slump` | as 12056, flags8a bit 0 set |
| 12058 | `state_18_corner_slump` | step 4 when recover_tick succeeds and ctx->in_byte is 0 (mode 0), or at once when eliminated (mode 2) |
| 12059 | `state_18_corner_slump` | as 12058, flags8a bit 0 set |
| 12062 | `state_2D_knocked_down` | step 0, hit_flags 0x10 with chance_roll kind 16 failing (step 1 sets frame_flags 0x01 for 12062/12063) |
| 12064 | `state_2D_knocked_down` | step 0, hit_flags 0x20 / 0x4, or knockdown roll kind 16 succeeding |
| 12067 | `state_3B_pair_receiver` | step 0, attacker anim 12066 + 1 |
| 12069 | `state_3B_pair_receiver` | step 0, attacker anim 12068 + 1 |
| 12071 | `state_3B_pair_receiver` | step 0, attacker anim 12070 + 1 |
| 12073 | `state_3B_pair_receiver` | step 0, attacker anim 12072 + 1 |
| 12075 | `state_3F_corner_reversal` | step 0 non-reversal, attacker anim 12074 + 1 |
| 12078 | `state_3B_pair_receiver` | step 0, attacker anim 12077 + 1 |
| 12079 | `state_2D_knocked_down` | step 0, hit_flags 0x1 with chance_roll kind 17 failing (step 1 sets frame_flags 0x08) |
| 12080 | `state_2D_knocked_down` | step 0, hit_flags 0x2, or 0x1 with chance_roll kind 17 succeeding |
| 12084 | `state_0A_turnbuckle_perch` | step 0 from the ring: 12084 + k, k = 0 (move record flag 0x20 bit 0x08 set, attrs+0x34 bit 0 clear) |
| 12085 | `state_0A_turnbuckle_perch` | step 0 from the ring: k = 1 (record flag 0x08 set, attrs+0x34 bit 0 set) |
| 12086 | `state_0A_turnbuckle_perch` | step 0 from the ring: k = 2 (record flag 0x08 clear, attrs+0x34 bit 0 clear) |
| 12087 | `state_0A_turnbuckle_perch` | step 0 from the ring: k = 3 (record flag 0x08 clear, attrs+0x34 bit 0 set) |
| 12089 | `state_0A_turnbuckle_perch` | step 3 getting down after a ring climb with k 2 / 3 |
| 12090 | `state_0A_turnbuckle_perch` | step 3 getting down (state_counter 0x02) after a ring climb with k 0 / 1 |
| 12091 | `state_79_dive` | step 0, after the move's animation and dive_aim; set with mode 9 from a ladder (location 0x08), else mode 1 |
| 12097 | `state_0A_turnbuckle_perch` | step 3 getting down after the apron climb to the left (aux_timer 5: 12094 / 12096) |
| 12098 | `state_0A_turnbuckle_perch` | step 3 getting down after the apron climb from the right (aux_timer 4: 12093 / 12095) |
| 12100 | `state_52_grapple_defender` | step 4, attacker flags78 0x100 + move flag 0x100000 (corner hoist), attacker 0x80 clear: defender side of 12099 |
| 12102 | `state_52_grapple_defender` | step 4, as 12100 with attacker flags78 0x80: defender side of 12101 |
| 12103 | `state_72_rope_taunt` | step 0 when attrs +0x38 has 0x1000 (the lead-in to the springboard aerial, move 268) |
| 12105 | `state_4C_block` | step 3, the kick caught while blocking |
| 12106 | `state_31_down` | step 7, flags8a 0x01 clear and the attacker's move record +0x20 bit 0x10 set (else 12107); mode 6 |
| 12109 | `state_6E_drop_down` | step 1 out through the ropes, default; step 2 then 12110 (+1) / 12111 (+2: end_flags 0x01, C-up by one who may leave, or a tag partner) |
| 12112 | `state_6E_drop_down` | step 1 out through the ropes, health_eff >= 128 and attrs 0x38000; step 2 then 12113 / 12114 |
| 12115 | `state_6E_drop_down` | step 1 out through the ropes, attrs+0x34 0x10000; step 2 then plays 12116 / 12117 |
| 12119 | `state_6F_climb_onto` | step 1 from the floor onto the apron (no attrs 0x80000); step 2 then 12120 (+1), or with C-up by the illegal man into the ring 12121 (+2) / 12118 (-1, attrs 0x10000) |
| 12122 | `state_6F_climb_onto` | step 0 from the apron into the ring, health_eff < 128 or no attrs 0x78000 |
| 12123 | `state_6F_climb_onto` | step 0 from the apron into the ring, attrs 0x8000 |
| 12124 | `state_6F_climb_onto` | step 0 from the apron into the ring, attrs+0x34 0x10000 |
| 12125 | `state_6F_climb_onto` | step 0 from the apron into the ring, attrs 0x20000 |
| 12126 | `state_6F_climb_onto` | step 0 from the apron into the ring, attrs 0x40000 |
| 12127 | `state_6F_climb_onto` | step 0 from the apron into the ring, attrs 0x80000 |
| 12129 | `state_6E_drop_down` | step 1 out through the ropes, attrs+0x34 0x80000; step 2 then 12130 / 12131 |
| 12132 | `state_6F_climb_onto` | step 1 from the floor onto the apron, attrs 0x80000; step 2 then 12133 (+1), 12134 (+2) or 12131 (-1, attrs 0x10000) |
| 12135 | `state_99_roll` | step 0, flags8a 0x01 clear, angle to the side <= 0 |
| 12136 | `state_99_roll` | step 0, flags8a 0x01 set, angle to the side >= 1 |
| 12137 | `state_99_roll` | step 0, flags8a 0x01 clear, angle to the side > 0 |
| 12138 | `state_99_roll` | step 0, flags8a 0x01 set, angle to the side < 1 |
| 12141 | `state_99_roll` | step 2 end after the 12139 roll (anim_id + 2) |
| 12142 | `state_99_roll` | step 2 end after the 12140 roll (anim_id + 2) |
| 12143 | `state_70_over_ropes` | step 0 from the ring, chance_check(200) passes (out to the floor), hit_flags 0x2000000 |
| 12144 | `state_70_over_ropes` | step 0 from the ring, out to the floor, hit_flags 0x2000000 clear |
| 12145 | `state_70_over_ropes` | step 0 from the ring, onto the apron, hit_flags 0x2000000 |
| 12146 | `state_70_over_ropes` | step 0 from the ring, onto the apron, hit_flags 0x2000000 clear |
| 12151 | `state_70_over_ropes` | step 0, state_counter 0x01 (cage escape), g_match_type 0x10000 clear |
| 12152 | `state_70_over_ropes` | step 0, state_counter 0x01, g_match_type 0x10000 set |
| 12153 | `get_up_anim` | face up, not slouched, variant +0..+3 by finisher_heat / health |
| 12154 | `get_up_anim` | face up, not slouched, variant +0..+3 by finisher_heat / health |
| 12155 | `get_up_anim` | face up, not slouched, variant +0..+3 by finisher_heat / health |
| 12156 | `get_up_anim` | face up, not slouched, variant +0..+3 by finisher_heat / health |
| 12158 | `get_up_anim` | face down (flags8a 0x01), not slouched, variant +0..+3 |
| 12159 | `get_up_anim` | face down (flags8a 0x01), not slouched, variant +0..+3 |
| 12160 | `get_up_anim` | face down (flags8a 0x01), not slouched, variant +0..+3 |
| 12161 | `get_up_anim` | face down (flags8a 0x01), not slouched, variant +0..+3 |
| 12162 | `state_31_down`, `state_70_over_ropes` | step 1 end, on the floor, health_eff < 25, count allowed, face up; step 5 (stay-down), flags8a 0x01 clear; mode 6 ('slumped pose' per comment) |
| 12163 | `state_31_down`, `state_70_over_ropes` | step 1 end, on the floor, health_eff < 25, count allowed, face down (flags8a 0x01); step 5 (stay-down), flags8a 0x01 set; mode 6 |
| 12166 | `get_up_anim` | not slouched; 12166 face up, 12167 face down |
| 12167 | `get_up_anim` | not slouched; 12166 face up, 12167 face down |
| 12173 | `state_42_cover_from_standing`, `state_46_ground_grapple_approach` | step 0 under flags8a 0x08 (instead of the anim_pick walk); step 0 when flags8a 0x08 is set (already at the opponent); otherwise anim_pick picks the walk |
| 12174 | `state_38_pickup_attacker` | row 0 (left side) entry 1: step 3 lift (R held) |
| 12175 | `state_39_pickup_defender` | attacker's 12174 + 1 (row 0 entry 1: step 3 lift (R held)) |
| 12176 | `state_38_pickup_attacker` | row 1 (right side) entry 1: step 3 lift (R held) |
| 12177 | `state_39_pickup_defender` | attacker's 12176 + 1 (row 1 entry 1: step 3 lift (R held)) |
| 12178 | `state_38_pickup_attacker` | row 0 (left side) entry 2: step 4 finish |
| 12179 | `state_39_pickup_defender` | attacker's 12178 + 1 (row 0 entry 2: step 4 finish) |
| 12180 | `state_38_pickup_attacker` | row 1 (right side) entry 2: step 4 finish |
| 12181 | `state_39_pickup_defender` | attacker's 12180 + 1 (row 1 entry 2: step 4 finish) |
| 12182 | `state_38_pickup_attacker` | row 0 (left side) entry 3: step 4 finish when state_flags 0x02 |
| 12183 | `state_39_pickup_defender` | attacker's 12182 + 1 (row 0 entry 3: step 4 finish when state_flags 0x02) |
| 12184 | `state_38_pickup_attacker` | row 1 (right side) entry 3: step 4 finish when state_flags 0x02 |
| 12185 | `state_39_pickup_defender` | attacker's 12184 + 1 (row 1 entry 3: step 4 finish when state_flags 0x02) |
| 12186 | `state_38_pickup_attacker` | row 3 (right side, face down) entry 1: step 3 lift (R held) |
| 12187 | `state_39_pickup_defender` | attacker's 12186 + 1 (row 3 entry 1: step 3 lift (R held)) |
| 12188 | `state_38_pickup_attacker` | row 2 (left side, face down) entry 1: step 3 lift (R held) |
| 12189 | `state_39_pickup_defender` | attacker's 12188 + 1 (row 2 entry 1: step 3 lift (R held)) |
| 12190 | `state_38_pickup_attacker` | row 3 (right side, face down) entry 2: step 4 finish |
| 12191 | `state_39_pickup_defender` | attacker's 12190 + 1 (row 3 entry 2: step 4 finish) |
| 12192 | `state_38_pickup_attacker` | row 2 (left side, face down) entry 2: step 4 finish |
| 12193 | `state_39_pickup_defender` | attacker's 12192 + 1 (row 2 entry 2: step 4 finish) |
| 12194 | `state_38_pickup_attacker` | row 3 (right side, face down) entry 3: step 4 finish when state_flags 0x02 |
| 12195 | `state_39_pickup_defender` | attacker's 12194 + 1 (row 3 entry 3: step 4 finish when state_flags 0x02) |
| 12196 | `state_38_pickup_attacker` | row 2 (left side, face down) entry 3: step 4 finish when state_flags 0x02 |
| 12197 | `state_39_pickup_defender` | attacker's 12196 + 1 (row 2 entry 3: step 4 finish when state_flags 0x02) |
| 12198 | `state_38_pickup_attacker` | row 0 (left side) entry 4: step 3 let-go (R released, step 7) |
| 12199 | `state_39_pickup_defender` | attacker's 12198 + 1 (row 0 entry 4: step 3 let-go (R released, step 7)) |
| 12200 | `state_38_pickup_attacker` | row 1 (right side) entry 4: step 3 let-go (R released, step 7) |
| 12201 | `state_39_pickup_defender` | attacker's 12200 + 1 (row 1 entry 4: step 3 let-go (R released, step 7)) |
| 12202 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_30_settle`, `state_31_down` | end pose 44 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 pose 44 (table 0x8014DA98); step 0 with tko_flags 0x08, end_pose 44 (table 0x8014DA98); step 1: lying animation  |
| 12206 | `state_38_pickup_attacker` | sitting row 0 (left side) entry 0: step 2 lift (opponent sitting) |
| 12207 | `state_39_pickup_defender` | attacker's 12206 + 1 (sitting row 0 entry 0: step 2 lift (opponent sitting)) |
| 12208 | `state_38_pickup_attacker` | sitting row 1 (right side) entry 0: step 2 lift (opponent sitting) |
| 12209 | `state_39_pickup_defender` | attacker's 12208 + 1 (sitting row 1 entry 0: step 2 lift (opponent sitting)) |
| 12210 | `state_38_pickup_attacker` | sitting row 0 (left side) entry 1: step 4 finish |
| 12211 | `state_39_pickup_defender` | attacker's 12210 + 1 (sitting row 0 entry 1: step 4 finish) |
| 12212 | `state_38_pickup_attacker` | sitting row 1 (right side) entry 1: step 4 finish |
| 12213 | `state_39_pickup_defender` | attacker's 12212 + 1 (sitting row 1 entry 1: step 4 finish) |
| 12214 | `state_38_pickup_attacker` | sitting row 0 (left side) entry 2: step 4 finish when state_flags 0x02 |
| 12215 | `state_39_pickup_defender` | attacker's 12214 + 1 (sitting row 0 entry 2: step 4 finish when state_flags 0x02) |
| 12216 | `state_38_pickup_attacker` | sitting row 1 (right side) entry 2: step 4 finish when state_flags 0x02 |
| 12217 | `state_39_pickup_defender` | attacker's 12216 + 1 (sitting row 1 entry 2: step 4 finish when state_flags 0x02) |
| 12220 | `get_up_anim` | slouched (flags80 0x10) face up, variant +0..+2 |
| 12221 | `get_up_anim` | slouched (flags80 0x10) face up, variant +0..+2 |
| 12222 | `get_up_anim` | slouched (flags80 0x10) face up, variant +0..+2 |
| 12223 | `state_38_pickup_attacker` | row 3 (right side, face down) entry 4: step 3 let-go (R released, step 7) |
| 12224 | `state_39_pickup_defender` | attacker's 12223 + 1 (row 3 entry 4: step 3 let-go (R released, step 7)) |
| 12225 | `state_38_pickup_attacker` | row 2 (left side, face down) entry 4: step 3 let-go (R released, step 7) |
| 12226 | `state_39_pickup_defender` | attacker's 12225 + 1 (row 2 entry 4: step 3 let-go (R released, step 7)) |
| 12227 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_30_settle`, `state_31_down` | end pose 45 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 pose 45; step 0 with tko_flags 0x08, end_pose 45 (table 0x8014DA98); step 1: lying animation for end_pose 45 (ta |
| 12231 | `state_38_pickup_attacker` | sitting row 3 (right side, face down) entry 0: step 2 lift (opponent sitting) |
| 12232 | `state_39_pickup_defender` | attacker's 12231 + 1 (sitting row 3 entry 0: step 2 lift (opponent sitting)) |
| 12233 | `state_38_pickup_attacker` | sitting row 2 (left side, face down) entry 0: step 2 lift (opponent sitting) |
| 12234 | `state_39_pickup_defender` | attacker's 12233 + 1 (sitting row 2 entry 0: step 2 lift (opponent sitting)) |
| 12235 | `state_38_pickup_attacker` | sitting row 3 (right side, face down) entry 1: step 4 finish |
| 12236 | `state_39_pickup_defender` | attacker's 12235 + 1 (sitting row 3 entry 1: step 4 finish) |
| 12237 | `state_38_pickup_attacker` | sitting row 2 (left side, face down) entry 1: step 4 finish |
| 12238 | `state_39_pickup_defender` | attacker's 12237 + 1 (sitting row 2 entry 1: step 4 finish) |
| 12239 | `state_38_pickup_attacker` | sitting row 3 (right side, face down) entry 2: step 4 finish when state_flags 0x02 |
| 12240 | `state_39_pickup_defender` | attacker's 12239 + 1 (sitting row 3 entry 2: step 4 finish when state_flags 0x02) |
| 12241 | `state_38_pickup_attacker` | sitting row 2 (left side, face down) entry 2: step 4 finish when state_flags 0x02 |
| 12242 | `state_39_pickup_defender` | attacker's 12241 + 1 (sitting row 2 entry 2: step 4 finish when state_flags 0x02) |
| 12245 | `get_up_anim` | slouched face down, variant +0..+2 |
| 12246 | `get_up_anim` | slouched face down, variant +0..+2 |
| 12247 | `get_up_anim` | slouched face down, variant +0..+2 |
| 12248 | `state_38_pickup_attacker` | row 0 (left side) entry 0: step 2 reach (start) |
| 12249 | `state_39_pickup_defender` | attacker's 12248 + 1 (row 0 entry 0: step 2 reach (start)) |
| 12250 | `state_38_pickup_attacker` | row 1 (right side) entry 0: step 2 reach (start) |
| 12251 | `state_39_pickup_defender` | attacker's 12250 + 1 (row 1 entry 0: step 2 reach (start)) |
| 12252 | `state_38_pickup_attacker` | row 3 (right side, face down) entry 0: step 2 reach (start) |
| 12253 | `state_39_pickup_defender` | attacker's 12252 + 1 (row 3 entry 0: step 2 reach (start)) |
| 12254 | `state_38_pickup_attacker` | row 2 (left side, face down) entry 0: step 2 reach (start) |
| 12255 | `state_39_pickup_defender` | attacker's 12254 + 1 (row 2 entry 0: step 2 reach (start)) |
| 12256 | `state_42_cover_from_standing` | step 5, turn-over of a face-down opponent, dir 0 (12256 + 10*dir) |
| 12266 | `state_42_cover_from_standing` | step 5, dir 1 |
| 12276 | `state_42_cover_from_standing` | step 5, dir 2 |
| 12286 | `state_42_cover_from_standing` | step 5, dir 3 |
| 12327 | `state_47_ground_grappled` | step 1 on the attacker's state_flags 0x04: attacker's 12326 + 1 (face up) |
| 12328 | `state_46_ground_grapple_approach` | step 6 end: 12326 + 2 (face up, ground_side 0x01), loops in step 7 |
| 12329 | `state_47_ground_grappled` | step 3 end: attacker's 12328 + 1, loops in step 4 |
| 12332 | `state_46_ground_grapple_approach` | step 7 end of the drag (C-left released or the opponent escaped): 12328 + 4 |
| 12333 | `state_47_ground_grappled` | step 4 end on the attacker's state_flags 0x20: 12332 + 1, released from the drag |
| 12335 | `state_47_ground_grappled` | step 1 on state_flags 0x04: 12334 + 1 (face up) |
| 12336 | `state_46_ground_grapple_approach` | step 6 end: 12334 + 2 (face up), loops in step 7 |
| 12337 | `state_47_ground_grappled` | step 3 end: 12336 + 1, loops in step 4 |
| 12340 | `state_46_ground_grapple_approach` | step 7 end of the drag: 12336 + 4 |
| 12341 | `state_47_ground_grappled` | step 4 end on state_flags 0x20: 12340 + 1 |
| 12343 | `state_47_ground_grappled` | step 1 on state_flags 0x04: 12342 + 1 (face down) |
| 12344 | `state_46_ground_grapple_approach` | step 6 end: 12342 + 2 (face down, ground_side 0x01), loops in step 7 |
| 12345 | `state_47_ground_grappled` | step 3 end: 12344 + 1, loops in step 4 |
| 12348 | `state_46_ground_grapple_approach` | step 7 end of the drag: 12344 + 4 |
| 12349 | `state_47_ground_grappled` | step 4 end on state_flags 0x20: 12348 + 1 |
| 12351 | `state_47_ground_grappled` | step 1 on state_flags 0x04: 12350 + 1 (face down) |
| 12352 | `state_46_ground_grapple_approach` | step 6 end: 12350 + 2 (face down), loops in step 7 |
| 12353 | `state_47_ground_grappled` | step 3 end: 12352 + 1, loops in step 4 |
| 12356 | `state_46_ground_grapple_approach` | step 7 end of the drag: 12352 + 4 |
| 12357 | `state_47_ground_grappled` | step 4 end on state_flags 0x20: 12356 + 1 |
| 12358 | `state_36_cover_approach`, `state_42_cover_from_standing` | step 3, face down, side 0; step 3, face-up opponent, dir 0 (12358 + 2*dir) |
| 12360 | `state_36_cover_approach`, `state_42_cover_from_standing` | step 3, face down, side 1; step 3, face-up opponent, dir 1 |
| 12362 | `state_36_cover_approach`, `state_42_cover_from_standing` | step 3, face down, side 2; step 3, face-up opponent, dir 2 |
| 12364 | `state_36_cover_approach`, `state_42_cover_from_standing` | step 3, face down, side 3; step 3, face-up opponent, dir 3 |
| 12366 | `state_36_cover_approach` | step 3, face up, side 0 (table 0x80146190: offset z -130) |
| 12367 | `state_37_flipped` | step 1 on the attacker's state_flags 0x01: attacker's anim + 1 (12367 / 12369 / 12371 / 12373 face up, 12359 / 12361 / 12363 / 12365 face down) |
| 12368 | `state_36_cover_approach` | step 3, face up, side 1 (offset x -100, z -25) |
| 12370 | `state_36_cover_approach` | step 3, face up, side 2 (offset z 150) |
| 12372 | `state_36_cover_approach` | step 3, face up, side 3 (offset x 100, z -25) |
| 12375 | `state_8A_crowd_weapon_grab` | step 3, no weapon got, after 12374 |
| 12376 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 12374, family 0 (flags_ef 0x02/0x10) |
| 12377 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 12374, family 1 (flags_ef 0x04) |
| 12378 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 12374, family 2 (flags_ef 0x08) |
| 12380 | `state_8C_lift_object` | step 2 lifted, not a ladder, wrestler_move_anim 0 |
| 12381 | `state_8C_lift_object` | step 2 lifted, wrestler_move_anim 1 |
| 12382 | `state_8C_lift_object` | step 2 lifted, wrestler_move_anim 2 |
| 12383 | `state_8C_lift_object` | step 2 lifted, wrestler_move_anim 3 |
| 12396 | `anim_pick_hurt_b` | weapon family 0 idle (flags_ef 0x01) |
| 12397 | `anim_pick_hurt` | weapon family 0 walk set (flags_ef 0x01), +0..+5 by sector (12397-12402) |
| 12403 | `anim_pick_hurt_b` | weapon family 1 idle (flags_ef 0x01) |
| 12404 | `anim_pick_hurt` | weapon family 1 walk set (flags_ef 0x01), +0..+5 by sector (12404-12409) |
| 12410 | `anim_pick_hurt_b` | weapon family 2 idle (flags_ef 0x01) |
| 12411 | `anim_pick_hurt` | weapon family 2 walk set (flags_ef 0x01), +0..+5 by sector (12411-12416) |
| 12417 | `anim_pick_hurt_b` | weapon family 3 idle (flags_ef 0x01) |
| 12418 | `anim_pick_hurt` | weapon family 3 walk set (flags_ef 0x01), +0..+5 by sector (12418-12423) |
| 12426 | `state_67_counter_b_taken` | step 0: counterer's 12427 - 1 |
| 12427 | `state_66_counter_b` | step 0, held weapon kind 0 (wrestler_move_anim), no counter bit 0x1000 |
| 12428 | `state_67_counter_b_taken` | step 1 end: 12426 + 2 |
| 12429 | `state_66_counter_b` | step 1 end (after object_hand_over): 12427 + 2 |
| 12430 | `state_67_counter_b_taken` | step 0: counterer's 12431 - 1 |
| 12431 | `state_66_counter_b` | step 0, held weapon kind 0 (wrestler_move_anim), counter bit 0x1000 |
| 12432 | `state_67_counter_b_taken` | step 1 end: 12430 + 2 |
| 12433 | `state_66_counter_b` | step 1 end (after object_hand_over): 12431 + 2 |
| 12434 | `state_67_counter_b_taken` | step 0: counterer's 12435 - 1 |
| 12435 | `state_66_counter_b` | step 0, held weapon kind 1 (wrestler_move_anim), no counter bit 0x1000 |
| 12436 | `state_67_counter_b_taken` | step 1 end: 12434 + 2 |
| 12437 | `state_66_counter_b` | step 1 end (after object_hand_over): 12435 + 2 |
| 12438 | `state_67_counter_b_taken` | step 0: counterer's 12439 - 1 |
| 12439 | `state_66_counter_b` | step 0, held weapon kind 1 (wrestler_move_anim), counter bit 0x1000 |
| 12440 | `state_67_counter_b_taken` | step 1 end: 12438 + 2 |
| 12441 | `state_66_counter_b` | step 1 end (after object_hand_over): 12439 + 2 |
| 12442 | `state_67_counter_b_taken` | step 0: counterer's 12443 - 1 |
| 12443 | `state_66_counter_b` | step 0, held weapon kind 2 (wrestler_move_anim), no counter bit 0x1000 |
| 12444 | `state_67_counter_b_taken` | step 1 end: 12442 + 2 |
| 12445 | `state_66_counter_b` | step 1 end (after object_hand_over): 12443 + 2 |
| 12446 | `state_67_counter_b_taken` | step 0: counterer's 12447 - 1 |
| 12447 | `state_66_counter_b` | step 0, held weapon kind 2 (wrestler_move_anim), counter bit 0x1000 |
| 12448 | `state_67_counter_b_taken` | step 1 end: 12446 + 2 |
| 12449 | `state_66_counter_b` | step 1 end (after object_hand_over): 12447 + 2 |
| 12450 | `state_67_counter_b_taken` | step 0: counterer's 12451 - 1 |
| 12451 | `state_66_counter_b` | step 0, held weapon kind 3 (wrestler_move_anim), no counter bit 0x1000 |
| 12452 | `state_67_counter_b_taken` | step 1 end: 12450 + 2 |
| 12453 | `state_66_counter_b` | step 1 end (after object_hand_over): 12451 + 2 |
| 12454 | `state_67_counter_b_taken` | step 0: counterer's 12455 - 1 |
| 12455 | `state_66_counter_b` | step 0, held weapon kind 3 (wrestler_move_anim), counter bit 0x1000 |
| 12456 | `state_67_counter_b_taken` | step 1 end: 12454 + 2 |
| 12457 | `state_66_counter_b` | step 1 end (after object_hand_over): 12455 + 2 |
| 12461 | `state_8E_object_pair_move` | step 0, wrestler_move_anim 0 (object kind 0) |
| 12462 | `state_8E_object_pair_move` | step 0, wrestler_move_anim 1 |
| 12463 | `state_8E_object_pair_move` | step 0, wrestler_move_anim 2 |
| 12464 | `state_8E_object_pair_move` | step 0, wrestler_move_anim 3 (12460 if flags_ef bit 0 were clear) |
| 12466 | `state_91_weapon_pickup` | step 2 catch, wrestler_move_anim 0 (type bits 0x03 / 0x11) |
| 12467 | `state_91_weapon_pickup` | step 2 catch, wrestler_move_anim 1 (type bits 0x05) |
| 12468 | `state_91_weapon_pickup` | step 2 catch, wrestler_move_anim 2 (type bits 0x09) |
| 12469 | `state_91_weapon_pickup` | step 2 catch, wrestler_move_anim 3 (type bits 0x21) |
| 12470 | `state_6F_climb_onto` | step 1 from the floor onto the apron, illegal man with a weapon: 12470 + weapon family (12470-12473) |
| 12474 | `state_6E_drop_down` | step 1 from the ring holding a weapon it keeps: 12474 + weapon family (12474-12477) |
| 12478 | `anim_pick` | weapon family 0 |
| 12479 | `anim_pick` | weapon family 0 |
| 12480 | `anim_pick` | weapon family 0 |
| 12481 | `anim_pick` | weapon family 1 |
| 12482 | `anim_pick` | weapon family 1 |
| 12483 | `anim_pick` | weapon family 1 |
| 12484 | `anim_pick` | weapon family 2 |
| 12485 | `anim_pick` | weapon family 2 |
| 12486 | `anim_pick` | weapon family 2 |
| 12487 | `anim_pick`, `state_08_run_weapon_strike` | step 0 if no weapon held (wrestler_move_anim -1); likely unreachable; weapon family 3 |
| 12488 | `anim_pick` | weapon family 3 |
| 12489 | `anim_pick` | weapon family 3 |
| 12490 | `state_26_weapon_swing` | step 0, weapon family 0 |
| 12492 | `state_08_run_weapon_strike` | step 0, weapon family 0 (flags_ef 0x02 or 0x10, or none of 0x2-0x20) |
| 12493 | `state_28_weapon_ground_attack` | step 0, weapon family 0 |
| 12494 | `state_28_weapon_ground_attack`, `state_29_break_up` | step 0 with a weapon (flags_ef 0x01): generic move 104, 5*wrestler_move_anim + 12494, weapon kind 0; step 0 with a weapon, family 0 |
| 12495 | `state_26_weapon_swing` | step 0, weapon family 1 |
| 12497 | `state_08_run_weapon_strike` | step 0, weapon family 1 (flags_ef 0x04) |
| 12498 | `state_28_weapon_ground_attack` | step 0, weapon family 1 |
| 12499 | `state_28_weapon_ground_attack`, `state_29_break_up` | step 0 with a weapon (flags_ef 0x01): generic move 104, 5*wrestler_move_anim + 12494, weapon kind 1; step 0 with a weapon, family 1 |
| 12500 | `state_26_weapon_swing` | step 0, weapon family 2 |
| 12502 | `state_08_run_weapon_strike` | step 0, weapon family 2 (flags_ef 0x08) |
| 12503 | `state_28_weapon_ground_attack` | step 0, weapon family 2 |
| 12504 | `state_28_weapon_ground_attack`, `state_29_break_up` | step 0 with a weapon (flags_ef 0x01): generic move 104, 5*wrestler_move_anim + 12494, weapon kind 2; step 0 with a weapon, family 2 |
| 12505 | `state_26_weapon_swing` | step 0, weapon family 3 |
| 12507 | `state_08_run_weapon_strike` | step 0, weapon family 3 (flags_ef 0x20) |
| 12508 | `state_28_weapon_ground_attack` | step 0, weapon family 3 |
| 12509 | `state_28_weapon_ground_attack`, `state_29_break_up` | step 0 with a weapon (flags_ef 0x01): generic move 104, 5*wrestler_move_anim + 12494, weapon kind 3; step 0 with a weapon, family 3 |
| 12510 | `state_1B_taunt` | step 0, holding a weapon (flags_ef 0x01) of the 0x02 / 0x10 kind (wrestler_move_anim 0), generic move 105 |
| 12511 | `state_1B_taunt` | step 0, holding a weapon with flags_ef 0x04 (wrestler_move_anim 1), generic move 105 |
| 12512 | `state_1B_taunt` | step 0, holding a weapon with flags_ef 0x08 (wrestler_move_anim 2), generic move 105 |
| 12513 | `state_1B_taunt` | step 0, holding a weapon with flags_ef 0x20 (wrestler_move_anim 3), generic move 105 |
| 12515 | `state_8F_weapon_throw` | step 0: throw, weapon family 0 (flags_ef 0x02 / 0x10, or bit 0 only) |
| 12516 | `state_8F_weapon_throw` | step 0: throw, weapon family 1 (flags_ef 0x04) |
| 12517 | `state_8F_weapon_throw` | step 0: throw, weapon family 2 (flags_ef 0x08) |
| 12518 | `state_8F_weapon_throw` | step 0: throw, weapon family 3 (flags_ef 0x20) |
| 12519 | `state_30_settle` | step 0 pose 1 in the ring (also pose 4 off the apron, and poses outside 20-47 in default) |
| 12520 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_30_settle`, `state_31_down` | end pose 46 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 pose 46; step 0 with tko_flags 0x08, end_pose 46 (table 0x8014DA98); step 1: lying animation for end_pose 46 (ta |
| 12521 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_30_settle`, `state_31_down` | end pose 47 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 pose 47; step 0 with tko_flags 0x08, end_pose 47 (table 0x8014DA98); step 1: lying animation for end_pose 47 (ta |
| 12533 | `state_2D_knocked_down` | step 0, hit_flags 0x40000, hit_move.reaction 1 |
| 12535 | `state_2D_knocked_down` | step 0, hit_flags 0x40000, reaction 2 |
| 12537 | `state_2D_knocked_down` | step 0, hit_flags 0x40000, reaction 3 |
| 12539 | `state_2D_knocked_down` | step 0, hit_flags 0x40000, reaction 5 |
| 12541 | `state_35_knocked_back` | step 0, hit_flags 0x1300000 |
| 12543 | `state_35_knocked_back` | step 0, hit_flags 0x400000 |
| 12545 | `state_35_knocked_back` | step 0, default (none of 0x20 / 0x8000000 / 0x1300000 / 0x400000) |
| 12560 | `state_97_spin_dazed` | step 0, when angle_diff(target facing, opponent facing) < 0 |
| 12561 | `state_97_spin_dazed` | step 0, when angle_diff(target facing, opponent facing) >= 0 |
| 12566 | `strike_reaction_anim` | reaction bit 0x100000, hit_flags 0x2000000 set (struck from behind), health >= 100 |
| 12567 | `strike_reaction_anim` | reaction bit 0x200000, hit_flags 0x2000000 clear, health >= 100 |
| 12568 | `strike_reaction_anim` | reaction bit 0x200000, hit_flags 0x2000000 set (struck from behind), health >= 100 |
| 12569 | `strike_reaction_anim` | reaction bit 0x400000, hit_flags 0x2000000 clear, health >= 100 |
| 12570 | `strike_reaction_anim` | reaction bit 0x400000, hit_flags 0x2000000 set (struck from behind), health >= 100 |
| 12571 | `strike_reaction_anim` | reaction bit 0x800000, hit_flags 0x2000000 clear, health >= 100 |
| 12572 | `strike_reaction_anim` | reaction bit 0x800000, hit_flags 0x2000000 set (struck from behind), health >= 100 |
| 12573 | `strike_reaction_anim` | reaction bit 0x1000000, hit_flags 0x2000000 clear, health >= 100 |
| 12574 | `strike_reaction_anim` | reaction bit 0x1000000, hit_flags 0x2000000 set (struck from behind), health >= 100 |
| 12575 | `state_2D_knocked_down` | step 0, hit_flags 0x40000, reaction 4 (step 1 sets flags8c 0x20 for 12575/12576) |
| 12580 | `strike_reaction_anim` | reaction bit 0x100000, hit_flags 0x2000000 set (struck from behind), health < 100 (+14) |
| 12581 | `strike_reaction_anim` | reaction bit 0x200000, hit_flags 0x2000000 clear, health < 100 (+14) |
| 12582 | `strike_reaction_anim` | reaction bit 0x200000, hit_flags 0x2000000 set (struck from behind), health < 100 (+14) |
| 12583 | `strike_reaction_anim` | reaction bit 0x400000, hit_flags 0x2000000 clear, health < 100 (+14) |
| 12584 | `strike_reaction_anim` | reaction bit 0x400000, hit_flags 0x2000000 set (struck from behind), health < 100 (+14) |
| 12585 | `strike_reaction_anim` | reaction bit 0x800000, hit_flags 0x2000000 clear, health < 100 (+14) |
| 12586 | `strike_reaction_anim` | reaction bit 0x800000, hit_flags 0x2000000 set (struck from behind), health < 100 (+14) |
| 12587 | `strike_reaction_anim` | reaction bit 0x1000000, hit_flags 0x2000000 clear, health < 100 (+14) |
| 12588 | `strike_reaction_anim` | reaction bit 0x1000000, hit_flags 0x2000000 set (struck from behind), health < 100 (+14) |
| 12596 | `state_2D_knocked_down` | step 0, hit_flags 0x8000: 12596 + 2*hit_move.fall (step 1 sets flags8c 0x20 for 12598/12599) |
| 12602 | `state_2E_tko_check` | step 0, tko_flags 0x04 (and not 0x08) |
| 12603 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (0 = no strike_flags 0xA / table value 0) + (flags8a 0x02 ? 1 : 0) = 0 |
| 12604 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (0 = no strike_flags 0xA / table value 0) + (flags8a 0x02 ? 1 : 0) = 1 |
| 12605 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (1) + (flags8a 0x02 ? 1 : 0) = 0 |
| 12606 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (1) + (flags8a 0x02 ? 1 : 0) = 1 |
| 12607 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (2) + (flags8a 0x02 ? 1 : 0) = 0 |
| 12608 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (2) + (flags8a 0x02 ? 1 : 0) = 1 |
| 12609 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (3) + (flags8a 0x02 ? 1 : 0) = 0 |
| 12610 | `state_2E_tko_check` | step 0, tko_flags 0x04 clear: 12603 + 2*tbl8014503C[rec_c move +0x11] (3) + (flags8a 0x02 ? 1 : 0) = 1 |
| 12623 | `state_2F_bleeding` | step 1 after the end-pose animation, flags8a 0x01 clear |
| 12624 | `state_2F_bleeding` | step 1 after the end-pose animation, flags8a 0x01 set |
| 12626 | `state_2D_knocked_down` | step 0, weapon hit kind 0 with move flag 0x40, or kind 1 (moves 265/266); +1 with hit_flags 0x2000000 |
| 12628 | `state_2D_knocked_down` | step 0, hit_flags 0x80: 12628 + hit_move.fall |
| 12629 | `state_2D_knocked_down` | step 0, hit_flags 0x100 |
| 12636 | `state_80_carried_escape` | step 0 from the apron: holder's anim_id + 1 while the holder plays 12635 (derived, set with mode 2) |
| 12638 | `state_80_carried_escape` | step 2 from the apron: holder's anim_id + 1 when the holder is on 12637 (derived; depends on slot update order) |
| 12644 | `state_80_carried_escape` | step 2 off the apron: holder's anim_id + 1 when the holder is on 12643 (derived; if the holder is still on 12641 it is 12642) |
| 12657 | `state_81_carry` | step 2 when state_flags 0x04 (the carried one escaping, they play 12658), then step 5 with apply_damage on the last frame |
| 12745 | `state_30_settle` | step 0 pose 0/13/49 in the ring (and pose 4 other than 1 off the apron) |
| 12803 | `state_6E_drop_down` | step 0 off the apron in a cage match (g_match_type 0x10000), location 0x400 (onto the cage wall) |
| 12807 | `walk_move` | restart_anim base + dir with dir 0 (up), not finisher mode, at the end of a climb step |
| 12808 | `walk_move`, `walk_vector` | dir 1 down; walk_vector dir 1 (d-pad down), not finisher mode |
| 12809 | `walk_move`, `walk_vector` | dir 2 along; walk_vector dir 2 (along the wall, d-pad right; swapped on side 2), not finisher mode |
| 12810 | `walk_move`, `walk_vector` | dir 3 along; walk_vector dir 3 (along, d-pad left; swapped on side 2), not finisher mode |
| 12814 | `walk_move`, `walk_vector` | dir 0 up; walk_vector dir 0 (up) in finisher mode (flags_ee 0x04) |
| 12816 | `walk_move`, `walk_vector` | dir 2 along; walk_vector dir 2 in finisher mode |
| 12817 | `walk_move`, `walk_vector` | dir 3 along; walk_vector dir 3 in finisher mode |
| 12818 | `walk_move`, `walk_vector` | dir 0 up, spirit step n=0 (spirit/20, max 4); walk_vector up, spirit 0-19 |
| 12819 | `walk_move`, `walk_vector` | dir 0 up, spirit step n=1 (spirit/20, max 4); walk_vector up, spirit 20-39 |
| 12820 | `walk_move`, `walk_vector` | dir 0 up, spirit step n=2 (spirit/20, max 4); walk_vector up, spirit 40-59 |
| 12821 | `walk_move`, `walk_vector` | dir 0 up, spirit step n=3 (spirit/20, max 4); walk_vector up, spirit 60-79 |
| 12822 | `walk_move`, `walk_vector` | dir 0 up, spirit step n=4 (spirit/20, max 4); walk_vector up, spirit 80+ |
| 12831 | `state_C2_cage_whip` | step 2, past 149 along the side, other's flags_f0 0x04 clear |
| 12832 | `state_C3_cage_whip_defender` | step 2, attacker's 12831 + 1 |
| 12834 | `state_C3_cage_whip_defender` | step 2, attacker's 12833 + 1 |
| 12844 | `state_CF_cage_top_attack` | step 1 at the last frame of 12843: the drop (falling, step_vec.y -8, hit window open) |
| 12845 | `state_CF_cage_top_attack` | step 2 on reaching height 161.5: the landing (hit window frames 1-2) |
| 12849 | `state_C9_strike_at_cage_wall` | step 0 |
| 12850 | `state_CD_cage_yank` | step 0, after pair_scripted_place |
| 12851 | `state_CE_cage_yanked` | step 0 (mode 14), then held through step 1 while y eases to 308 over 12 frames |
| 12852 | `state_CC_cage_climb_idle` | step 0, opponent to one side (angle_diff < 0, /d/ < 1821) |
| 12853 | `state_CC_cage_climb_idle` | step 0, opponent behind (/angle_diff/ >= 1821) |
| 12854 | `state_CC_cage_climb_idle` | step 0, opponent to the other side (angle_diff >= 0, /d/ < 1821) |
| 12857 | `state_C8_cage_climb_start` | step 2 -> 3, after 12856; the mashing cycle |
| 12859 | `state_CA_cage_hang_hit` | step 0 (first animation when hit while hanging) |
| 12861 | `turnbuckle_check / turnbuckle_anim`, `walk_move` | knocked loose off the cage wall, flags_f7 0x08 clear; spirit empty (flags_ee 0x01) while on the wall |
| 12864 | `state_C7_drop_down` | step 0, letting go |
| 12865 | `state_C7_drop_down` | step 1 at the let-go's last frame, the drop (step_vec.y -20) |
| 12866 | `state_C7_drop_down` | step 2 when point_120.y <= 100, landing on the floor |
| 12867 | `state_35_knocked_back` | step 0, hit_flags 0x8000000 (into a wall, zone landing sound) |
| 12868 | `state_2D_knocked_down` | step 0, hit_flags 0x8000000 (into a wall, zone landing sound) |
| 12869 | `state_C4_cage_climb` | step 0, first go (state_counter 0x01 clear) |
| 12870 | `state_C4_cage_climb` | step 1 at 12869's last frame (the mash loop, first go) |
| 12871 | `state_C4_cage_climb` | step 2, holding down + C-up or 21 frames: climbing back down (first go) |
| 12872 | `state_C4_cage_climb`, `turnbuckle_check / turnbuckle_anim` | flags_f7 0x08, state_counter bit 0 clear; step 2 spirit empty, first go (turnbuckle_anim with flags_f7 0x08) |
| 12873 | `state_C4_cage_climb` | step 0, second go (state_counter 0x01) |
| 12874 | `state_C4_cage_climb` | step 1, second go |
| 12875 | `state_C4_cage_climb` | step 2, climbing back down (second go) |
| 12876 | `state_C4_cage_climb`, `turnbuckle_check / turnbuckle_anim` | flags_f7 0x08, state_counter bit 0 set; step 2 spirit empty, second go |
| 12877 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_30_settle`, `state_31_down` | end pose 20 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 poses 20-43 via table 0x8014DA98: 12877-12900 (pose p -> 12857 + p); step 0 with tko_flags 0x08, end_pose 20 (ta |
| 12878 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 21 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 21 (table 0x8014DA98); step 1: lying animation for end_pose 21 (table 0x8014DA98); |
| 12879 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 22 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 22 (table 0x8014DA98); step 1: lying animation for end_pose 22 (table 0x8014DA98); |
| 12880 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 23 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 23 (table 0x8014DA98); step 1: lying animation for end_pose 23 (table 0x8014DA98); |
| 12881 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 24 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 24 (table 0x8014DA98); step 1: lying animation for end_pose 24 (table 0x8014DA98); |
| 12882 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 25 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 25 (table 0x8014DA98); step 1: lying animation for end_pose 25 (table 0x8014DA98); |
| 12883 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 26 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 26 (table 0x8014DA98); step 1: lying animation for end_pose 26 (table 0x8014DA98); |
| 12884 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 27 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 27 (table 0x8014DA98); step 1: lying animation for end_pose 27 (table 0x8014DA98); |
| 12885 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 28 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 28 (table 0x8014DA98); step 1: lying animation for end_pose 28 (table 0x8014DA98); |
| 12886 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 29 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 29 (table 0x8014DA98); step 1: lying animation for end_pose 29 (table 0x8014DA98); |
| 12887 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 30 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 30 (table 0x8014DA98); step 1: lying animation for end_pose 30 (table 0x8014DA98); |
| 12888 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 31 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 31 (table 0x8014DA98); step 1: lying animation for end_pose 31 (table 0x8014DA98); |
| 12889 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 32 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 32 (table 0x8014DA98); step 1: lying animation for end_pose 32 (table 0x8014DA98); |
| 12890 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 33 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 33 (table 0x8014DA98); step 1: lying animation for end_pose 33 (table 0x8014DA98); |
| 12891 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 34 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 34 (table 0x8014DA98); step 1: lying animation for end_pose 34 (table 0x8014DA98); |
| 12892 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 35 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 35 (table 0x8014DA98); step 1: lying animation for end_pose 35 (table 0x8014DA98); |
| 12893 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 36 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 36 (table 0x8014DA98); step 1: lying animation for end_pose 36 (table 0x8014DA98); |
| 12894 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 37 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 37 (table 0x8014DA98); step 1: lying animation for end_pose 37 (table 0x8014DA98); |
| 12895 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 38 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 38 (table 0x8014DA98); step 1: lying animation for end_pose 38 (table 0x8014DA98); |
| 12896 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 39 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 39 (table 0x8014DA98); step 1: lying animation for end_pose 39 (table 0x8014DA98); |
| 12897 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 40 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 40 (table 0x8014DA98); step 1: lying animation for end_pose 40 (table 0x8014DA98); |
| 12898 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 41 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 41 (table 0x8014DA98); step 1: lying animation for end_pose 41 (table 0x8014DA98); |
| 12899 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 42 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 42 (table 0x8014DA98); step 1: lying animation for end_pose 42 (table 0x8014DA98); |
| 12900 | `anim_is_dazed_like`, `dazed_turn_target`, `state_2E_tko_check`, `state_2F_bleeding`, `state_31_down` | end pose 43 lying animation (table 0x8014DA98); entry of the turn list at 0x8014DAC0 (anim_player[0..3] gives the turn added to the facing); step 0 with tko_flags 0x08, end_pose 43 (table 0x8014DA98); step 1: lying animation for end_pose 43 (table 0x8014DA98); |
| 12901 | `state_45_pin_defender`, `state_63_hit_while_down` | step 1, not a ground attack (flags80 0x10 clear), face up, finisher_heat < 11; step 3 (the roll-up, damage from rec_c) |
| 12902 | `state_63_hit_while_down` | step 1, not a ground attack, face up, finisher_heat 11-30 |
| 12903 | `state_63_hit_while_down` | step 1, not a ground attack, face up, finisher_heat >= 31 |
| 12904 | `state_63_hit_while_down` | step 1, not a ground attack, face down (flags8a 0x01), finisher_heat < 11 |
| 12905 | `state_63_hit_while_down` | step 1, not a ground attack, face down, finisher_heat 11-30 |
| 12906 | `state_63_hit_while_down` | step 1, not a ground attack, face down, finisher_heat >= 31 |
| 12907 | `state_05_run_collide_hit`, `state_2D_knocked_down` | step 0 on the apron; step 0, hit_flags 0x200 (on the apron, placed on the apron line), mode 2 |
| 12908 | `state_70_over_ropes` | step 0 off the apron: hit_flags 0x400, or ring_zone 0 with /pos.x/ < 140 |
| 12909 | `state_70_over_ropes` | step 0 off the apron, otherwise |
| 12911 | `state_70_over_ropes` | step 0 off the apron, hit_flags 0x1000 |
| 12912 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at the ring's edge, flags78 0x80 clear |
| 12913 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at the ring's edge, opponent flags78 0x80 clear; state 0x87 step 2 move_event 592 |
| 12914 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at the ring's edge, flags78 0x80 set |
| 12915 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at the ring's edge, opponent flags78 0x80 set; state 0x87 step 2 move_event 593 |
| 12919 | `state_95_apron_partner` | step 0, partner not down (partner flags80 0x08 clear) |
| 12920 | `state_95_apron_partner` | step 0, partner down (partner flags80 0x08 set) |
| 12923 | `state_93_tag_received` | step 0: the apron partner taking the tag (reach-out), placed on the apron line |
| 12926 | `state_93_tag_received` | step 2 (tag from corner / turnbuckle), facing within 90 degrees of the corner diagonal |
| 12927 | `state_93_tag_received` | step 2 (tag from corner / turnbuckle), facing more than 90 degrees off the corner diagonal |
| 12933 | `state_A6_referee_count` | step 1 (after the crouch, before the first slap) |
| 12934 | `state_A6_referee_count` | step 2 (waiting between counts, turning to face; C-left or state_counter 0x02 advances) |
| 12935 | `state_A6_referee_count` | step 6 (kick-out / interrupted count, state_counter 0x01 clear) |
| 12936 | `state_A6_referee_count` | step 9 (state_counter 0x04: chased off) |
| 12937 | `state_A6_referee_count` | step 3 (counts 1 and 2: count at anim_frame 5) |
| 12938 | `state_A6_referee_count` | step 4 (aux_timer >= 2: lead-in to the third count) |
| 12939 | `state_A6_referee_count` | step 5 (the three count at anim_frame 5, sets def end_flags 0x08) |
| 12940 | `state_A6_referee_count` | step 6 with state_counter 0x01 (kick-out during 12938: near fall) |
| 12941 | `state_A7_referee_at_hold` | step 1 (base, the ask), set without move flag 0x800000 |
| 12942 | `state_A7_referee_at_hold` | step 2 (base+1, watching / walking in), 12941 set |
| 12944 | `state_A7_referee_at_hold` | step 5 (base+3, other input or attacker state_flags 0x20), 12941 set |
| 12945 | `state_A7_referee_at_hold` | step 8 (base+4, state_counter 0x04), 12941 set |
| 12946 | `state_A7_referee_at_hold` | step 3 (base+5, C-left check while aux_timer < 2), 12941 set |
| 12947 | `state_A7_referee_at_hold` | step 4 (base+6, C-left with aux_timer >= 2; attacker state_flags = 0x408 on frame 1), 12941 set |
| 12948 | `state_A7_referee_at_hold` | step 1 (base, the ask), move flag 0x800000 set |
| 12949 | `state_A7_referee_at_hold` | step 2 (base+1), 12948 set |
| 12951 | `state_A7_referee_at_hold` | step 5 (base+3), 12948 set |
| 12952 | `state_A7_referee_at_hold` | step 8 (base+4), 12948 set |
| 12953 | `state_A7_referee_at_hold` | step 3 (base+5), 12948 set |
| 12954 | `state_A7_referee_at_hold` | step 4 (base+6), 12948 set |
| 12955 | `state_A8_referee_countout` | step 0 (count-out count) |
| 12956 | `state_A6_referee_count` | step 7 (attacker state_flags 0x100: submission call) |
| 12957 | `state_A8_referee_countout`, `state_A9_referee_call` | step 0 (the call gesture); step 2 (match over, flags[1] 0x40) |
| 12958 | `state_1B_taunt` | step 0, call_flags 0x01, no d-pad direction held |
| 12960 | `state_1B_taunt` | step 0, call_flags 0x01, d-pad down |
| 12961 | `state_1B_taunt` | step 0, call_flags 0x01, d-pad left or right |
| 12963 | `state_8C_lift_object` | step 2 lifted, a set-up ladder (state_counter bit 1) |
| 12965 | `state_8D_ladder_set_up` | step 0, standing the carried ladder up |
| 12966 | `state_8D_ladder_set_up` | step 1, after the ladder is set down |
| 12975 | `state_B9_ladder_mid_strike` | step 0, opponent to one side (angle diff < 0, /diff/ 170..1877), generic move 84 |
| 12976 | `state_B9_ladder_mid_strike` | step 0, opponent to the other side (angle diff >= 0, /diff/ 170..1877), generic move 85 |
| 12977 | `state_B9_ladder_mid_strike` | step 0, opponent ahead or behind (/diff/ < 170 or >= 1878), generic move 86 |
| 12978 | `state_B2_ladder_knocked` | step 0, hit on a rung (rung != 5) and holding on |
| 12980 | `state_B3_ladder_fall` | step 1, anim_id+1 after 12979, falling at 20/frame |
| 12981 | `state_B3_ladder_fall` | step 2 end, anim_id+1, landing on the ground |
| 12985 | `state_B3_ladder_fall` | step 1, anim_id+1 after 12984, falling |
| 12986 | `state_B3_ladder_fall` | step 2 end, anim_id+1, landing on the ground |
| 12995 | `state_B2_ladder_knocked` | step 0, hit at the top (rung 5) and holding on |
| 13002 | `state_BC_ladder_thrown_off` | step 1 landing, tilt_x far from 0 and tilt_x >= 1 (k 0) |
| 13003 | `state_BC_ladder_thrown_off` | step 1 landing, /tilt_x/ < 513 and tilt_z <= 0 (k 1) |
| 13004 | `state_BC_ladder_thrown_off` | step 1 landing, tilt_x far from 0 and tilt_x < 1 (k 2) |
| 13005 | `state_BC_ladder_thrown_off` | step 1 landing, /tilt_x/ < 513 and tilt_z > 0 (k 3) |
| 13018 | `state_9A_climb` | step 0, state_counter bit 0 clear, zone +0x26 & 0x30E8: onto announce table (id 166), stage parts (196-199, 156-159) or steps (location 0x40) |
| 13019 | `state_9A_climb` | step 0, state_counter bit 0 clear, zone +0x26 & 0x30E8 (off a raised place / wall), location -> 0x04 |
| 13036 | `state_0D_shove` | step 0, state_counter & 0x3FC with none of 0x14C (0x10/0x20/0x80/0x200) |
| 13037 | `state_0E_shoved` | step 0, attacker's anim + 1 for 13036 |
| 13038 | `state_0D_shove` | step 0, state_counter & 0x14C |
| 13039 | `state_0E_shoved` | step 0, attacker's anim + 1 for 13038 |
| 13044 | `state_C1_hit_cage_wall` | step 0, state_counter bit 0 clear |
| 13045 | `state_C1_hit_cage_wall` | step 0, state_counter bit 0 set |
| 13046 | `state_C1_hit_cage_wall` | step 1 (13044 + 2) |
| 13047 | `state_C1_hit_cage_wall` | step 1 (13045 + 2) |
| 13048 | `state_C1_hit_cage_wall` | step 2 (13046 + 2) |
| 13049 | `state_C1_hit_cage_wall` | step 2 (13047 + 2) |
| 13050 | `state_C1_hit_cage_wall` | step 4, hit_flags 0x2000, state_counter bit 0 clear |
| 13051 | `state_C1_hit_cage_wall` | step 4, hit_flags 0x2000, state_counter bit 0 set |
| 13052 | `state_C1_hit_cage_wall` | step 4, no hit_flags 0x2000, state_counter bit 0 clear |
| 13053 | `state_C1_hit_cage_wall` | step 4, no hit_flags 0x2000, state_counter bit 0 set |
| 13062 | `state_8A_crowd_weapon_grab` | step 2, zone not barrier-flagged / not in the id ranges |
| 13063 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 13062, family 0 |
| 13064 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 13062, family 1 |
| 13065 | `state_8A_crowd_weapon_grab` | step 3, weapon got after 13062, family 2 |
| 13066 | `state_8A_crowd_weapon_grab` | step 3, no weapon got, after 13062 (also 13063 + family 3) |
| 13067 | `state_BF_strike_raised_at_floor` | step 0 |
| 13069 | `state_75_apron_dive` | step 0 (generic move 75), plays for the whole dive |
| 13070 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at a raised opponent, flags78 0x4000000 (opponent state_counter /= 4) |
| 13071 | `floor_grapple_anim` | step 0 (floor_grapple_anim): raised defender: o->anim_id + 1 of 13070; state 0x87 move_event 606 |
| 13072 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at a raised opponent, no 0x4000000, no flags78 0x80 (opponent state_counter /= 2) |
| 13073 | `floor_grapple_anim` | step 0 (floor_grapple_anim): raised defender: o->anim_id + 1 of 13072; state 0x87 move_event 592 |
| 13074 | `floor_grapple_anim` | step 0 (floor_grapple_anim): at a raised opponent, no 0x4000000, flags78 0x80 |
| 13075 | `floor_grapple_anim` | step 0 (floor_grapple_anim): raised defender: o->anim_id + 1 of 13074; state 0x87 move_event 593 |

## Second pass: the functions the first audit missed (2026-12-09)

The first run covered 841 of the 952 tagged functions of the match overlay. The other 111 were decompiled after
it (`nm_match`, `nm_pause`, `nm_results`, `nm_hud_draw` / `_bars` / `_panels` / `_layout`, `nm_camera` /
`_frame` / `_preset`: 82) or spliced into older files as helpers (`nm_hud` 14, `nm_ai` 7, `nm_frame` 3, one each
in `nm_bounds`, `nm_grapple`, `nm_strike`, `nm_uncategorized`, `nm_wrestler`). They went through the same
audit and verify steps in 25 units, with three units audited a second time blind (both agreed: clean).

All 111 were covered in full. No behaviour differences. Applied: three comment fixes (`keep_in_bounds_masked`'s
caller, `match_load`'s file read order: 494, 496, 498-503, then 495 and 497; `nullsub_5` has one caller, at
0x80119038 in the fall recorder, which the decomp leaves out as the function is empty).

Left open, confirmed but not changed: `hud_draw_panels` passes `hud_panel_positions` four values of which the
original only sets the first two on its rules-0x80000 path without the 0x9000 bits (the other two are whatever
is on the stack). No menu setting found reaches that combination.

## The last NM_UNDECOMPILED stops in the match code (2026-12-09)

18 stops were left in the match code. Each was traced against the asm by one agent per file and checked by
a second; their comments now say what the original does there and whether play reaches it.

Translated (4):
- `objects_probe_points`: objects of type 31 and up (the effect sprites, `object_fx_draw` 0x8002365C) are
  handled as `objects_draw` handles them. Reached in play whenever such an object is posed.
- `hold_region`, `hud_health_value`: an index past region[0..4] reads the neighbouring field, as the original
  does. Not reached (the index is always 0-4).
- `state_0D_shove` with no place bit: the original passes its caller's s0, which is always &g_wrestler_ctx
  (0x80159080) from wrestler_update, as an animation id. Not reached (lockup_place_move always sets a place
  bit). Accepted in the static gate baseline.

Kept (14), because the original depends on something the decomp cannot have (a register or stack slot no caller
sets, a divide trap, an endless loop): `state_0A_turnbuckle_perch` (2), `escape_time` op 8 and ops above 10,
`whip_direction`, `object_set_motion`, `state_B8_ladder_climb_top`, `file_lookup`, `state_03_run`,
`rope_rebound_slide`, `state_99_roll`, `nearest_corner`, `state_92_illegal_return`, `walk_speed` (speed class 0:
none of the 66 ROM attribute records has it). None is reached as far as traced; `whip_direction`,
`state_03_run` and `rope_rebound_slide` are "not reached as far as traced" rather than ruled out.

## Function renames (2026-12-09)

302 functions whose names rested only on an earlier game or on nothing were checked against their code, each
proposal re-checked by a second agent; 81 were renamed (the rest fit). This document keeps the old names
above, as they were when it was written.

| old name | new name |
|--|--|
| `ai_mode_39_fetch_weapon` | `ai_mode_39_walk_to_opponent` |
| `ai_try_grapple` | `ai_try_running_attack` |
| `anim_is_dazed_like` | `lying_anim_settle` |
| `any_wrestler_flag8c_8000` | `any_wrestler_leaving_area` |
| `appearance_colours` | `appearance_item_parts` |
| `arena_lights_update` | `props_area21_reset` |
| `arena_spin_update` | `props_area24_reset` |
| `camera_distance_lod` | `point_in_ring_area` |
| `camera_frame_all` | `camera_frame_pair` |
| `crowd_flash` | `announce_table_break` |
| `crowd_group_hide` | `table_group_show` |
| `crowd_update` | `announce_table_reset` |
| `dist_to_ring_point` | `wall_push_mask` |
| `dl_alloc` | `mesh_part_alloc` |
| `draw_call` | `camera_view_build_no_horizon` |
| `effect_group_hide` | `backstage_group_show` |
| `file_read_cached` | `tex_pair_load` |
| `finisher_effects` | `move_table_break` |
| `gfx_flag_clear` | `gfx_frame_clear` |
| `hud_box_build` | `hud_image_build` |
| `hud_buffers_free` | `morph_buffers_free` |
| `hud_draw_bars` | `hud_messages_play` |
| `hud_draw_panels` | `hud_counts_tick` |
| `hud_font_height` | `hud_palette_brightest_rgb` |
| `hud_font_width` | `hud_palette_strongest_channel` |
| `hud_free_all` | `anim_system_free` |
| `hud_health_value` | `wrestler_health_low` |
| `hud_hide_all` | `hud_msg_quads_free` |
| `hud_panel_3` | `hud_countout_digit_popup` |
| `hud_portrait_load` | `hud_panel_copy_template` |
| `hud_quad_reset` | `hud_msg_quad_set_texture` |
| `hud_text_node` | `hud_sprite_set_texture` |
| `hud_tint_text` | `tlut_channel_to_ia16` |
| `illegal_man_check` | `tag_reach_flags_update` |
| `input_leapfrog` | `input_run` |
| `joint_mirror` | `camera_slot_point_get` |
| `keep_in_bounds_masked` | `keep_in_bounds_with_point` |
| `match_flag_100` | `replay_new_frame` |
| `match_flags_clear` | `clock_init` |
| `models_init` | `wrestler_model_load` |
| `models_reset` | `hand_meshes_free` |
| `music_track_current` | `music_option_volume` |
| `node_free` | `vtx_ring_free` |
| `pads_mode_set` | `pads_read_mask_set` |
| `pause_menu` | `pause_menu_init` |
| `pause_menu_draw` | `pause_menu_backdrop` |
| `pause_menu_item_b` | `pause_menu_cursor` |
| `pause_menu_panel` | `pause_menu_sprites` |
| `pose_is_lying` | `pose_lying_set_flags` |
| `pyro_start` | `props_start` |
| `results_screen_build` | `text_layer_build` |
| `results_text_draw` | `text_layer_b_draw` |
| `results_text_free` | `banner_text_free` |
| `results_text_free_b` | `text_layer_b_free` |
| `results_text_init` | `banner_text_init` |
| `results_text_init_b` | `text_layer_b_init` |
| `run_collide_check` | `wrestlers_knock_off_apron` |
| `scene_nodes_select` | `scene_nodes_sort` |
| `settle_zone` | `apron_settle_on_side` |
| `shadow_node_place` | `node_draw_mode_pick` |
| `shadows_update` | `scene_depth_update` |
| `slots_flag8c_800` | `slots_beaten` |
| `slots_on_turnbuckle` | `slots_on_cage_wall` |
| `slots_positions` | `cage_wall_climber_near` |
| `strike_across_ropes` | `apron_strike_start` |
| `tex_pal_load` | `texts_init` |
| `text_for_id` | `slot_name_copy` |
| `vec_normalize_two` | `vec_cos_angle` |
| `voices_reset` | `rumble_patterns_clear` |
| `voices_stop` | `rumble_patterns_stop` |
| `voices_update` | `rumble_patterns_update` |
| `walk_anim_step` | `walk_anim_starting` |
| `wrestler_byte_363` | `wrestler_opponent_slot` |
| `wrestler_models_draw` | `wrestler_models_load_tick` |
| `wrestler_move_anim` | `weapon_anim_family` |
| `wrestler_move_step` | `wrestler_push_apart` |
| `wrestler_move_step_window` | `wrestler_push_apart_window` |
| `wrestler_shadow_place` | `wrestler_node_modes_pick` |
| `wrestler_translate_bounded` | `wrestler_probe_walls` |
| `wrestler_translate_pushed` | `wrestler_probe_contact` |
| `wrestlers_ground_contact` | `wrestlers_animate` |
