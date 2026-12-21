// Every decompiled function, by file, with the original's names (see games/wm2000/symbols/).
// Written by tools/decomp/decomp_integrate.py --game wm2000: one heading per file, then what the decompiled
// code calls that is not decompiled yet. Empty until the first batch.
#pragma once
#include "wm_host.h"
#include "wm_libultra.h"

namespace wm2000 {

// ---- helpers with no N64 address of their own, shared between files ----
const Vec3 *lying_part(Wrestler *w, s32 k);  // defined in wm_run.cpp
void lying_seg_xz(f32 from_x, f32 from_z, f32 to_x, f32 to_z, f32 *rec);  // defined in wm_run.cpp
void func_8001BB84_vtx_pass(u32 parts, s32 prev, s32 jitter, u8 alpha);  // defined in wm_main_appearance.cpp
void object_model_update_at(s32 obj, s32 holder, s32 type, u32 io);  // defined in wm_object.cpp
void pause_cursor_800E2320(u32 *dl, s16 at);  // defined in wm_match.cpp
void pause_item_800E2320(u32 *dl, s16 image, s16 palette);  // defined in wm_match.cpp
const Vec3 *body_point_8012D8E0(Wrestler *w, s32 point);  // defined in wm_run.cpp
f32 body_radius_8012D8E0(s32 slot, s32 point);  // defined in wm_run.cpp

// ---- records shared between files ----
// No N64 address of its own. The bit reader appearance_unpack keeps on its stack (sp+16), laid out as
// No Mercy's BitStream (nm_main_text.h).
struct BitStream {
    u32 buf;   // +0 N64 address of the bytes
    u8 size;   // +4 length in bytes
    u8 bit;    // +5 bit within the current byte (0-7)
    u16 byte;  // +6 current byte
};

// One scenery model of arena_props_build / arena_props_free: the part table (52-byte part records), the s16 mesh
// file-id table, the u16 palette-id table, the part count, and the u32 slot its display list goes to (0x8007D840..
// 0x8007D890). Both functions take them in this order (all calls are unrolled in the asm).
struct PropModel {
    u32 parts, files, palettes;
    s16 count;
    u32 slot;
};

// One entry of wrestlers_by_distance's list (12 bytes, on the caller's stack): the slot (-1 for an unused entry),
// the angle and the horizontal distance from the point (vec_xz_offset's record words 3 and 1).
// Built by wrestlers_by_distance and its caller 0x800F6440.
struct NearbyEntry {
    s8 slot;     // +0
    u8 _pad[3];
    s32 angle;   // +4
    f32 dist;    // +8
};
static_assert(sizeof(NearbyEntry) == 12, "NearbyEntry is the original's 12-byte entry");


// ---- helpers shared between files (no N64 address of their own) ----
void objects_draw_mtx_store(u32 addr, const f32 *m);  // wm_object.cpp
void func_8001E7F0_rec_set(u32 rec, s16 kind, s16 frames, f32 along, f32 up, f32 out, f32 to_up, f32 to_out,
                           f32 k);  // wm_main_arena.cpp: one rope bounce record
extern const PropModel k_prop_models[21];  // wm_main_object_fx.cpp: the scenery models arena_props_build / _free take
// mtx_mul_point (0x80033800) on a host matrix (a stack local in the original); the u32 form reads RDRAM.
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

// ---- inline helpers shared between files (no N64 address of their own) ----
// turnbuckle_check's chance-table indexes, read afresh at each use as the asm does (after apply_damage too): the row
// is (moving ? 2 : 0) | (the opponent's flags_ee 0x04 ? 1 : 0); the fall-table offset is (flags_ee >> 1) & 2 bytes.
// static: inlined in the asm; no N64 address.
static inline u32 tbc_chance_row(Wrestler *o, s32 moving) {
    return (u32)(((s16)moving != 0 ? 2 : 0) | ((o->flags_ee & 0x04) ? 1 : 0));
}
static inline u32 tbc_fall_offset(Wrestler *o) { return (u32)((o->flags_ee >> 1) & 2); }

// A display-list word pair at `at` in the RDRAM image. No Mercy's nm_hud_draw.cpp keeps this file-local (no N64
// address of its own).
static inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// The style record hud_text takes (built on the caller's stack at sp+16; as No Mercy's and VPW2's HudTextStyle).
// Integrator: move this to wm_funcs.h's shared-records section (or wm_host.h, as VPW2's vp_host.h) so the
// declaration of hud_text there can see it.
struct HudTextStyle {
    s16 x, y;                                    // +0x00, +0x02
    f32 anchor_x, anchor_y, scale_x, scale_y;    // +0x04, +0x08, +0x0C, +0x10
    u8 r, g, b, a;                               // +0x14 .. +0x17
};

// The body record wrestler_contact_list builds for each wrestler (32 bytes): the ellipse's half axes (rx along x,
// rz along z; ry is set to 0), its angle, and its centre (point_120 and the word after it, or the lying
// body's from 0x8013AA20). No Mercy's Body has the angle after the centre.
struct Body {
    f32 rx, ry, rz;  // +0x00
    s32 angle;       // +0x0C
    Vec3 center;     // +0x10
    f32 center_w;    // +0x1C: copied with the centre (point_120's fourth word, +0xB8)
};
static_assert(sizeof(Body) == 32, "Body is the original's 32-byte record");
// One entry of wrestler_contact_list's list (44 bytes): a slot (-1: none), the angle and xz distance to it, its
// body. The list has four entries sorted by distance; entry 3's slot stays -1 and its body is w's own.
struct Contact {
    s8 slot;      // +0x00 (sb / lb)
    u8 _pad[3];
    s32 angle;    // +0x04
    f32 dist;     // +0x08
    Body body;    // +0x0C
};
static_assert(sizeof(Contact) == 44, "Contact is the original's 44-byte entry");

// ---- wm_aerial.cpp ----
void state_B9_cage_top_dive();
void state_B9_cage_top_dive_body(u32 ctx);
void aerial_step(Wrestler *w, Wrestler *o, s16 aim);
s32 special_move_kind(Wrestler *w, Wrestler *o, s16 kind);
s32 dive_counter(Wrestler *d, Wrestler *w);
void dive_land_hit(Wrestler *w, Wrestler *d);
void state_0A_turnbuckle_perch();
void state_7D_rope_taunt();
void state_7E_apron_move();
void state_80_apron_dive_move271();
void state_84_turnbuckle_dive_moves256_and257();
void state_84_turnbuckle_dive_moves256_and257_body(u32 ctx);
void dive_aim(Wrestler *w, Wrestler *o);
void state_0A_turnbuckle_perch_body(u32 ctx);
void state_7D_rope_taunt_body(u32 ctx);
void state_7E_apron_move_body(u32 ctx);
void state_80_apron_dive_move271_body(u32 ctx);

// ---- wm_ai.cpp ----
void ai_update(s8 slot);
void ai_floor_timer(s8 slot);
void ai_mode_history_push(s8 slot);
s8 ai_history_count(s8 slot, s16 value, s8 n, s8 mode);
void ai_choose_mode();
void ai_decide_engage_chance();
void ai_decide_apron_vs_floor();
s8 ai_decide_apron_side();
void ai_decide_floor_vs_ring();
void ai_decide_vs_cage_wall();
s8 ai_tag_reach();
s32 ai_decide_floor_timeout();
s32 ai_focus_switch_check();
s32 ai_tag_help_check();
s32 ai_decide_apron_jump();
s32 ai_decide_ring_edge(s32 kind);
void ai_decide_wait_or_engage();
s32 ai_decide_at_distance();
s32 ai_decide_vs_down_b();
s32 ai_decide_finisher();
void ai_decide_move_list();
s32 ai_finisher_check();
s32 ai_list_pick_finisher(s32 slot);
s32 ai_list_pick_a(s32 slot);
s32 ai_ground_grapple_or_walk_up(s32 slot);
void ai_decide_vs_lying_b();
s32 ai_decide_vs_lying_c();
s32 ai_decide_vs_down_far(s32 slot);
s32 ai_decide_vs_down_near(s32 slot);
s32 ai_list_pick_floor_a(s8 slot);
s32 ai_list_pick_floor_b(s8 slot);
void ai_lists_init(s8 slot);
s32 ai_wants_tag_out(Wrestler *w);
s32 ai_apron_walk();
s32 ai_situation(const Wrestler *w, const Wrestler *self);
void ai_pick_mode_weighted(u32 table);
void ai_set_mode_arg(s32 mode, s16 arg);
s32 ring_quadrant(const Wrestler *w);
void ai_update_perception();
f32 ai_side_distance(s16 side, u32 point);
s32 ai_faced_by(Wrestler *a, Wrestler *b);
f32 ai_perceive(f32 value, f32 cap);
u16 ai_pick_strike_move(s32 flags, s8 kind, u32 out_addr);
s32 ai_evade_direction();
void ai_mode_17_lockup_choose();
s32 ai_lockup_move_list(u32 *list);
s32 ai_lockup_free_dir();
s32 ai_lockup_ropes();
void ai_mode_52_walk_zone();
f32 ai_struggle_rate(const AiBlock *block);
void ai_mode_98_circle();
s32 angle_dir8_back(s32 angle);
s32 angle_dir8(s32 angle);
s32 apron_walk_dpad(s32 slot);
void ai_state_init(s32 slot);
s8 ai_chance_by_opp_health();
void ai_decide_ring_vs_floor();
void ai_decide_apron_vs_ring();
s8 ai_tag_extra();
void ai_press_focus_switch();
s8 ai_try_line_up_on_lying_opponent();
s8 ai_line_up(u32 out);
void ai_decide_vs_opponent_down();
s32 ai_list_pick_c(s32 slot);
s32 ai_try_pick_up();
s8 ai_try_corner_climb();
void ai_decide_vs_lying();
s32 ai_list_pick_d(s32 slot);
s32 ai_try_run_at_dazed_opponent();
s32 ai_list_filter(s32 count, s16 *fav, s16 *rest, u32 list);
void ai_style_class(s32 slot);
void ai_set_mode(s16 mode);
void ai_mode_0_think();
void ai_mode_1_engage();
void ai_mode_3_strike();
void ai_mode_4_hold_r();
void ai_mode_7_strike_follow();
void ai_mode_8_evade();
void ai_mode_9_partner_decide();
void ai_mode_10_meet_runner();
void ai_mode_14_counter_l();
void ai_mode_18_lockup_press_move();
void ai_mode_21_grappled_struggle();
void ai_mode_22_whip_reverse();
void ai_mode_23_ground_hold();
void ai_mode_24_wait();
void ai_mode_28_leave_ring();
void ai_mode_29_walk();
void ai_mode_33_approach();
void ai_mode_36_run_at();
void ai_mode_37_back_off();
void ai_mode_40_approach_downed();
void ai_mode_43_grapple_move();
void ai_mode_45_react_dazed();
void ai_mode_46_get_up();
void ai_mode_51_strike_facing();
void ai_mode_55_walk_to_edge_and_dive();
void ai_mode_57_run_to_corner_and_climb();
void ai_mode_59_vs_carried();
void ai_mode_60_run();
void ai_mode_61_kick_catch();
void ai_mode_62_leg_caught();
void ai_mode_64_walk_to_centre();
void ai_mode_69_c_left_or_strike_at_downed_opponent();
void ai_mode_74_approach_downed_opponent_and_act();
void ai_mode_78_circle_then_block();
void ai_mode_79_walk_to_opponent_zone_axis();
void ai_mode_81_vs_lying();
void ai_mode_83_walk_to();
void ai_mode_89_vs_runner_reply();
void ai_mode_90_approach_downed_opponent_by_angle();
void ai_mode_95_go_to_area();
void ai_mode_96_lockup_direction();
void ai_mode_97_walk_around();
void ai_mode_99_ground_strikes();
void ai_mode_100_ground_strikes_defend();
void ai_mode_113_walk_dir();
void ai_mode_116_walk_to_edge_and_climb_out();
void ai_mode_2_grapple_approach();
void ai_mode_5_go_pin();
void ai_mode_13_pick_up();
void ai_mode_86_pickup();
void ai_mode_15_strike();
void ai_mode_16_grapple();
void ai_mode_19_chain_lockup_reply();
void ai_mode_20_run_at_corner_slump();
void ai_mode_27_drop_off_apron();
void ai_mode_30_taunt();
void ai_mode_31_walk_to_opponent();
void ai_mode_32_run();
void ai_mode_34_evade_grapple();
void ai_mode_35_wait_then_grapple();
void ai_mode_38_hold_block();
void ai_mode_39_block_dive();
void ai_mode_41_apron_wait_taunt();
void ai_mode_44_c_left();
void ai_mode_47_wait_long();
void ai_mode_48_dodge_dive();
void ai_mode_49_move_from_corner();
void ai_mode_53_apron_walk();
void ai_mode_54_go_outside();
void ai_mode_63_walk_down();
void ai_mode_65_c_left_at_downed_opponent();
void ai_mode_80_run_attack();
void ai_mode_82_run_to();
void ai_mode_84_go_to_corner();
void ai_mode_85_finisher_taunt();
void ai_mode_87_held_random_buttons();
void ai_mode_88_corner_set_up();
void ai_mode_94_ropes_l_move();
void ai_mode_101_running();
void ai_mode_105_c_left_turn();
void ai_mode_106_rear_lockup_l();
void ai_mode_107_rear_lockup_c_up();
void ai_mode_108_special_move();
void ai_mode_109_l_vs_runner();
void ai_mode_110_cage_climb();
void ai_mode_112_walk_to_edge_then_c_right();
void ai_mode_119_c_up_down();
void ai_mode_120_block_when_level();
void ai_mode_121_strike_from_cage_wall();
void ai_mode_122_timed_follow_up_strike();
void ai_mode_123_run_ropes();
void ai_mode_124_apron_walk_to_tag();
s32 ai_mode_recent(s16 mode, s8 n);
void ai_decide_in_ring();
s32 ai_decide_change_area();
void ai_decide_apron_vs_apron();
void ai_decide_floor();
void ai_decide_cage_wall_vs_ring();
void ai_decide_both_cage_wall();
s8 ai_tag_reach_check();
s8 ai_partner_busy();
void ai_decide_close();
void ai_decide_opponent_focused();
void ai_decide_far();
void ai_decide_far_b();
void ai_decide_close_b();
void ai_decide_in_ring_main();
s8 ai_decide_vs_carried();
s32 ai_decide_floor_b();
s32 ai_side_target(u32 out_addr);
s32 ai_third_party_active();
s32 ai_try_ground_move_269();
s32 ai_try_ground_move_270();
s32 ai_try_ground_move_274();
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs);
s32 ai_list_build_moveset(s32 slot, s32 n, u32 out, u32 pairs);
void ai_stick_taunt();
s32 ai_tag_corner_check();

// ---- wm_anim.cpp ----
void wrestler_anim_invalidate(Wrestler *w);
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode);
void wrestlers_animate();
s32 head_look_update(s32 slot, u32 lean);
void anim_player_set(u8 *player, s16 anim);
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode);

// ---- wm_bounds.cpp ----
s8 wrestler_slide(Wrestler *w, f32 scale);
s8 wrestler_move_step_b(Wrestler *w, u32 mask, f32 scale);
s8 wrestler_push_apart(Wrestler *w, f32 scale, u32 mask, s8 exclude, s16 mode);
u32 keep_in_bounds_self(Wrestler *w, f32 scale, s32 mask, s32 joints);
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, f32 *pts3, u32 pt, u16 mask, u32 joints, s32 apply);
f32 lying_body_dist(Body *body, const Vec3 *point);
void wrestler_translate_xz(Wrestler *w, const Vec3 *d);
void wrestler_translate(Wrestler *w, Vec3 *step);
void lying_body_axis(Wrestler *w, Body *out, s32 zone_arg);
void wrestler_contact_list(Wrestler *w, Contact *out);

// ---- wm_camera.cpp ----
void camera_floor_snap(u32 node, u32 place);
void camera_set(u32 src);
void camera_update(s32 hold);
void camera_target();
s32 fade_in_step(s32 r, s32 g, s32 b);
s32 fade_out_step(s32 r, s32 g, s32 b);
s32 camera_state_class(s32 slot);

// ---- wm_camera_frame.cpp ----
void camera_frame_pair(s16 word, u16 *slots);

// ---- wm_camera_preset.cpp ----
void camera_preset(s16 word, u16 *slots);

// ---- wm_counter.cpp ----
void state_70_strike_counter_defender();
void state_74_caught_leg_holder();
void state_75_caught_leg_held();
void state_78_grapple_deflect_defender();
void state_93_catch_flyer_attacker();
void state_94_catch_flyer_defender();
s8 finisher_full_spirit_roll(const Wrestler *w);
void object_hand_over(Wrestler *w, Wrestler *from);
void state_6F_strike_counter_attacker();
void state_71_weapon_take_away_attacker();
void state_72_weapon_take_away_defender();
void state_73_dive_dodge();
void state_77_grapple_deflect_attacker();

// ---- wm_down.cpp ----
void state_34_lying_down();
void state_35_dazed();
void state_37_held_upside_down();
void state_39_flip_downed_opponent_attacker();
void state_3B_pick_up_downed_opponent_attacker();
void state_3C_pick_up_downed_opponent_defender();
void state_3E_corner_pull_down_defender();
void state_40_corner_place_on_top_defender();
void state_42_lockup_corner_hang_flip_defender();
void state_44_yank_down_defender();
void state_45_cover_from_standing();
void state_46_pin_start_defender();
void state_47_pin_attacker();
void state_48_pin_defender();
void state_49_ground_grapple_attacker();
void state_4A_ground_grapple_defender();
void state_4D_pin_from_move_attacker();
void state_4E_pin_from_move_defender();
void state_52_get_up();
void state_6E_hit_while_down();
void state_7B_knocked_over_top_rope();
void state_9B_spin_dazed_opponent_attacker();
void state_9C_spin_dazed_opponent_defender();
s32 cover_side_pick(const Wrestler *lying, s32 angle);
s32 down_count_allowed(Wrestler *w);
void state_3E_corner_pull_down_defender_body(u32 ctx);
void state_42_lockup_corner_hang_flip_defender_body(u32 ctx);
void state_37_held_upside_down_body(u32 ctx);
void state_39_flip_downed_opponent_attacker_body(u32 ctx);
void state_45_cover_from_standing_body(u32 ctx);
void state_46_pin_start_defender_body(u32 ctx);
void state_47_pin_attacker_body(u32 ctx);
void state_48_pin_defender_body(u32 ctx);
void state_7B_knocked_over_top_rope_body(u32 ctx);
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, f32 *pts3, u32 joints);
s32 ground_approach_plan(u32 ctx, const Vec3 *target, s32 advance);
s32 mash_count(Wrestler *w, u16 pressed, s32 op);
s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay);
void state_3B_pick_up_downed_opponent_attacker_body(u32 ctx);
void state_3C_pick_up_downed_opponent_defender_body(u32 ctx);
void state_49_ground_grapple_attacker_body(u32 ctx);
void state_4A_ground_grapple_defender_body(u32 ctx);
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed);
s32 wait_for_diver(Wrestler *w);
void state_52_get_up_body(u32 ctx);
void get_up_finish(u32 ctx);
s32 get_up_anim(Wrestler *w);
void state_25_get_up_attack();
void state_3A_flip_downed_opponent_defender();
void state_3D_corner_pull_down_attacker();
void state_3F_corner_place_on_top_attacker();
void state_41_lockup_corner_hang_flip_attacker();
void state_43_yank_down_attacker();
void state_51_crouch_after_get_up();
void state_76_grapple_evade();
s32 recover_tick(Wrestler *w, u16 pressed);
void state_51_crouch_after_get_up_body(u32 ctx);
void blood_stamp_apply(s16 slot);
void state_3D_corner_pull_down_attacker_body(u32 ctx);
void state_3F_corner_place_on_top_attacker_body(u32 ctx);
void state_41_lockup_corner_hang_flip_attacker_body(u32 ctx);
void state_43_yank_down_attacker_body(u32 ctx);
void state_3A_flip_downed_opponent_defender_body(u32 ctx);
void damage_history_ratio(Wrestler *w, u16 *hits, s16 *ratio);
s16 escape_time(Wrestler *w, Wrestler *other, s32 kind);
s32 recover_tick_stay(Wrestler *w, u16 pressed, s32 stay);
s32 ground_grapple_start(Wrestler *w, Wrestler *o);
void state_25_get_up_attack_body(u32 ctx);
void lying_anim_settle(Wrestler *w);
void state_A8_side_roll();
void state_A8_side_roll_body(u32 ctx);

// ---- wm_frame.cpp ----
void match_tick();
void referee_count_tick();
s32 match_clock_tick();
s32 match_end(u32 cause);
s32 tag_partner_takes_over(s8 slot);
void match_record_fall(const s8 *winners, const s8 *losers, u32 code, s32 record_stats);
s32 result_stats_record(const s8 *winners, const s8 *losers, u32 code);
s32 elimination_record(s8 slot);
void wrestler_reset(s8 slot, s16 roster, s16 run_in);
s32 match_events();
void run_in_check();
s32 match_end_start(s8 winner, s8 loser, u32 code);
void match_frame_extras();
s32 match_hud_hidden();
s32 replay_new_frame();
s32 clock_tick(u32 clock, s16 frames_per_second);
void match_init_wrestlers();
void clock_init(u32 clock, s32 minutes, s32 seconds);
void result_message_build(s16 health_gap);
void stats_clear(s32 slot);
s32 move_metrics_measure(s32 slot);
void damage_history_init(Wrestler *w);
void damage_history_tick();
void countout_restart();
s8 countout_tick();
s8 match_result(u32 code);
s32 run_in_try(s32 slot);
void frame_bits_clear();

// ---- wm_grapple.cpp ----
void state_13_ropes_lockup_push_from_apron_attacker();
void state_14_ropes_lockup_push_from_apron_defender();
void state_53_grapple_attempt();
void state_54_lockup_attacker();
void state_55_lockup_defender();
void state_64_move_follow_up_walk_attacker();
void state_65_move_follow_up_defender();
void state_67_catch_whipped_runner_defender();
void state_8B_rear_lift_defender();
void state_8C_carry_attacker();
void state_8E_double_team_first_attacker();
void state_8F_double_team_partner();
void state_92_grapple_from_floor_defender();
void state_A1_grapple_from_floor_to_apron_defender();
s32 move_chain_check(u32 ctx);
void struggle_reversal_press(u32 ctx);
void state_8B_rear_lift_defender_body(u32 ctx);
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist);
void whip_place_runner(Wrestler *w, Wrestler *o);
s32 whip_ctx_steer(Wrestler *w, Wrestler *o, u32 at);
u16 whip_ctx_targets(Wrestler *w, Wrestler *o);
s32 whip_ctx_dpad(Wrestler *w, Wrestler *o, u16 dpad);
s32 whip_push_check(Wrestler *w, Wrestler *o);
void state_8C_carry_attacker_body(u32 ctx);
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons);
void state_53_grapple_attempt_body(u32 ctx);
void grapple_attempt_start_anim(u32 ctx);
s32 grapple_attempt_target(Wrestler *w);
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def);
void grapple_start_pair(Wrestler *att, Wrestler *def);
s32 grapple_double_team_check(Wrestler *att, Wrestler *def);
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind);
void state_54_lockup_attacker_body(u32 ctx);
void state_55_lockup_defender_body(u32 ctx);
void grapple_anim_defender(Wrestler *w, Wrestler *other);
void grapple_defender_anim(Wrestler *w, Wrestler *att);
s8 lockup_slide_in(u32 ctx);
void grapple_walk(u32 ctx, u32 pair);
s8 lockup_slide_in_defender(Wrestler *w, Wrestler *att);
s32 grapple_timer(u32 ctx);
s32 lockup_input(u32 ctx);
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed);
void state_64_move_follow_up_walk_attacker_body(u32 ctx);
void state_65_move_follow_up_defender_body(u32 ctx);
s32 move_walk_target(Wrestler *a, Wrestler *b);
void double_team_place(u32 ctx);
s8 wrestler_slide_with(Wrestler *w, s8 slot, f32 scale);
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints);
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, s32 mask, u32 joints);
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 pt, u32 joints);
u32 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask);
void state_92_grapple_from_floor_defender_body(u32 ctx);
void state_A1_grapple_from_floor_to_apron_defender_body(u32 ctx);
void floor_grapple_anim(u32 ctx);
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s16 mode);
void state_0B_irish_whip_attacker();
void state_0C_irish_whip_runner();
void state_11_ropes_lockup_push_from_ring_attacker();
void state_12_ropes_lockup_push_from_ring_defender();
void state_58_move_attacker();
void state_59_move_defender();
void state_66_catch_whipped_runner_attacker();
void state_68_chain_move_attacker();
void state_69_chain_move_defender();
void state_6A_carry_move_attacker();
void state_8A_rear_lift_attacker();
void state_8D_carry_defender();
void state_90_double_team_victim();
void state_91_grapple_from_floor_attacker();
void state_A0_grapple_from_floor_to_apron_attacker();
void state_BB_cage_wall_taunt();
void state_8D_carry_defender_body(u32 ctx);
s32 lockup_time_limit(Wrestler *w, const Wrestler *o);
s32 grapple_reversal_start(Wrestler *att, Wrestler *def);
void move_walk_step(Wrestler *a, Wrestler *b);
s32 double_team_slide(u32 ctx);
s8 floor_grapple_slide(u32 ctx);
void state_2D_floor_strike_at_apron_opponent();
void state_56_lockup_struggle_attacker();
void state_57_lockup_struggle_defender();
void state_6B_carry_move_defender();
s32 move_anim_offset(Wrestler *att, Wrestler *def, s32 kind);
s32 move_allowed(Wrestler *w, Wrestler *o, s32 command);
void state_BB_cage_wall_taunt_body(u32 ctx);
void state_8A_rear_lift_attacker_body(u32 ctx);
void state_0B_irish_whip_attacker_body(u32 ctx);
void state_0C_irish_whip_runner_body(u32 ctx);
s32 whip_target(u32 ctx, s16 side2);
void state_11_ropes_lockup_push_from_ring_attacker_body(u32 ctx);
void state_12_ropes_lockup_push_from_ring_defender_body(u32 ctx);
void state_91_grapple_from_floor_attacker_body(u32 ctx);
void state_A0_grapple_from_floor_to_apron_attacker_body(u32 ctx);
void state_2D_floor_strike_at_apron_opponent_body(u32 ctx);
s8 grapple_attempt_from_floor(u32 ctx);
s8 grapple_attempt_plain_reach(u32 ctx);
void state_56_lockup_struggle_attacker_body(u32 ctx);
void state_57_lockup_struggle_defender_body(u32 ctx);
void move_texture_stamp(Wrestler *w, Wrestler *o);
void slide_vector_from_point(Wrestler *w, const Vec3 *target, s16 frames);

// ---- wm_hold.cpp ----
void state_4B_ground_hold_attacker();
void state_4B_ground_hold_attacker_body(u32 ctx);
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons);
void state_4C_ground_hold_defender();
void state_4C_ground_hold_defender_body(u32 ctx);

// ---- wm_hud.cpp ----
void hud_text(u32 node, u32 sprite, const HudTextStyle *style);
void hud_clock_draw(s16 seconds, s16 minutes);
void hud_count_hide();
void hud_count_show(s16 count);
void hud_entrance_reset();
void hud_entrance_title(s32 n);
void hud_countout_show();
void hud_countout_number(s16 n);
void hud_result_message(u32 cause);
s8 wrestler_opponent_slot(s16 slot);
u16 wrestlers_status_bits();
s32 wrestler_health_low(s32 slot);
void banner_text_set(s32 index, s32 value);
void hud_submission_message();
void hud_near_fall_message();
u8 slots_in_state_b5();
s32 hud_spirit_value(s32 slot, u32 value, u32 timer);
s32 is_special(s32 slot);
void hud_caption_show(s32 kind);
void hud_caption_pin_count();
void hud_caption_count_out();
void hud_caption_clear();
void hud_caption_tick();

// ---- wm_hud_bars.cpp ----
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step);
void hud_panels_show();
void hud_messages_play();
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count);
s32 hud_timed_popup_animate(const u32 *nodes, s32 step);
void hud_init(s32 panels);

// ---- wm_hud_draw.cpp ----
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y);
void hud_text_dl(u32 *dl, u32 item);
void hud_palette_brightest_rgb(u32 sprite, u32 out);
void hud_sprite_alloc(u32 sprite, u16 mode);
void hud_msg_quad_set_texture(u32 sprite, u32 rec);
void hud_layout_init();

// ---- wm_hud_layout.cpp ----
void hud_panels_hide();
void hud_entrance_tick();
void hud_counts_tick();

// ---- wm_hud_panels.cpp ----
void hud_draw_all(s32 skip);
void hud_free_nodes();
void hud_panel_copy_template(u8 slot);
void hud_slots_layout();
void hud_panels_draw(s32 unused);

// ---- wm_ladder.cpp ----
void state_B1_cage_hang_hit();
void state_B1_cage_hang_hit_body(u32 ctx);
void state_B6_cage_whip_attacker_body(u32 ctx);
void state_B7_cage_whip_defender_body(u32 ctx);
void state_AB_cage_climb_start();
void state_B8_run_at_cage_climber();
void state_B6_cage_whip_attacker();
void state_B7_cage_whip_defender();
void ai_mode_25_apron();
void state_AB_cage_climb_start_body(u32 ctx);
void state_B8_run_at_cage_climber_body(u32 ctx);
void state_AF_cage_yank_defender();
void state_B3_cage_wall_turn_to_opponent();
void state_B4_cage_escape();
void state_AF_cage_yank_defender_body(u32 ctx);
void state_B3_cage_wall_turn_to_opponent_body(u32 ctx);
void state_B4_cage_escape_body(u32 ctx);
void cage_wall_unfold_point(Wrestler *w, s16 zone, s16 kind, u32 out);
void cage_drop_down_target(Wrestler *w, Wrestler *other, Vec3 *target);

// ---- wm_main_anim_setup.cpp ----
void tlut_channel_to_ia16(u32 tlut, u8 channel);
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd);
void gfx_pool_free(u32 pool);
u32 gfx_pool_take_vtx(u32 pool, u16 n);
u32 gfx_pool_take_cmds(u32 pool, u16 n);
s32 mesh_morph_load(s16 slot, u32 mesh, u16 file_a, u16 file_b, u16 file_c);
void morph_buffers_free();
void mesh_morph_lerp(s16 slot, u32 mesh, f32 t);
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz);
void model_build_set(s16 slot, s8 type);
void vtx_bounds(u32 node, Vec3 *center, Vec3 *max, Vec3 *min);
s16 anim_slot_anim(s16 slot);
u32 anim_slot_event(s16 slot);
void anim_system_init();
void anim_system_free();
void model_scale_apply(s16 slot);
f32 model_size_scale(s16 slot);
void model_part_bounds(s16 slot);
void gfx_pool_reset(u32 pool);
u32 anim_record_events(s16 anim);

// ---- wm_main_appearance.cpp ----
void appearance_layers_stamp(s16 slot, u32 rec);
void band_recolour(s16 slot, const u8 *cols, s16 part, s32 band);
void appearance_build(u32 app, u32 rec);
void appearance_build_preset(u32 src, u32 rec);
void model_record_nullsub(u32 rec);
u32 layer_palette_scan(u32 pal, s32 band, u16 *out, u16 *best);
u32 layer_palette_keys(s16 slot, u32 entries, u32 list, s32 band, u32 dst);
s32 appearance_skin_tone_limit();
s32 appearance_hair_colour_limit();
s32 appearance_body_limit();
s32 appearance_lower_limit();
s32 appearance_upper_limit(s8 unused_a0, s8 idx);
s32 appearance_headwear_limit(s8 unused_a0, s8 idx);
s32 appearance_item27_limit(s8 a0, s8 a1, s8 a2);
s32 appearance_item30_limit(s8 a0, s8 a1, s8 a2);
s32 appearance_item39_limit(s8 a0, s8 a1, s8 a2);
s32 appearance_item42_limit(s8 a0, s8 a1, s8 a2);
s32 appearance_item48_limit(s8 a0, s8 a1, s8 a2);
s32 appearance_item36_limit();
s32 appearance_item9_limit();
s32 appearance_item12_limit(s8 a0);
s32 appearance_item15_limit(s8 a0, s8 a1);
s32 appearance_item18_limit(s8 unused_a0, s8 unused_a1, s8 idx);
s32 appearance_item21_limit();
s32 appearance_face_detail_limit();
void appearance_record_fill(u32 src, u32 rec);  // N64 0x800195FC
void appearance_record_fill(const u8 *app, u32 rec);  // host form
void layers_stamp(s16 slot, u32 entries, u32 list, u8 band, s32 row);
void layers_stamp(s16 slot, const u8 *entries, u32 list, u8 band, s32 row);  // host form

// ---- wm_main_arena.cpp ----
void match_texts_free();
void ring_free();
void ring_build(s32 a0, s16 a1);
void backdrop_build();
void backdrop_animate();
void backdrop_free();
void ring_tick(f32 a);

// ---- wm_main_arena_fx.cpp ----
void flare_sprites_build();

// ---- wm_main_attires.cpp ----
void texts_init(s32 which);
u32 attire_get(s32 id, s32 bank);
u32 roster_blocks_ptr(s32 id);
u32 string_get_a(s32 character, s32 b);
u32 string_get(s32 character, u32 bank);
u32 profile_appearance(s32 name, s32 bank);
s32 profile_byte1(s32 name);
s16 roster_name_id(s16 slot);

// ---- wm_main_backstage.cpp ----
void glare_update();
void glare_free();

// ---- wm_main_boot.cpp ----
void sched_add_client(u32 client, u32 mq);
void rom_dma(u32 rom, u32 dst, s32 len);
void sched_client_add(u32 sc, u32 client, u32 mq);
void gfx_thread_init();
void camera_viewproj_set(u32 cam, u32 proj, u32 view);
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z);
void draw_list_add_unique(u32 node);
void node_attach_display(u32 node, s32 layer);
u32 node_display_append(u32 node);
u32 draw_rec_alloc();
u32 heap_alloc(u32 size);
void camera_persp_norm_set(u32 cam, u16 persp_norm);
void camera_horizon_set(u32 cam, u8 horizon, u8 row);
void heap_free(u32 p);
void nullsub_1(s32 value);

// ---- wm_main_cam_material.cpp ----
void camera_view_build(u32 cam, f32 roll, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, u16 horizon);
void camera_view_build_no_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);
void vec3_set(u32 out, f32 x, f32 y, f32 z);
void light0_color_set(u8 r, u8 g, u8 b, u8 a);
void lights_init();
u32 material_dl_build(u32 mat, s16 state_from_caller);
void material_dl_build_prim(u32 mat);
void material_dl_build_untextured(u32 mat);
void camera_eye_get(f32 *x, f32 *y, f32 *z);
void camera_target_get(f32 *x, f32 *y, f32 *z);

// ---- wm_main_gfx_audio.cpp ----
void gfx_frame_clear(u32 a, u32 b);
void gfx_sync(u32 frame);
void gfx_sync_none();
void gfx_sync_end();
void gfx_sync_reset();
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);
s32 sfx_is_playing(u32 handle);
u32 music_song_start(u32 song);
void music_stop(s32 speed);
s32 music_is_playing();
void lzss_decode(u32 src, u32 dst);
u32 *file_read(u32 *info, u16 id, u32 dest);
u32 sfx_start(s16 n);
void music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);
void music_master_volume_set(s32 vol);
void music_volume_set(s32 vol);

// ---- wm_main_hands_sfx.cpp ----
void sfx_play_slot(s32 slot, s32 id);
void scene_setup(s32 mode);
void scene_draw();
void hand_skin_copy(s32 slot);
s32 sfx_play(s32 id);
void hand_meshes_free();
void crowd_loop_stop(s32 a0);
void anim_hand_pose_set(s16 slot, s16 pose);

// ---- wm_main_mesh_tex.cpp ----
void sprite_tex_overlay(u32 sprite, u16 tex_file, u16 pal_file, u8 base, u8 count, u8 first, u8 mode);
void sprite_flip_x(u32 sprite);
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a);
void node_buffers_free(u32 node, u32 rec);
void mesh_load(u32 mesh, u32 pool, s16 file);
void mesh_free(u32 mesh);
void tex_file_load(u32 tex, s16 tex_file, s16 pal_file);
void tex_file_free(u32 tex);
void vtx_ring_init(u32 ring);
void vtx_ring_free(u32 ring);
void vtx_ring_draw(u32 ring, u32 node, u32 mesh, u32 tex);
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);
void node_buffer_set(u32 node, u32 value);

// ---- wm_main_model_nodes.cpp ----
void limb_shadows_init(u32 nodes, u32 parts);
void limb_shadows_free(u32 nodes, u32 parts);
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b);
void wrestler_models_load_tick();
void model_nodes_build(u32 rec, s16 slot);
void model_load_parts(u32 rec, s32 slot, s32 which);
void part_texture_load_save_palette(u32 part, s32 tex, s32 pal, s32 slot, s32 index);
s32 part_code_depth(s16 code);
s32 part_code_field_copy(s32 field, s16 code);
s32 part_code_field(s32 field, s16 code);

// ---- wm_main_model_tex.cpp ----
void appearance_unpack(u32 packed, u8 *out);
void ring_bounce_start(u16 id);
void wobble_timer_set(s16 frames);
void texture_stamp_by_class(s32 slot, s32 index);
void model_build_textures(s16 slot, u32 rec);
void face_alt_apply(s16 slot);
void tattoo_layers_stamp(s16 slot, u32 entries, u32 list, s8 kind);

// ---- wm_main_models.cpp ----
void wrestler_model_load(s32 slot, s32 name, s32 bank);
void wrestler_nodes_mode_set(s32 slot, u8 mode);
void wrestler_model_free(s32 slot);
s32 point_in_ring_area(f32 x, f32 z);
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z);
void wrestler_model_update(s32 slot, f32 a1, f32 a2);
void wrestler_model_build(s32 slot, u8 *app, s32 profile_byte);
void wrestler_node_modes_pick(s32 slot);

// ---- wm_main_music.cpp ----
s16 music_option_volume();
void rumble_patterns_clear();
void rumble_patterns_stop();
void rumble_patterns_update(s32 paused);
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off);
void music_update(s32 track, s32 fade, s32 enabled);

// ---- wm_main_object_fx.cpp ----
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind);
void object_fx_draw(s16 obj);
u16 object_fx_colour5551(s16 obj);
u32 dl_textured_quad(u32 tex, u32 dl, u32 vtx);

// ---- wm_main_object_models.cpp ----
void arena_props_build();
void arena_props_free();

// ---- wm_main_objects_draw.cpp ----
void objects_draw();
void bitstream_init(BitStream *bs, u32 buf, u8 size);
u32 bitstream_read(BitStream *bs, s32 n);

// ---- wm_main_pads.cpp ----
void pads_read(s32 mode);
void rumble_probe(s32 a0);
void rumble_start(s32 a0);
void rumble_stop(s32 a0);
void rumble_reset(s32 mode);
void pads_read_mask_set(s32 mask);

// ---- wm_main_ring.cpp ----
void rope_shape(u32 vtx, s32 side);
u32 rope_dl(u32 dl);

// ---- wm_main_ropes.cpp ----
void rope_build_side(s32 side);
void ropes_follow_limbs();
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height);
void ropes_build();
void ropes_tick();
void barrier_update();
u32 barrier_side_get(s32 q);
void rope_side_free();
void ring_rope_push(s32 kind, s16 side, f32 along);

// ---- wm_main_scene.cpp ----
void node_recs_centre(u32 node);
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3);
void node_tree_light(u32 node);
s32 view_x_less(u32 a, u32 b);
void scene_depth_update();
void scene_nodes_sort(s32 a0);
void tints_reset();
void tint_set_current(u8 idx, const u8 *rgba);

// ---- wm_main_scenery.cpp ----
void ring4_props_build();

// ---- wm_main_texdl.cpp ----
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h, s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);
void tex_pair_load(u32 pair, s16 file, s16 palette);
void hud_image_build(u32 node, u32 image, f32 x, f32 y);
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha);
void node_free_buffers(u32 node);
void sprite_free(u32 sprite);
void ptr_pair_free(u32 pair);
void tex_mirror_x(u32 tex);
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count);
void node_bind_model(u32 node, u32 table, u32 dl, s16 index);
void vtx_set_xy(u32 vtx, s16 x, s16 y, u16 s, u16 t, u8 r, u8 g, u8 b, u8 a);
void scenery_object_free(u32 parts, u32 dl, s16 count);
void node_bind_model_ex(u32 node, u32 table, u32 dl, s16 index);

// ---- wm_main_text.cpp ----
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
u32 glyph_get(u32 str, u32 flags);
s32 text_token_name_id(u32 str);
s32 text_token_width(u32 str, u32 flags);
void text_measure(u32 text, u32 flags);

// ---- wm_main_text_objects.cpp ----
u32 number_format(u32 out, s32 value, u32 flags);
void text_italic(u32 text, u32 flags);
u32 text_create(u32 str, u32 flags);
void text_outline_pass(u32 text, u32 scratch, u8 colour);
void text_release(u32 text);
void text_render(u32 text, u32 flags);
void texts_free();

// ---- wm_main_textures.cpp ----
void mesh_tris_build(u32 part, u32 mesh);
void mesh_tris_build_b(u32 rec, u32 mesh);
void mesh_verts_build(u32 vtx, u32 mesh);
void mesh_part_alloc(u32 sprite, s32 verts, s32 a2, s32 a3);
void sprite_init(u32 sprite);
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2);
void texture_load_bind(u32 node, s32 a1, s32 a2);
void texture_load_bind_shared(u32 part, s32 tex, s32 pal);
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s32 row);
void mesh_part_load(u32 part, u16 file);
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z);
void tlut_greyscale(u32 tlut, u16 count);
void texture_release_shared(u32 part);
void texture_mask_stamp(u32 part, u32 mask, u16 colour);

// ---- wm_match.cpp ----
void match_main();
void match_setup();
void match_draw(s32 paused);
void match_free();
void match_abort_draw();
void rng_seed_match(s32 skip);
void slot_load_a(s32 slot, s32 file);
void moveset_load(s32 slot, s32 file, u32 attrs);
void match_load_wrestlers();
void match_run();
void match_load();
s16 winner_theme_track();
s16 music_selected();

// ---- wm_math.cpp ----
s32 abs_i(s32 v);
f32 absf(f32 v);
s32 angle_wrap(s32 angle);
f32 angle_to_float(s32 angle);
s32 float_to_angle(f32 radians);
s32 dir8_to(const Vec3 *a, const Vec3 *b);
f32 vec2_len(f32 x, f32 z);
void vec_from_angle(s32 angle, f32 len, Vec3 *out);
void point_at_offset(const Vec3 *base, const Vec3 *offset, s32 angle, Vec3 *out);
s32 ring_zone_of(Vec3 *p);
s32 vec_xz_angle(f32 x, f32 z);
f32 cosf_n64(f32 x);
f32 sinf_n64(f32 x);
s32 angle_add(s32 a, s32 b);
s32 angle_diff(s32 a, s32 b);
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out);
void vec_xz_len_angle(f32 dx, f32 dz, f32 *dist, s32 *angle);
void vec_xz_step(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out);
f32 vec_xz_offset(const Vec3 *from, const Vec3 *to, f32 *out);
s32 angle_to(const Vec3 *from, const Vec3 *to);
f32 vec_xy_offset(const Vec3 *from, const Vec3 *to, f32 *out);
f32 vec_yz_offset(const Vec3 *from, const Vec3 *to, f32 *out);
s32 vec_xz_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out);
s32 vec_xy_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out);
f32 atan2f_n64(f32 y, f32 x);

// ---- wm_model.cpp ----
void slot_load_b(s32 slot, u32 record);
void moveset_unpack(s32 slot, u32 record, u32 attrs);
void node_tree_update(u32 node);
f32 absf_b(f32 x);
void wrestler_data_unpack(u32 rec, u32 data);
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az);
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z);
void mtx_rotate_y(f32 *m, f32 deg);
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 lean, s8 mode);
void model_build_skin(s32 slot);
u32 anim_decode_joint(u32 src, Vec3 *rot, Vec3 *pos);
void anim_frame_events(s32 slot, s32 frame);
void rope_release(s32 slot, s32 limb);
s16 wrestler_model_visible(s32 slot, s32 visible);
void rope_attach(s32 slot, s32 limb, s32 side, s32 rope);
void mtx_identity(u32 m);
void mtx_scale(f32 *m, f32 x, f32 y, f32 z);
void mtx_translate(u32 m, f32 x, f32 y, f32 z);
void mtx_translate(f32 *m, f32 x, f32 y, f32 z);  // the same on a host matrix (a stack local in the original)
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
void mtx_mul(const f32 *a, const f32 *b, f32 *out);
void file_lookup(u32 *out, u16 id);
unsigned long long bits_read(u32 data, s32 n, s32 go);
void anim_stream_advance(s32 slot);
void model_decode_frame(s32 slot);
void model_decode_frame_interp(s32 slot, s32 phase);
void anim_load(s32 slot, s32 anim, s32 frame);
void anim_stream_open(s16 slot, s16 anim);
void model_blend_prev(s16 slot, s16 frame, s8 mode);
void ropes_release_all(s16 slot);
s32 wrestler_model_set_costume(s32 slot, s32 id, s32 costume);

// ---- wm_object.cpp ----
s8 object_free_slot();
void state_95_crowd_weapon_grab();
void object_model_update(s32 obj, s32 holder, s32 type, void *io);
s32 weapon_pick_type(Wrestler *w, s32 how);
void weapon_release(Wrestler *w);
f32 weapon_tip_point(Wrestler *w, Vec3 *out);
void state_95_crowd_weapon_grab_body(u32 ctx);
void objects_clear_all();
void objects_update();
void objects_cleanup();

// ---- wm_pause.cpp ----
s32 pause_menu_backdrop(u32 *dl, s16 opening);
void pause_menu_init();
void pause_menu_free();
s16 pause_menu_update(s32 player);
s32 pause_menu_sprites(u32 *dl, s16 draw);
u8 cpu_slot_mask();

// ---- wm_replay_rec.cpp ----
void replay_record();
void replay_record_objects(u32 rec);

// ---- wm_results.cpp ----
void text_layer_build();
void results_page_text(u32 *dl);
s32 results_page_draw();

// ---- wm_rng.cpp ----
s32 rand_pool_next();
s32 chance_check(s32 per_mille);
s32 rng_match();
u32 rng_main();

// ---- wm_run.cpp ----
void state_33_settle_after_animation();
void state_9D_roll_to_ring_side();
void state_A3_running_leap_over_downed_opponent();
void rope_rebound_slide(Wrestler *w);
s32 run_start(u32 ctx, u32 dir_addr);
s32 run_toward_ropes_check(Wrestler *w);
s32 run_inputs(u32 ctx);
s32 whip_run_inputs(Wrestler *w, Wrestler *opp, u16 pressed);
s32 run_attack_input(u32 ctx);
s32 run_step(u32 ctx, s32 mode);
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held);
s32 corner_run_step(u32 ctx);
void state_9D_roll_to_ring_side_body(u32 ctx);
s32 wrestler_probe_contact(Wrestler *w, Vec3 *d, s32 exclude);
u32 wrestler_probe_walls(Wrestler *w, s32 mode, Vec3 *d);
s32 move_event(u32 ctx, s32 ev);
void anim_end_apply(Wrestler *w);
void anim_end_height(Wrestler *w);
s32 dpad_to_side(u16 held);
s32 dpad_diagonal_quadrant(u16 held);
s32 climb_check(Wrestler *w, Wrestler *o);
void apron_settle_on_side(Wrestler *w);
void state_03_running();
void state_04_running_rope_rebound();
void state_05_hit_by_runner();
void state_06_running_r_button_move();
void state_0E_shove_at_wall_defender();
void state_15_run_into_corner();
void state_17_run_knockout_fall();
void state_18_slumped_in_corner();
void state_19_turning_in_corner();
void state_7C_running_move_off_the_side();
void state_83_running_flying_move();
void state_A2_leap_over_downed_opponent();
void state_A5_running_grapple_defender();
s32 run_collide(Wrestler *w, s32 mode, u16 buttons);
s32 side_point(Vec3 *from, s32 angle, Vec3 *out);
void state_08_running_weapon_strike();
void state_A4_running_grapple_attacker();
void state_A6_running_corner_grapple_attacker();
void state_A7_running_corner_grapple_defender();
void state_15_run_into_corner_body(u32 ctx);
void state_17_run_knockout_fall_body(u32 ctx);
void state_18_slumped_in_corner_body(u32 ctx);
void state_19_turning_in_corner_body(u32 ctx);
void state_03_running_body(u32 ctx);
void state_04_running_rope_rebound_body(u32 ctx);
void state_05_hit_by_runner_body(u32 ctx);
void state_06_running_r_button_move_body(u32 ctx);
s32 run_exit_check(u32 ctx, s32 angle);
s32 run_corner_stop(Wrestler *w, s32 push);
void state_0E_shove_at_wall_defender_body(u32 ctx);
s32 may_leave_ring(Wrestler *w);
void wrestlers_knock_off_apron(Wrestler *w, u32 loc_mask, u32 flags);
void state_A7_running_corner_grapple_defender_body(u32 ctx);
void state_08_running_weapon_strike_body(u32 ctx);
void state_A4_running_grapple_attacker_body(u32 ctx);
void state_A5_running_grapple_defender_body(u32 ctx);
void state_A6_running_corner_grapple_attacker_body(u32 ctx);
u16 relative_position(Wrestler *a, Wrestler *b);
void state_83_running_flying_move_body(u32 ctx);
void state_7C_running_move_off_the_side_body(u32 ctx);
void state_0D_shove_at_wall_attacker();
void state_1D_ducking_runner();
void state_1E_runner_hop_over();
void state_0D_shove_at_wall_attacker_body(u32 ctx);

// ---- wm_simulate.cpp ----
void match_simulate_result();
void match_simulate_rank_slots(s8 *groups);
s8 match_simulate_draw_top(s8 *groups);
s8 match_simulate_draw_bottom(s8 *groups);

// ---- wm_stand.cpp ----
void taunt_stir_check(Wrestler *w, Wrestler *o);
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode);
void health_regen(Wrestler *w, s32 op);
s32 illegal_check(Wrestler *w);
s32 wrestler_may_act(Wrestler *w);
s32 stand_flags_update(Wrestler *w);
void tag_reach_flags_update(Wrestler *w);
s32 apron_grapple_start(Wrestler *w, Wrestler *o);
s32 input_apron_moves(u32 ctx, u16 held);
s32 may_act_b(Wrestler *w, u16 held);
s32 input_run(u32 ctx);
s32 input_climb_turnbuckle(u32 ctx, u16 walk_bits);
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held);
s32 input_l(u32 ctx);
s32 corner_free(Wrestler *w);
s32 input_weapon_grab(u32 ctx, u16 bits);
void state_00_pre_bell();
void state_01_standing();
void state_09_apron_dodge();
void state_1B_taunt();
void state_1C_corner_taunt();
void state_79_drop_down();
void state_7A_climb_onto();
s32 input_a(u32 ctx);
void taunt_hold_opponent(u32 ctx);
// 0x800F6144: no code of its own, the middle of taunt_stir_check at 0x800F6124
s32 opponent_switch_nearest(Wrestler *w, u16 pressed);
s32 apron_line_snap(Wrestler *w);
s32 cage_climb_check(u32 ctx, u16 dpad);
void state_79_drop_down_body(u32 ctx);
void state_7A_climb_onto_body(u32 ctx);
s32 nearest_corner(Wrestler *w, Vec3 *point, s32 mode);
s32 input_apron_dpad(Wrestler *w, s32 a, s32 b, s32 c, s32 d);
s32 input_c_up(u32 ctx, u16 dpad);
s32 input_r(u32 ctx);
s32 input_stick(u32 ctx);
void state_9E_through_ropes_out_of_ring();
void wrestlers_by_distance(Wrestler *w, const Vec3 *point, NearbyEntry *list, u16 mask);
s16 dpad_ring_side(Wrestler *w, u16 held);
void state_9E_through_ropes_out_of_ring_body(u32 ctx);
void apron_keep_in_bounds(u32 ctx, f32 scale);
void nullsub_hud_a();

// ---- wm_strike.cpp ----
void state_30_knocked_down();
void state_36_off_balance();
void state_4F_blocking();
void wrestler_set_step(Wrestler *w, s32 step);
s32 running_ground_attack_check(Wrestler *w, Wrestler *o, f32 reach, s32 *angle, s32 mode);
void apron_line_pos(Wrestler *w, Vec3 *out);
s16 apply_damage(Wrestler *src, Wrestler *att, Wrestler *def);
s32 chance_roll(Wrestler *w, Wrestler *o, s32 kind);
void region_add(Wrestler *w, s32 region, s32 delta);
s16 wrestler_health_eff(Wrestler *w);
void wrestler_add_spirit(Wrestler *w, s32 n);
void wrestler_bbox(Wrestler *w);
void strike_land(Wrestler *w, Wrestler *d, u32 flags);
s32 strike_counter_check(Wrestler *d, Wrestler *w);
void relative_facing(Wrestler *w, Wrestler *d);
s32 move_aftermath_check(Wrestler *w, Wrestler *att, Wrestler *d, s32 how);
void state_30_knocked_down_body(u32 ctx);
s16 strike_reaction_anim(Wrestler *w, s32 fallback);
s8 strike_slide(Wrestler *w);
s32 angle_to_side(s32 angle);
s16 anim_style(Wrestler *w, s32 variant);
void input_history_clear(s8 slot);
void input_press_kind(s8 slot, u8 *out);
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 mode);
s32 input_b(u32 ctx);
void apron_strike_start(u32 ctx);
void state_07_running_shoulder_block();
void state_1A_corner_rebound_strike();
void state_1F_apron_strike_into_ring();
void state_22_strike();
void state_23_strong_strike();
void state_24_strike_at_runner();
void state_29_break_up_pin_or_hold();
void state_2B_strike_at_opponent_slumped_in_corner();
void state_2C_strike_at_opponent_held_upside_down();
void state_31_technical_knockout_stagger();
void state_38_knocked_back();
void state_50_block_hit();
void state_28_weapon_ground_attack();
void state_B0_strike_at_opponent_on_cage_wall();
void stats_slot_count(Wrestler *w, s32 kind);
void relative_side(Wrestler *w, Wrestler *other);
void state_B0_strike_at_opponent_on_cage_wall_body(u32 ctx);
s32 dazed_turn_target(Wrestler *w, s32 *out);
void wrestler_pair_set_state_move(Wrestler *w, s32 state, Wrestler *o, s32 o_state);
void wrestler_pair_set_state(Wrestler *w, s32 state, Wrestler *o, s32 o_state);
void pair_link_clear_others(Wrestler *w);
void wrestler_start_move(Wrestler *w, s32 slot, s32 move);
void wrestler_settle_pose(Wrestler *w);
void damage_history_add(Wrestler *w, s32 amount, s32 skip);
s32 knockdown_dir_from_zone(Wrestler *w, u16 sides);
s32 strike_hit_test(Wrestler *w, s16 kind);
void hit_candidates(Wrestler *w, s32 kind, s8 *out);
void state_1A_corner_rebound_strike_body(u32 ctx);
void state_07_running_shoulder_block_body(u32 ctx);
void state_1F_apron_strike_into_ring_body(u32 ctx);
void state_22_strike_body(u32 ctx);
void state_23_strong_strike_body(u32 ctx);
void state_24_strike_at_runner_body(u32 ctx);
void state_28_weapon_ground_attack_body(u32 ctx);
void state_26_weapon_swing_light_body(u32 ctx);
void state_29_break_up_pin_or_hold_body(u32 ctx);
void state_2B_strike_at_opponent_slumped_in_corner_body(u32 ctx);
void state_2C_strike_at_opponent_held_upside_down_body(u32 ctx);
void state_B2_cage_wall_strike_body(u32 ctx);
s32 input_c_left_held(u32 ctx);
void state_26_weapon_swing_light();
void state_32_bleeding_stagger();
void state_B2_cage_wall_strike();
void wrestler_set_generic_move(Wrestler *w, s32 move);
void stats_count_landed(Wrestler *w);
u64 stats_landed_total(s32 slot);

// ---- wm_strike_exchange.cpp ----
void state_5A_strike_exchange_attacker();
void state_5B_strike_exchange_defender();
void state_5C_mount_tackle_attacker();
void state_5D_mount_tackle_defender();
void state_5E_tackle_strike_exchange_attacker();
void state_5F_tackle_strike_exchange_defender();
void state_60_mount_from_side_attacker();
void state_61_mount_from_side_defender();
void state_62_mount_attacker();
void state_63_mount_defender();
void state_5A_strike_exchange_attacker_body(u32 ctx);
void state_5B_strike_exchange_defender_body(u32 ctx);
void state_5C_mount_tackle_attacker_body(u32 ctx);
void state_5D_mount_tackle_defender_body(u32 ctx);
void state_5E_tackle_strike_exchange_attacker_body(u32 ctx);
void state_5F_tackle_strike_exchange_defender_body(u32 ctx);
void state_60_mount_from_side_attacker_body(u32 ctx);
void state_61_mount_from_side_defender_body(u32 ctx);
void state_62_mount_attacker_body(u32 ctx);
void state_63_mount_defender_body(u32 ctx);
void ground_strikes_attacker_buttons(u32 ctx);
s32 ground_strikes_check_push_off(u32 ctx);
s32 ground_strikes_defender_guard(u32 ctx);
void grapple_strikes_move_pick(u32 ctx);
s32 grapple_strikes_attacker_next_blow(u32 ctx);
s32 grapple_strikes_defender_block(u32 ctx);
void grapple_strikes_defender_reverse(u32 ctx);
s32 grapple_strikes_check_reversal(u32 ctx);

// ---- wm_strings.cpp ----
s32 music_select(s32 id);
u32 str_copy(u32 to, u32 from);
s32 string_get_b(s32 id);

// ---- wm_tag.cpp ----
void state_97_tag_received();
void state_99_apron_partner_waiting();
void state_A9_run_in();
void wrestler_move_pos_to_pelvis(Wrestler *w);
void state_BA_run_to_side_point_body(u32 ctx);
void state_A9_run_in_body(u32 ctx);
s8 wrestler_slide_b(Wrestler *w, f32 scale);
void pair_scripted_place(Wrestler *w, Wrestler *other, s32 a2);
s32 pair_slide_step(Wrestler *w, Wrestler *other);
s32 illegal_man_leave(Wrestler *w);
s32 apron_side_ok(Wrestler *w);
void state_99_apron_partner_waiting_body(u32 ctx);
void state_97_tag_received_body(u32 ctx);
void tag_in(Wrestler *w);
s32 tag_may_be_in_ring(Wrestler *w);
s32 may_stay_inside(Wrestler *w);
void state_02_apron_corner_walk();
void state_89_walk_to_climb();
void state_96_illegal_man_return();
void state_98_tag_out();
void state_9A_leave_after_fall();
void state_AA_illegal_man_leave();
void state_89_walk_to_climb_body(u32 ctx);
void state_96_illegal_man_return_body(u32 ctx);
void state_BA_run_to_side_point();
void state_9A_leave_after_fall_body(u32 ctx);
void state_AA_illegal_man_leave_body(u32 ctx);
s32 tag_try_partner(Wrestler *w, u16 buttons);
s32 dist_between(Wrestler *a, Wrestler *b);
void tag_exchange(Wrestler *a, Wrestler *b, s16 at_step2);
void state_98_tag_out_body(u32 ctx);
void partner_in_move(Wrestler *w);
s32 input_tag(u32 ctx);

// ---- wm_uncategorized.cpp ----
void state_BC_unused_test_pose();
void nullsub_5(u32 cause);
void nullsub_9();
void nullsub_10();

// ---- wm_walk.cpp ----
void state_AC_cage_hang();
void state_AD_cage_fall_off();
void taunt_finisher_upgrade(u32 ctx);
u32 walk_move(u32 ctx, u16 dpad);
void state_AC_cage_hang_body(u32 ctx);
void state_AE_cage_yank_attacker_body(u32 ctx);
void state_B5_cage_top_climb_over_body(u32 ctx);
s16 walk_vector(Wrestler *w, s16 dir);
s32 turnbuckle_anim(Wrestler *w);
s32 wrestler_region_condition(Wrestler *w, s16 region);
s32 walk_anim_starting(Wrestler *w);
s16 anim_pick(u32 ctx, s32 kind, s32 angle);
s16 anim_pick_hurt(Wrestler *w, const Wrestler *opp, s32 angle);
f32 walk_speed(Wrestler *w, Vec3 *speeds, s32 mode);
u32 walk_step(u32 ctx, u16 buttons, s32 flags);
s32 dpad_dir8(u16 buttons);
void turnbuckle_check(u32 ctx, s32 moving);
s16 anim_style_variant(Wrestler *w, s32 fallback);
void state_AE_cage_yank_attacker();
void state_B5_cage_top_climb_over();
void state_AD_cage_fall_off_body(u32 ctx);
s32 side_input_check(Wrestler *w, u16 held);
s32 angle_to_corner(Wrestler *w, s32 corner);
s32 anim_pick_hurt_b(Wrestler *w, const Wrestler *opp, s32 kind);

// ---- wm_wrestler.cpp ----
void wrestler_update(s32 slot);
void wrestler_unpair(Wrestler *w);
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag);
void wrestlers_update_all(s32 op);
void hit_flash(Wrestler *w);
void hits_taken_decay(Wrestler *w, s32 op);
void state_move_step_auto(u32 ctx);
void wrestler_joints_update();
void anim_end_location(Wrestler *w);
s32 pose_lying(Wrestler *w);
s32 pose_lying_set_flags(Wrestler *w);
void input_history_push(s32 slot);
void tag_rules_check(Wrestler *w);
void wrestler_tick(s32 slot);
u32 input_remap(s16 pad, u32 word, u32 button);
s32 cage_wall_corner_clear(Wrestler *w);
void wrestler_set_state(Wrestler *w, s32 state);
void wrestler_set_state_now(Wrestler *w, s32 state);
void wrestler_set_state_free(Wrestler *w, s32 state);
void wrestler_set_state_free_now(Wrestler *w, s32 state);
s32 match_play_stopped();
s32 spirit_update(Wrestler *w, Wrestler *other, s32 mode);
void run_in_fresh_clear(Wrestler *w);
void state_move_step(u32 ctx, s32 opp_state, s32 push_index, s32 step_mask);
void out_of_place_timer(Wrestler *w);
void finisher_mode_end(Wrestler *w, u16 buttons);
u8 wrestler_team_member(s16 slot);
void hit_flash_clear(s32 slot);
s32 is_finisher_mode_short(s32 slot);
void wrestler_pair_set_state_now(Wrestler *w, s32 state, Wrestler *o, s32 o_state);
void wrestler_angle_dist_to(Wrestler *w, Wrestler *o, s32 *angle_out, f32 *dist_out);

// ---- not decompiled yet: declared as the decompiled code calls them ----
s16 ai_advantage(s8 kind);  // N64 0x8010F930 (wm_ai.cpp; called before its definition)
s16 ai_block_timer();  // N64 0x80112814  // N64 0x80112814
s16 ai_counter_run_wait_frames(s8 frames);  // N64 0x801175D4
void ai_decide_ring_simple();  // N64 0x8010B280
s16 ai_evade_timer();  // N64 0x80112078
u8 ai_go_outside_steps();  // N64 0x80114470  // N64 0x80114470
s32 ai_ground_move_needs_pickup();  // N64 0x8010DAB8
s8 ai_lockup_dir_move();  // N64 0x8010EF1C
s8 ai_lockup_special();  // N64 0x8010E6F0
s8 ai_lockup_tag_check();  // N64 0x8010F6B4
s8 ai_lockup_whip_check();  // N64 0x8010F4D4
s32 ai_mode_99_a_chance();  // N64 0x8011964C
s32 ai_mode_99_stick_chance();  // N64 0x8011975C
void ai_mode_run(s16 mode);  // N64
s16 ai_partner_mode(s32 kind);  // N64 0x8010CDD4
s16 ai_pick_dpad(u32 table);  // N64 0x8010B208
s8 ai_runner_target(s16 quad);  // N64 0x8011505C
void ai_set_mode_if_new(s16 mode);  // N64 0x8010AB90
void ai_set_mode_now(s16 mode);  // N64 0x8010AB48
s32 audio_sfx_start(s32 handle, s32 vol);  // N64 0x800233B0
void audio_voices_set(s32 mask, s32 value);  // N64 0x80022F8C
u32 cur_frame_sp(u32 frame);  // N64
s16 grapple_strikes_blows_left(s16 slot);  // N64 0x8010A7BC
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz);  // N64 0x800301B0
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);  // N64 0x800308C0
f32 sqrtf_n64(f32 x);  // N64 0x8002FCB0
void state_5A_strike_exchange_attacker_body(u32 ctx);  // N64 0x80107950
void state_5B_strike_exchange_defender_body(u32 ctx);  // N64 0x80107F1C
void state_5C_mount_tackle_attacker_body(u32 ctx);  // N64 0x80108404
void state_5D_mount_tackle_defender_body(u32 ctx);  // N64 0x80108508
void state_5E_tackle_strike_exchange_attacker_body(u32 ctx);  // N64 0x801086BC
void state_5F_tackle_strike_exchange_defender_body(u32 ctx);  // N64 0x80108B6C
void state_60_mount_from_side_attacker_body(u32 ctx);  // N64 0x80108F08
void state_61_mount_from_side_defender_body(u32 ctx);  // N64 0x80109178
s16 strikes_defender_guard_count(s16 slot);  // N64 0x8010A81C
s32 text_char_len(u32 str);  // N64 
s32 text_glyph_width(u32 str, u32 flags);  // N64 
u32 virt_to_phys(u32 addr);  // N64 0x8002FC50
void (*state_handler(s32 state))();  // N64

}  // namespace wm2000
