// Every decompiled function, by file, with the original's names (see games/vpw2/symbols/).
// Written by tools/decomp/decomp_integrate.py: one heading per file, then what the decompiled code calls
// that is not decompiled yet.
#pragma once
#include "vp_host.h"
#include "vp_libultra.h"

namespace vpw2 {

// ---- records shared between files ----
// A planar segment between two points as the original builds it on the stack (16 bytes): the x / z
// difference, the xz length and the xz angle (4096 to the turn). Has no address of its own: the
// original inlines the computation (once in relative_position, eight times in lying_body_axis).
struct XzSeg {
    f32 dx;
    f32 dist;
    f32 dz;
    s32 angle;
};

// ---- helpers with no N64 address of their own, shared between files ----
void xz_seg(f32 ax, f32 az, f32 bx, f32 bz, XzSeg *out);  // defined in vp_math.cpp
s32 xz_angle_sext12(s32 v);  // defined in vp_math.cpp
s32 fd3dc_help_chance();  // defined in vp_uncategorized.cpp
void hud_screen_node(u32 node);  // defined in vp_hud.cpp
void hud_sprite_bind(u32 sprite, u32 rec);  // defined in vp_hud.cpp
void hud_sprite_tint(u32 sprite);  // defined in vp_hud.cpp
void appearance_base_inl(u32 rec, u32 meshes, u32 palettes, const u8 *app);  // defined in vp_main_appearance.cpp
void appearance_layers_inl(u32 dst, u32 list, const u8 *item, u32 slots);  // defined in vp_main_appearance.cpp
void appearance_meshes_inl(u32 rec, u32 list, u32 slots);  // defined in vp_main_appearance.cpp
void rec_flags_or(u32 rec, u32 mask);  // defined in vp_main_appearance.cpp
s32 xz_angle_wrap(s32 d);  // defined in vp_math.cpp

// ---- records shared between files ----
// The 8-byte bit reader of bitstream_init (as No Mercy's nm_main_text.h BitStream); the original keeps it on the
// caller's stack (vp_main_model_tex.cpp).
struct BitStream {
    u32 buf;   // +0 N64 address of the bytes
    u8 size;   // +4 length in bytes
    u8 bit;    // +5 bit within the current byte (0-7)
    u16 byte;  // +6 current byte
};

// ---- helpers shared between files ----
// mtx_rotate_y (0x80010CE4, not decompiled yet) on a host matrix (a stack local in the original); the u32 form
// writes RDRAM.
void mtx_rotate_y(f32 *m, f32 deg);
// mtx_mul_point_xz (0x80010F04) with host outputs (vp_main_anim_setup.cpp); the u32 form writes RDRAM.
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz);
// The library matrix helpers (0x80023310 and up), in vp_math.cpp; the u32 forms work on RDRAM.
void mtx_identity(f32 *m);                                         // 0x800342E0 (guMtxIdentF)
void mtx_scale(f32 *m, f32 x, f32 y, f32 z);                       // 0x800344C0 (guScaleF)
void mtx_scale(u32 m, f32 x, f32 y, f32 z);
void mtx_translate(f32 *m, f32 x, f32 y, f32 z);                   // 0x80034580 (guTranslateF)
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);  // 0x800345E0 (guMtxXFMF)
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

// ---- vp_aerial.cpp ----
void dive_aim(Wrestler *w, Wrestler *o);
s32 special_move_kind(Wrestler *w, Wrestler *o, s32 kind);
void dive_land_hit(Wrestler *w, Wrestler *d);
void state_0A_turnbuckle_perch(WrestlerCtx *ctx);
void state_82_dive(WrestlerCtx *ctx);
void aerial_step(Wrestler *w, Wrestler *o, s32 aim);
s32 dive_counter(Wrestler *d, Wrestler *w);
void state_7B_rope_taunt(WrestlerCtx *ctx);
void state_7C_ropes_aerial(WrestlerCtx *ctx);
void state_7E_apron_dive(WrestlerCtx *ctx);
void state_80_apron_to_ring_move(WrestlerCtx *ctx);

// ---- vp_ai.cpp ----
void ai_decide_engage_chance();
void ai_try_running_attack(s32 kind);
void ai_state_init(s32 slot);
void ai_floor_timer(s32 slot);
void ai_mode_history_push(s32 slot);
s32 ai_mode_recent(s32 mode, s32 n);
s32 ai_history_count(s32 slot, s16 value, s32 n, s32 mode);
s32 ai_chance_by_opp_health();
s32 ai_vs_runner_armed();
void ai_decide_apron_vs_floor();
void ai_decide_apron_vs_ring();
void ai_decide_apron_side();
void ai_decide_floor();
void ai_decide_apron_vs_area40();
void ai_decide_area40_vs_area40();
s32 ai_decide_tag();
s32 ai_focus_switch_check();
s32 ai_tag_help_check();
s32 ai_tag_reach_check();
s32 ai_tag_reach();
s32 ai_partner_busy();
s32 ai_tag_extra();
s32 ai_tag_position(u16 loc, s32 quad, s32 zone);
s32 ai_decide_floor_timeout();
s32 ai_trait_flag2();
s32 ai_decide_apron_jump();
void ai_decide_close();
void ai_decide_opponent_focused();
void ai_decide_in_ring_main();
s32 ai_decide_vs_carried();
void ai_decide_wait_or_engage();
s32 ai_decide_at_distance();
s32 ai_decide_floor_b();
s32 ai_side_target(s32 *out);
s32 ai_decide_vs_down_b();
void ai_decide_vs_opponent_down();
s32 ai_decide_finisher();
void ai_decide_move_list();
s32 ai_finisher_check();
s32 ai_finisher_kind();
s32 ai_list_pick_b(s32 slot);
s32 ai_try_pick_up();
s32 ai_third_party_active();
void ai_decide_vs_lying_b();
s32 ai_decide_vs_lying_c();
s32 ai_list_filter(s32 count, s32 *fav, s32 *rest, u32 list);
void ai_lists_init(s32 slot);
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs);
void ai_finisher_validate(s32 slot);
s32 ai_wants_tag_out(Wrestler *w);
s32 ai_apron_walk();
void ai_set_mode_b(s32 mode);
void ai_set_mode_arg(s32 mode, s16 arg);
s32 ring_quadrant(const Wrestler *w);
void ai_update_perception();
f32 ai_perceive(f32 value, f32 cap);
u16 ai_pick_dpad(u32 table);
void ai_mode_0_think();
void ai_mode_6_strike();
u16 ai_pick_strike_move(s32 flags, s32 kind, s32 *out_index);
void ai_mode_12_strike_follow();
s32 ai_run_strike_dir();
void ai_mode_18_after_whip();
s32 ai_meet_runner_mode(s32 kind);
void ai_mode_19_meet_runner();
s32 ai_lockup_special();
s32 ai_lockup_move_list(u32 *list);
s32 ai_lockup_ropes();
s32 ai_lockup_finisher();
s32 ai_lockup_dir_move();
s32 ai_lockup_free_dir();
s32 ai_chance_by_advantage();
s32 ai_advantage(s32 kind);
void ai_mode_33_whip_reverse();
void ai_mode_34_ground_hold();
s32 ai_evade_timer();
s32 ai_block_timer();
void ai_mode_58_approach_downed();
void ai_mode_63_react_dazed();
void ai_mode_69_strike_facing();
s32 ai_apron_react();
s32 ai_corner_is_free(s32 dir);
void ai_mode_77_vs_carried();
f32 ai_struggle_rate(u32 b);
void ai_mode_96_circle_then_block();
s32 ai_run_time(s32 walk_frames);
void ai_mode_102_walk_to();
void ai_stick_taunt();
s32 ai_tag_side_check();
s32 angle_dir8_back(s32 angle);
s32 angle_dir8(s32 angle);
s32 illegal_man_may_be_in_ring(s32 slot);
void ai_update(s32 slot);
void ai_choose_mode();
void ai_decide_ring_vs_floor();
s32 ai_try_corner_climb();
s32 ai_try_line_up_on_lying_opponent();
s32 ai_decide_ring_edge(s32 kind);
s32 ai_line_up(s32 *out);
s32 ai_list_pick_a(s32 slot);
s32 ai_list_pick_c(s32 slot);
s32 ai_try_ground_move(s32 kind);
s32 ai_list_pick_d(s32 slot);
s32 ai_try_run_at_dazed_opponent();
s32 ai_list_pick_floor_a(s32 slot);
s32 ai_list_pick_floor_b(s32 slot);
void ai_finisher_class(s32 slot);
s32 ai_situation(const Wrestler *w, const Wrestler *self, s32 prev);
void ai_set_mode(s32 mode);
s32 ai_faced_by(const Wrestler *a, const Wrestler *b);
void ai_mode_1_engage();
void ai_mode_3_run_in_and_counter();
void ai_mode_4_line_up_and_run_in();
void ai_mode_7_hold_r();
void ai_mode_13_run_and_strike();
void ai_mode_14_side_step_and_run();
void ai_mode_16_line_up_and_run_in_strike();
void ai_mode_24_counter_l();
void ai_mode_28_lockup_choose();
void ai_mode_29_lockup_press_move();
void ai_mode_32_grappled_struggle();
void ai_mode_35_wait();
void ai_mode_36_apron();
void ai_mode_42_drop_off_apron();
void ai_mode_46_walk();
void ai_mode_51_approach();
void ai_mode_52_evade_grapple();
void ai_mode_54_run_away();
void ai_mode_55_back_off();
void ai_mode_57_block_dive();
void ai_mode_59_taunt();
void ai_mode_61_running_strike();
void ai_mode_64_get_up();
void ai_mode_70_walk_zone();
void ai_mode_71_walk_to_partner();
void ai_mode_72_go_outside();
s32 ai_go_outside_steps();
void ai_mode_73_walk_to_edge_and_dive();
void ai_mode_75_run_to_corner_and_climb();
void ai_mode_78_run();
void ai_mode_79_kick_catch();
void ai_mode_80_leg_caught();
void ai_mode_82_walk_to_team_corner();
void ai_mode_92_approach_downed_opponent_and_act();
void ai_mode_100_vs_lying();
void ai_mode_101_run_to();
void ai_mode_106_vs_runner_reply();
void ai_mode_107_approach_downed_opponent_by_angle();
void ai_mode_112_fetch_crowd_weapon();
void ai_mode_113_lockup_direction();
void ai_mode_114_walk_around();
void ai_mode_115_circle();
void ai_mode_118_running();
void ai_mode_123_c_left_turn();
void ai_mode_127_l_vs_runner();
void ai_mode_129_run_ropes();
void ai_mode_130_lockup_react();
void ai_mode_131_apron_walk_to_tag();
void ai_mode_135_lockup();
void ai_mode_2_grapple_approach();
void ai_mode_8_go_pin();
void ai_mode_22_pick_up();
void ai_mode_23_pickup();
void ai_mode_25_strike();
void ai_mode_26_grapple();
void ai_mode_30_grapple_strikes();
void ai_mode_31_grapple_strikes_defend();
void ai_mode_43_leave_ring();
void ai_mode_48_taunt_unless_special();
void ai_mode_49_walk_to_opponent();
void ai_mode_50_run();
void ai_mode_53_wait_then_grapple();
void ai_mode_56_hold_block();
void ai_mode_62_c_left();
void ai_mode_65_wait_long();
void ai_mode_66_dodge_dive();
void ai_mode_67_move_to_corner();
void ai_mode_81_walk_down();
void ai_mode_83_c_left_at_downed_opponent();
void ai_mode_87_c_left_or_strike_at_downed_opponent();
void ai_mode_97_walk_to_opponent_zone_axis();
void ai_mode_99_run_attack();
void ai_mode_103_go_to_corner();
void ai_mode_104_finisher_taunt_then_grapple();
void ai_mode_105_corner_set_up();
void ai_mode_111_spin_dazed_opponent();
void ai_mode_116_ground_strikes();
void ai_mode_117_ground_strikes_defend();
void ai_mode_124_lockup_rear_hold();
void ai_mode_126_special_move();
void ai_mode_128_timed_follow_up_strike();
void ai_mode_132_stop_run();
void ai_mode_133_go_to_place_40();
void ai_mode_134_walk_down_from_place_40();
void ai_decide_in_ring();
void ai_decide_standing();
s32 ai_decide_change_area();
void ai_decide_floor_vs_ring();
void ai_decide_apron_vs_apron();
void ai_decide_ring_vs_area40();
void ai_decide_floor_vs_area40();
void ai_decide_area40_vs_ring();
void ai_decide_area40_vs_apron();
void ai_decide_area40_vs_floor();
void ai_press_focus_switch();
void ai_decide_far();
void ai_decide_far_b();
void ai_decide_close_b();
s32 ai_mode_104_pair_chance();
void ai_decide_vs_lying();
s32 ai_decide_vs_down_far(s32 slot);
s32 ai_decide_vs_down_near(s32 slot);
void ai_set_mode_now(s32 mode);
void ai_set_mode_if_new(s32 mode);
void ai_pick_mode_weighted(u32 table);
void ai_pick_mode_weighted_idle(u32 table);
f32 ai_side_distance(s32 side, const Vec3 *p);
void ai_decide_ring_simple();
s32 ai_ground_move_needs_pickup();
void ai_others_dirs(s32 *out);
s32 ai_lockup_rear_hold_check();
s32 ai_lockup_carry_check();
void ai_ground_hold_struggle_points(s32 n);
s32 ai_ground_strikes_a_chance();
s32 ai_ground_strikes_taunt_chance();
s32 dir8_to(const Vec3 *from, const Vec3 *to);

// ---- vp_anim.cpp ----
void wrestlers_animate();
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode);
s32 head_look_update(s32 slot, u32 lean);
void wrestler_anim_invalidate(Wrestler *w);
void anim_player_set(u8 *p, s16 anim);
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode);

// ---- vp_bounds.cpp ----
s32 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale);
f32 body_radius_toward(Body *b, const Vec3 *point);
s32 wrestler_slide(Wrestler *w, f32 scale);
s32 wrestler_push_apart(Wrestler *w, f32 scale, u16 mask, s32 exclude, s32 mode);
u32 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, Vec3 *pts3, Vec3 *pt, u16 mask, u32 joints, s32 apply);
void wrestler_translate(Wrestler *w, const Vec3 *d);
void lying_body_axis(Wrestler *w, Body *out, s32 a2);
void wrestler_translate_xyz(Wrestler *w, const Vec3 *d);
void wrestler_contact_list(Wrestler *w, void *out);

// ---- vp_camera.cpp ----
void node_floor_place(u32 node, u32 place);
void camera_set(u32 src);
void camera_update(s32 hold);
void camera_target();
s32 fade_in_step(s32 r, s32 g, s32 b);
s32 fade_out_step(s32 r, s32 g, s32 b);
s32 camera_state_class(s32 slot);

// ---- vp_camera_frame.cpp ----
void camera_frame_pair(s16 word, u16 *slots);

// ---- vp_camera_preset.cpp ----
void camera_preset(s16 word, u16 *slots);

// ---- vp_counter.cpp ----
void state_6E_strike_countered(WrestlerCtx *ctx);
void state_71_dive_dodge(WrestlerCtx *ctx);
void state_72_catch_holder(WrestlerCtx *ctx);
void state_73_catch_held(WrestlerCtx *ctx);
void state_76_grapple_deflected(WrestlerCtx *ctx);
void state_91_catch_flyer(WrestlerCtx *ctx);
void state_92_caught_flying(WrestlerCtx *ctx);
void object_hand_over(Wrestler *w, Wrestler *from);
void state_6D_counter_strike(WrestlerCtx *ctx);
void state_6F_counter_b(WrestlerCtx *ctx);
void state_70_counter_b_taken(WrestlerCtx *ctx);
s32 finisher_full_spirit_roll(const Wrestler *w);
void state_75_grapple_deflect(WrestlerCtx *ctx);

// ---- vp_down.cpp ----
void state_34_down(WrestlerCtx *ctx);
void state_35_dazed(WrestlerCtx *ctx);
void state_6C_hit_while_down(WrestlerCtx *ctx);
void state_99_spin_dazed(WrestlerCtx *ctx);
void state_9A_spun(WrestlerCtx *ctx);
s32 cover_side_pick(const Wrestler *rec, s32 angle);
s32 down_count_allowed(const Wrestler *w);
void state_3E_pair_receiver(WrestlerCtx *ctx);
void state_42_corner_reversal(WrestlerCtx *ctx);
void state_37_held_upside_down(WrestlerCtx *ctx);
void state_39_flip_downed_opponent_attacker(WrestlerCtx *ctx);
void state_3A_flipped(WrestlerCtx *ctx);
void state_45_cover_from_standing(WrestlerCtx *ctx);
void state_46_pin_start(WrestlerCtx *ctx);
void state_47_pin_attacker(WrestlerCtx *ctx);
void state_48_pin_defender(WrestlerCtx *ctx);
void state_79_over_ropes(WrestlerCtx *ctx);
void state_25_getup_attack(WrestlerCtx *ctx);
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, Vec3 *pts3, u32 joints);
s32 ground_approach_plan(WrestlerCtx *ctx, const Vec3 *target, s32 advance);
s32 mash_count(Wrestler *w, u16 pressed, s32 op);
s32 recover_tick(Wrestler *w, u16 pressed);
s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay);
void state_3B_pickup_attacker(WrestlerCtx *ctx);
void state_3C_pickup_defender(WrestlerCtx *ctx);
void state_49_ground_grapple_approach(WrestlerCtx *ctx);
void state_4A_ground_grappled(WrestlerCtx *ctx);
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed);
s32 wait_for_diver(const Wrestler *w);
void state_52_get_up(WrestlerCtx *ctx);
void get_up_finish(WrestlerCtx *ctx);
s32 get_up_anim(const Wrestler *w);
void state_74_grapple_evade(WrestlerCtx *ctx);
void state_3D_pull_down(WrestlerCtx *ctx);
void state_3F_corner_turn_round(WrestlerCtx *ctx);
void state_41_corner_hang_flip(WrestlerCtx *ctx);
void state_43_yank_down(WrestlerCtx *ctx);
void wrestler_push_bounds_along_side(WrestlerCtx *ctx, f32 scale);
void state_51_crouch_after_get_up(WrestlerCtx *ctx);
void blood_stamp_apply(s16 slot);
void state_32_bleeding(WrestlerCtx *ctx);
void wrestler_pair_set_state_now(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
s32 damage_history_ratio(const Wrestler *w, s32 *hits, s32 *ratio);
s32 escape_time(Wrestler *w, Wrestler *other, s32 op);
void lying_anim_settle(Wrestler *w);
s32 ground_grapple_start(Wrestler *w, Wrestler *o);

// ---- vp_frame.cpp ----
void stats_clear(s32 slot);
s32 move_metrics_measure(s32 slot);
void damage_history_init(Wrestler *w);
void damage_history_tick();
void referee_count_tick();
s32 match_clock_tick();
s32 match_end(u32 cause);
s32 wrestler_out_ends_match(s32 slot);
s32 match_result(u32 code);
void wrestler_reset(s32 slot, s32 roster, s32 mode);
void match_init_wrestlers();
void match_record_fall(const s32 *winners, const s32 *losers, u32 code, s32 record_stats);
s32 result_stats_record(const s32 *winners, const s32 *losers, u32 code);
s32 elimination_record(s32 slot);
s32 match_events();
s32 run_in_try(s32 slot);
s32 match_end_start(s32 winner, s32 loser, u32 code);
void match_frame_extras();
s32 clock_tick(s32 *c, s32 frames_per_second);
void clock_init(s32 *p, s32 a, s32 b);
void match_tick();
void run_in_check();
s32 match_hud_hidden();
void match_hud_init(s32 count);
void countout_restart();
s32 countout_tick();
void match_fall_recorded_nop();
void match_buffers_reset();
s32 replay_new_frame();

// ---- vp_grapple.cpp ----
void state_58_move_attacker(WrestlerCtx *ctx);
void state_59_move_defender(WrestlerCtx *ctx);
void state_65_runner_countered(WrestlerCtx *ctx);
void state_67_chain_move_defender(WrestlerCtx *ctx);
void state_68_carry_move(WrestlerCtx *ctx);
void state_69_carry_move_defender(WrestlerCtx *ctx);
void state_8D_double_team_b(WrestlerCtx *ctx);
void state_8E_double_team_victim(WrestlerCtx *ctx);
s32 move_anim_offset(const Wrestler *w, const Wrestler *d, s32 move);
s32 reversal_check(Wrestler *d, Wrestler *a);
s32 move_follow_up(WrestlerCtx *ctx);
void state_88_rear_hold(WrestlerCtx *ctx);
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist);
void whip_place_runner(Wrestler *w, Wrestler *o);
void state_11_apron_lockup_c_down(WrestlerCtx *ctx);
void state_12_apron_lockup_pushed(WrestlerCtx *ctx);
s32 rope_push_steer(const Wrestler *w, const Wrestler *o, u32 at);
u16 rope_push_targets(const Wrestler *w, const Wrestler *o);
s32 rope_push_end(const Wrestler *w, const Wrestler *o, u16 dpad);
s32 rope_push_blocked(Wrestler *w, Wrestler *o);
void state_8A_carry(WrestlerCtx *ctx);
void state_8B_carried(WrestlerCtx *ctx);
void carry_walk(Wrestler *w, Wrestler *c, u16 b);
void state_53_grapple_attempt(WrestlerCtx *ctx);
void grapple_attempt_start_anim(WrestlerCtx *ctx);
s32 grapple_attempt_target(Wrestler *w);
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def);
s32 grapple_double_team_check(Wrestler *att, Wrestler *def);
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *c, u16 kind);
void state_54_grapple_attacker(WrestlerCtx *ctx);
void state_55_grapple_defender(WrestlerCtx *ctx);
void grapple_anim_attacker(Wrestler *w, Wrestler *other);
void grapple_defender_anim(Wrestler *w, Wrestler *att);
s32 lockup_slide_in(WrestlerCtx *ctx);
void grapple_walk(WrestlerCtx *ctx, u32 pair);
s32 lockup_slide_in_defender(Wrestler *w, const Wrestler *att);
s32 grapple_timer(WrestlerCtx *ctx);
s32 lockup_input(WrestlerCtx *ctx);
s32 grapple_reversal_start(Wrestler *att, Wrestler *def);
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed);
void state_62_move_walk_attacker(WrestlerCtx *ctx);
void state_63_move_follow_up_defender(WrestlerCtx *ctx);
s32 move_walk_target(Wrestler *a, Wrestler *b);
void move_walk_step(Wrestler *a, Wrestler *b);
void double_team_place(WrestlerCtx *ctx);
s32 double_team_slide(WrestlerCtx *ctx);
s32 wrestler_slide_with(Wrestler *w, s32 slot, f32 scale);
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints);
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints);
void state_9E_floor_to_apron_grapple(WrestlerCtx *ctx);
void floor_grapple_anim(WrestlerCtx *ctx);
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s32 mode);
void state_64_counter_runner(WrestlerCtx *ctx);
void state_66_chain_move(WrestlerCtx *ctx);
void state_8C_double_team_a(WrestlerCtx *ctx);
s32 move_chain_check(WrestlerCtx *ctx);
void state_0B_whip_attacker(WrestlerCtx *ctx);
void state_0C_whip_runner(WrestlerCtx *ctx);
s32 lockup_time_limit(const Wrestler *w, const Wrestler *other);
u32 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask);
void state_8F_floor_grapple_attacker(WrestlerCtx *ctx);
void state_90_pulled_from_above(WrestlerCtx *ctx);
void state_9F_floor_to_apron_grappled(WrestlerCtx *ctx);
s32 floor_grapple_slide(WrestlerCtx *ctx);
void move_texture_stamp(Wrestler *w, Wrestler *other);
void state_89_carried_escape(WrestlerCtx *ctx);
void state_2D_floor_strike_at_apron(WrestlerCtx *ctx);
void state_56_lockup_struggle_attacker(WrestlerCtx *ctx);
void state_57_lockup_struggle_defender(WrestlerCtx *ctx);
s32 move_allowed(const Wrestler *w, const Wrestler *o, s32 move);
s32 whip_target(WrestlerCtx *ctx, s32 d);
s32 grapple_attempt_from_floor(WrestlerCtx *ctx);
s32 grapple_attempt_plain_reach(WrestlerCtx *ctx);
void grapple_start_pair(Wrestler *att, Wrestler *def);
s32 wrestler_slide_with_mask(Wrestler *w, u16 mask, s32 exclude, f32 scale);
u32 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
void slide_vector_from_point(Wrestler *w, const Vec3 *to, s32 frames);

// ---- vp_hold.cpp ----
void state_4B_hold(WrestlerCtx *ctx);
void state_4C_held(WrestlerCtx *ctx);
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons);
void hud_caption_show(s16 kind, s16 value);

// ---- vp_hud.cpp ----
void hud_text(u32 node, u32 sprite, const HudTextStyle *st);
void hud_count_hide();
void hud_count_show(s16 count);
void hud_countout_hide();
void hud_countout_number(s16 n);
void hud_result_message(u32 cause);
s32 wrestler_opponent_slot(s32 slot);
u16 wrestlers_status_bits();
s32 wrestler_health_low(s32 slot);
s32 hud_spirit_value(s32 slot, u32 value, u32 timer);
void hud_clock_draw(s16 seconds, s16 minutes);
s32 hud_clock_event_draw(const u32 *nodes, s32 step);
void hud_rope_break_message();
void hud_near_fall_message();
u8 slots_human_legal_mask();
s32 is_special(s32 slot);
void hud_slot_name_text(s16 slot, s16 id);
void hud_caption_pin_count();
void hud_caption_count_out();
void hud_points_message_kind1(s16 n);
void hud_points_message_kind2(s16 n);
void hud_points_message_kind0(s16 n);
void hud_caption_clear();
void point_rule_caption(s16 kind);
void point_rule_caption_check(Wrestler *w);
void hud_caption_tick();

// ---- vp_hud_bars.cpp ----
void hud_messages_play();
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step);
void hud_panels_show();
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count);
void arena_props_build();

// ---- vp_hud_draw.cpp ----
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y);
void hud_text_dl(u32 *dl, u32 item);
void hud_palette_brightest_rgb(u32 sprite, u32 out);
void hud_sprite_alloc(u32 sprite, u16 mode);
void hud_msg_quad_set_texture(u32 sprite, u32 rec);
void hud_layout_init();

// ---- vp_hud_layout.cpp ----
void hud_panels_hide();
void hud_counts_tick();

// ---- vp_hud_panels.cpp ----
void hud_draw_all(s32 skip);
void hud_free_nodes();
void hud_panel_copy_template(u8 slot);
void hud_slots_layout();
void hud_panels_draw(s32 unused);

// ---- vp_ladder.cpp ----
void objects_update();

// ---- vp_main_anim_setup.cpp ----
void texture_load_bind_shared(u32 sprite, u16 tex, u16 pal);
void tlut_channel_to_ia16(u32 tlut, u8 channel);
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd);
void gfx_pool_reset(u32 pool);
void gfx_pool_free(u32 pool);
u32 gfx_pool_take_vtx(u32 pool, u16 n);
u32 gfx_pool_take_cmds(u32 pool, u16 n);
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, u32 ox, u32 oz);
void model_build_set(s16 slot, s8 type);
void vtx_bounds(u32 node, u32 center, u32 max, u32 min);
s16 anim_slot_anim(s16 slot);
u32 anim_slot_event(s16 slot);
void anim_system_init();
void anim_system_free();
void model_scale_apply(s16 slot);
void anim_load(s32 slot, s32 anim, s32 frame);
f32 model_size_scale(s16 slot);
void anim_hand_pose_set(s16 slot, u16 pose);
void model_part_bounds(s16 slot);
void model_animate(s16 slot, s16 anim, s16 frame, Vec3 *pos, s32 a4, s32 a5);
s16 roster_name_id(s16 slot);
u32 anim_events_ptr(s32 anim);

// ---- vp_main_appearance.cpp ----
void band_recolour(s16 slot, u32 layer, s16 part, u8 band);
s32 layer_palette_scan(u32 pal, u32 band, u16 *colours, u16 *keys);
u8 layer_palette_keys(s16 slot, u32 list, u32 parts, u32 out);
void appearance_build(const u8 *appearance, u32 rec);
void model_record_build(u8 *app, u32 rec);
void layers_stamp(s16 slot, u32 layers, u32 parts, u8 band, s8 row);
s32 appearance_tone_limit();
s32 appearance_hair_colour_limit();
s32 appearance_body_limit();
s32 appearance_lower_limit(s32 /*body*/);
s32 appearance_upper_limit(s8 body, s8 idx);  // body not read
s32 appearance_head_wear_limit(s8 flag, s8 idx);
s32 appearance_byte30_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/);
s32 appearance_byte33_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/);
s32 appearance_byte42_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/);
s32 appearance_byte45_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/);
s32 appearance_byte51_limit(s32 /*body*/, s32 /*lower*/, s32 /*upper*/);
s32 appearance_byte39_limit();
s32 appearance_head_style_limit();
s32 appearance_face_limit(s32 /*style*/);
s32 appearance_face_kind_limit(s32 /*style*/, s32 /*shape*/);
s32 appearance_byte18_limit(s32 a0, s32 a1, s32 part);
s32 appearance_facial_hair_limit(s32 /*style*/, s32 /*shape*/);
s32 appearance_face_detail_limit(s32 /*style*/, s32 /*shape*/);
s32 appearance_face_detail2_limit(s32 /*style*/, s32 /*shape*/);
s32 appearance_mask_style_limit();
s32 appearance_mask_shape_limit();
s32 appearance_mask_face_limit();
s32 appearance_mask_kind_limit();
s32 appearance_mask_piece_limit();
void appearance_item_parts(u32 rec, const u8 *src, u8 variant, u8 set);  // src: the caller's host appearance copy

// ---- vp_main_arena.cpp ----
void ring_build(s32 count, s32 arena);
void ring_free();
void ring_tick(f32 a0);
void backdrop_build();
void backdrop_animate();
void backdrop_free();
s16 arena_variant_kind();

// ---- vp_main_arena_fx.cpp ----
void flare_sprites_build();

// ---- vp_main_attires.cpp ----
void texts_init(s32 which);
void texts_free();
u32 string_get_a(s16 ch, s16 id);
u32 string_get(s32 id, s32 bank);
u32 profile_appearance(s16 name, s16 bank);
s16 profile_byte1(s16 name);
s32 profile_voice_ids(s16 name);
s32 roster_theme_track(s16 ch);
u32 attire_get(s32 id, s32 variant);
u32 profile_record_get(s32 id);

// ---- vp_main_backstage.cpp ----
void glare_update();
void glare_free();

// ---- vp_main_boot.cpp ----
void sched_add_client(u32 client, u32 mq);
void rom_dma(u32 rom, u32 dst, s32 len);
void heap_free(u32 p);
void sched_client_add(u32 sc, u32 client, u32 mq);
void gfx_thread_init(s32 a0);
void camera_viewproj_set(u32 cam, u32 proj, u32 view);
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z);
void draw_list_add_unique(u32 node);
void node_attach_display(u32 node, s32 vtx_count);
u32 node_display_append(u32 node);
u32 draw_rec_alloc();
u32 heap_alloc(u32 size);
void camera_persp_norm_set(u32 cam, u16 persp_norm);
void camera_horizon_set(u32 cam, u8 horizon, u8 row);
void nullsub_1(s32 a0);

// ---- vp_main_cam_material.cpp ----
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

// ---- vp_main_gfx_audio.cpp ----
void gfx_frame_clear(u32 a, u32 b);
void gfx_sync(u32 frame);
void gfx_sync_none();
void gfx_sync_end();
void gfx_sync_reset();
s32 sfx_is_playing(u32 handle);
u32 music_song_start(u32 song);
void music_stop(s32 speed);
s32 music_is_playing();
void lzss_decode(u32 src, u32 dst);
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);
u32 *file_read(u32 *info, u16 id, u32 dest);
u32 sfx_start(s32 n);
u32 music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);
void music_master_volume_set(s8 vol);
void music_volume_set(s32 vol);

// ---- vp_main_hands_sfx.cpp ----
void crowd_sfx_play(s32 id);
void hand_meshes_load(s32 a0);
void hand_skin_copy(s32 slot);
s32 sfx_play(s32 id);
void hand_meshes_free();
void hand_meshes_update();
void crowd_loop_stop(s32 a0);
void sfx_play_slot(s16 slot, s16 id);

// ---- vp_main_mesh_tex.cpp ----
void sprite_tex_overlay(u32 sprite, u16 tex_file, u16 pal_file, u8 base, u8 count, u8 first, u8 mode);
void sprite_flip_x(u32 sprite);
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a);
void node_buffers_free(u32 node, u32 rec);
void mesh_load(u32 mesh, u32 pool, u16 file);
void mesh_free(u32 mesh);
void tex_file_load(u32 tex, u16 tex_file, u16 pal_file);
void tex_file_free(u32 tex);
void vtx_ring_init(u32 ring);
void vtx_ring_free(u32 ring);
void vtx_ring_draw(u32 ring, u32 node, u32 mesh, u32 tex);
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);
void node_buffer_set(u32 p, u32 value);

// ---- vp_main_model_nodes.cpp ----
void limb_shadows_init(u32 nodes, u32 parts);
void limb_shadows_free(u32 nodes, u32 parts);
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b);
void model_nodes_build(u32 rec, s16 slot);
void wrestler_models_load_tick();
void model_load_parts(u32 rec, s16 slot, s16 which);
void part_texture_load(u32 sprite, s16 tex, s16 pal, s16 slot, s16 node);
s32 part_code_field(s32 field, s16 code);
s32 part_code_top_x2(s16 code);
s32 extra_part_offset_node(s32 field, s16 code);

// ---- vp_main_model_tex.cpp ----
void appearance_unpack(u32 packed, u8 *appearance);
void ring_bounce_start(u16 id);
void texture_stamp_by_class(s16 slot, s16 obj);
void model_build_textures(s16 slot, u32 rec);
void appearance_fixed(s16 name, s16 bank, u8 *appearance);
void torn_mask_apply(s16 slot);
void tone_layers_stamp(s16 slot, u32 layers, u32 parts, s8 type);
void model_build_head_textures(s16 slot, u32 rec);
void ramp_band_apply(s16 slot, s16 ramp, u8 band);
void head_ramps_apply(s16 slot, u32 rec);
void ramp_colour_pair(u32 pair, u32 out);
void mask_colours_set(s16 slot, u32 rec);

// ---- vp_main_models.cpp ----
void wrestler_model_load(s32 slot, s32 name, s32 bank);
void wrestler_nodes_mode_set(s32 slot, u8 mode);
void wrestler_model_free(s32 slot);
s32 point_in_ring_area(f32 x, f32 z);
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z);
void wrestler_model_update(s32 slot, f32 a1, f32 a2);
void wrestler_model_build(s16 slot, u8 *app, s16 profile_byte);
void wrestler_node_modes_pick(s32 slot);
void model_record_nop(u32 rec);

// ---- vp_main_music.cpp ----
s16 music_master_volume_get();
void rumble_patterns_clear();
void rumble_patterns_stop();
void rumble_patterns_update(s32 paused);
void music_update(s32 track, s32 fade, s32 level);
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off);

// ---- vp_main_object_fx.cpp ----
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind);
void object_fx_draw(s16 obj);
u16 object_fx_colour5551(s16 obj);
u32 dl_textured_quad(u32 tex, u32 dl, u32 vtx);

// ---- vp_main_object_models.cpp ----
void arena_props_free();

// ---- vp_main_objects_draw.cpp ----
void match_texts_free();
void objects_draw();
void bitstream_init(BitStream *bs, u32 buf, u8 size);
u32 bitstream_read(BitStream *bs, s32 n);

// ---- vp_main_pads.cpp ----
void pads_read(s32 a0);
void rumble_probe(s32 a0);
void rumble_start(s32 a0);
void rumble_stop(s32 a0);
void rumble_reset(s32 mode);
void pads_read_mask_set(s32 mask);

// ---- vp_main_ring.cpp ----
void rope_shape(u32 vtx, s32 side);
u32 rope_dl(u32 dl);

// ---- vp_main_ropes.cpp ----
void rope_build_side(s32 side);
void ropes_follow_limbs();
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height);
void ring_rope_push(s32 kind, s32 side, f32 along);
void ropes_build();
void ropes_tick();
void ropes_free();
void barrier_update();
u32 barrier_side_get(s32 q);
void rope_attach(s16 slot, s16 limb, s16 side, s16 rope);

// ---- vp_main_scene.cpp ----
void node_recs_centre(u32 node);
void light_set(u32 nodes, u32 pos, s32 a2, s32 a3);
void node_tree_light(u32 node);
s32 view_x_less(u32 a, u32 b);
void scene_depth_update();
void scene_nodes_sort(s32 a0);
void tints_reset();
void tint_set_current(u8 idx, const u8 *rgba);

// ---- vp_main_sound_banks.cpp ----
s16 wrestler_voice_id(s16 slot, s16 kind);
void sfx_bank1_load();
void sfx_bank1_free();
s16 sfx_bank1_play(s16 id);
s16 voice_banks_load();
void voice_banks_free();
s16 voice_play(s16 id);

// ---- vp_main_texdl.cpp ----
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h, s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);
void tex_pair_load(u32 dst, s16 file, s16 palette);
void hud_image_build(u32 node, u32 glyph, f32 x, f32 y);
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha);
void node_free_buffers(u32 node);
void sprite_free(u32 sprite);
void ptr_pair_free(u32 pair);
void tex_mirror_x(u32 tex);
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count);
void node_bind_model(u32 node, u32 table, u32 dl, s16 index);
void vtx_set_xy(u32 vtx, s16 x, s16 y, u16 s, u16 t, u8 r, u8 g, u8 b, u8 a);
void scenery_object_free(u32 parts, u32 dl, s16 count);
void node_bind_model_ex(u32 node, u32 parts, u32 user, s16 index);

// ---- vp_main_text.cpp ----
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
u32 glyph_get(u32 str, u32 flags);
s32 text_token_name_id(u32 str);
s32 text_token_width(u32 str, u32 flags);
void text_measure(u32 text, u32 flags);

// ---- vp_main_text_objects.cpp ----
u32 number_format(u32 out, s32 value, u32 flags);
u32 text_create(u32 str, u32 flags);
void text_italic(u32 text, u32 flags);
void text_outline_pass(u32 text, u32 scratch, u8 colour);
void text_release(u32 text);
void text_render(u32 text, u32 flags);

// ---- vp_main_textures.cpp ----
void mesh_tris_build(u32 part, u32 mesh);
void mesh_tris_build_b(u32 rec, u32 mesh);
void mesh_verts_build(u32 vtx, u32 mesh);
void mesh_part_alloc(u32 part, s16 verts, s16 tris, s16 cmds);
void sprite_init(u32 sprite);
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2);
void tlut_greyscale(u32 tlut, u16 count);
void texture_load(u32 sprite, s16 tex, s16 pal);
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s8 row);
void mesh_part_load(u32 part, u16 file);
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z);
void vtx_greyscale(u32 p, s16 n);
void texture_release_shared(u32 part);
void texture_stamp_mask(u32 part, u32 mask, u16 colour);

// ---- vp_match.cpp ----
void match_main();
void match_frame();
void match_tick_stub(s32 unused);
void match_setup();
void match_free();
void match_load();
void match_load_wrestlers();
void match_abort_draw();
void rng_seed_match(s32 skip);
void slot_load_a(s32 slot, s32 file);
void moveset_load(s32 slot, s32 file, u32 attrs);
void match_draw(s32 paused);
s32 winner_theme_track();
s32 music_selected();

// ---- vp_math.cpp ----
s32 abs_i(s32 v);
f32 absf(f32 v);
s32 angle_wrap(s32 a);
f32 angle_to_float(s32 a);
s32 float_to_angle(f32 r);
f32 vec2_len(f32 x, f32 z);
void point_at_offset(const Vec3 *base, const Vec3 *offset, s32 angle, Vec3 *out);
s32 ring_zone_of(const Vec3 *p);
s32 angle_add(s32 a, s32 b);
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out);
s32 vec_xz_angle(f32 x, f32 z);
void vec_from_angle(s32 angle, f32 len, Vec3 *out);
f32 cosf_n64(f32 x);
f32 sinf_n64(f32 x);
s32 angle_approach(s32 *angle, s32 target, s32 step);
s32 angle_diff(s32 a, s32 b);
void vec_xz_len_angle(f32 x, f32 z, f32 *len, s32 *angle);
void step_xz_over_frames(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out);
f32 line_xz(const Vec3 *from, const Vec3 *to, void *out);
s32 angle_to(const Vec3 *from, const Vec3 *to);
f32 line_xy(const Vec3 *from, const Vec3 *to, void *out);
f32 line_yz(const Vec3 *from, const Vec3 *to, void *out);
s32 vec_xz_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out);
s32 vec_xy_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out);
f32 atan2f_n64(f32 x, f32 z);

// ---- vp_model.cpp ----
void slot_load_b(s32 slot, u32 data);
void mtx_mul(const f32 *a, const f32 *b, f32 *out);
void node_tree_update(u32 node);
f32 absf_b(f32 x);
unsigned long long bits_read(u32 data, s32 n, s32 go);
void wrestler_data_unpack(u32 rec, u32 data);
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az);
void mtx_set_translation(u32 m, f32 x, f32 y, f32 z);
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z);  // the same on a host matrix
void mtx_rotate_y(u32 m, f32 deg);
void anim_stream_fetch(s32 slot, s32 pri);
void anim_stream_open(s16 slot, s16 anim);
void anim_stream_advance(s32 slot);
void model_build_skin(s16 slot);
u32 anim_decode_joint(u32 src, Vec3 *rot, Vec3 *pos);
void anim_frame_events(s16 slot, s16 frame);
s16 wrestler_model_visible(s16 slot, s16 visible);
void file_lookup(u32 *out, u16 id);
void model_decode_frame(s16 slot);
void model_decode_frame_interp(s16 slot, s16 phase);
void ropes_release_all(s32 slot);
void model_blend_prev(s16 slot, s16 frame, s8 mode);
void rope_release(s16 slot, s16 limb);
s32 wrestler_model_set_costume(s16 slot, s16 roster, s32 costume);
void moveset_unpack(s32 slot, u32 data, u32 attrs);

// ---- vp_object.cpp ----
void objects_cleanup();
s32 object_free_slot();
f32 weapon_mid_point(Wrestler *w, Vec3 *out);
void object_model_update(s32 obj, s32 holder, s32 type, ObjectPose *io);
void state_93_crowd_weapon_grab(WrestlerCtx *ctx);
void objects_match_init();
s32 weapon_pick_type(Wrestler *w, s32 flags);
void weapon_release(Wrestler *w);

// ---- vp_pause.cpp ----
s32 pause_menu_backdrop(u32 *dl, s16 opening);
void pause_menu_init();
void pause_menu_free();
s16 pause_menu_update(s32 player);
s32 pause_menu_sprites(u32 *dl, s16 draw);

// ---- vp_replay_rec.cpp ----
void replay_record();
void replay_record_objects(u32 rec);

// ---- vp_results.cpp ----
void text_layer_build();
void banner_text_draw(u32 *dl);
s32 text_layer_draw();

// ---- vp_rng.cpp ----
s32 rand_pool_next();
s32 rng_match();
s32 chance_check(s32 n);
u32 rng_main();

// ---- vp_run.cpp ----
void state_33_settle(WrestlerCtx *ctx);
void state_A0_leapfrog(WrestlerCtx *ctx);
void state_A1_run_dodge(WrestlerCtx *ctx);
void state_18_corner_slump(WrestlerCtx *ctx);
void state_19_run_stop_turn(WrestlerCtx *ctx);
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing);
void state_03_run(WrestlerCtx *ctx);
void state_04_run_rebound(WrestlerCtx *ctx);
void state_05_runner_bump(WrestlerCtx *ctx);
void state_06_run_r_move(WrestlerCtx *ctx);
s32 run_start(WrestlerCtx *ctx, s32 *dir);
s32 run_inputs(WrestlerCtx *ctx, f32 opp_distance);
s32 whip_run_inputs(Wrestler *w, Wrestler *opp, u16 pressed);
s32 run_attack_input(WrestlerCtx *ctx);
s32 run_step(WrestlerCtx *ctx, s32 mode);
s32 run_collide(Wrestler *w, s32 mode, u16 held);
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held);
s32 run_step_to_side(WrestlerCtx *ctx);
s32 run_side_stop(Wrestler *w, s32 mode);
void state_0E_shoved(WrestlerCtx *ctx);
void state_9B_roll(WrestlerCtx *ctx);
void state_9C_climb(WrestlerCtx *ctx);
void state_A2_running_grapple_attacker(WrestlerCtx *ctx);
void state_A3_running_grapple_defender(WrestlerCtx *ctx);
s32 wrestler_probe_contact(Wrestler *w, const Vec3 *d, s32 exclude);
u32 wrestler_probe_walls(Wrestler *w, u32 joints, const Vec3 *d);
s32 dpad_to_side(u16 buttons);
s32 dpad_diagonal_quadrant(u16 buttons);
s32 climb_check(Wrestler *w, Wrestler *o);
void apron_settle_on_side(Wrestler *w);
void state_15_run_into_wall(WrestlerCtx *ctx);
void state_17_run_knockout_fall(WrestlerCtx *ctx);
s32 run_toward_ropes_check(Wrestler *w);
void state_08_run_weapon_strike(WrestlerCtx *ctx);
s32 move_event(WrestlerCtx *ctx, u32 bits);
void anim_end_apply(Wrestler *w);
void anim_end_height(Wrestler *w);
s32 side_point(const Vec3 *p, s32 angle, Vec3 *out);
void state_81_running_move(WrestlerCtx *ctx);
void state_7A_running_target_move(WrestlerCtx *ctx);
void state_1E_run_hop_over(WrestlerCtx *ctx);
void state_0D_shove(WrestlerCtx *ctx);
void state_1D_l_vs_runner(WrestlerCtx *ctx);
void state_A4_running_corner_grapple_attacker(WrestlerCtx *ctx);
void state_A5_running_corner_grapple_defender(WrestlerCtx *ctx);
void rope_rebound_slide(Wrestler *w);
s32 run_exit_check(WrestlerCtx *ctx, s32 angle);
s32 may_leave_ring(const Wrestler *w);
void wrestlers_knock_off_apron(Wrestler *w, s32 a, u32 bits);
u32 relative_position(Wrestler *a, Wrestler *b);
void state_B1_against_side_ropes(WrestlerCtx *ctx);

// ---- vp_simulate.cpp ----
void match_simulate_result();
void match_simulate_pick_sides(s32 *winners, s32 *losers);
void match_simulate_rank_slots(s32 *bins);
s32 match_simulate_draw_slot(s32 *bins, s32 from_top);
void match_simulate_advance_clock(u32 *code);
s32 match_simulate_result_allowed(Wrestler *w, s32 code);
s32 finish_moves_list(Wrestler *w, s32 *out, u32 mask);
s32 finish_moves_pick(const s32 *list, s32 *out, u32 mask);

// ---- vp_stand.cpp ----
void state_01_stand(WrestlerCtx *ctx);
void state_09_apron_dodge(WrestlerCtx *ctx);
void state_1B_taunt(WrestlerCtx *ctx);
void taunt_stir_check(Wrestler *w, Wrestler *o);
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode);
void health_regen(Wrestler *w, s32 op);
s32 illegal_check(Wrestler *w);
s32 wrestler_may_act(Wrestler *w);
s32 stand_flags_update(Wrestler *w);
void tag_reach_flags_update(Wrestler *w);
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o);
s32 input_apron_moves(WrestlerCtx *ctx, u16 dpad);
s32 may_act_b(const Wrestler *w, u16 dpad);
s32 input_c_up_drop_down(WrestlerCtx *ctx, u16 dpad_hi);
s32 input_climb_turnbuckle(WrestlerCtx *ctx, u16 dpad);
s32 input_a(WrestlerCtx *ctx);
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held);
s32 input_r(WrestlerCtx *ctx);
s32 input_l(WrestlerCtx *ctx);
s32 input_stick(WrestlerCtx *ctx);
s32 corner_free(const Wrestler *w);
void state_1C_corner_taunt(WrestlerCtx *ctx);
void state_77_drop_down(WrestlerCtx *ctx);
s32 input_run(WrestlerCtx *ctx);
void state_00_pre_bell(WrestlerCtx *ctx);
void taunt_hold_opponent(WrestlerCtx *ctx);
void state_78_climb_onto(WrestlerCtx *ctx);
s32 opponent_switch_nearest(Wrestler *w, u16 pressed);
s32 nearest_corner(Wrestler *w, const Vec3 *p, s32 kind);
s32 input_apron_dpad(WrestlerCtx *ctx, u32 dpad, s32 mode);
s32 input_c_up(WrestlerCtx *ctx, u32 dpad);
s32 input_apron_to_place40(WrestlerCtx *ctx);
s32 input_place40_to_apron(WrestlerCtx *ctx, u32 mask);
s32 input_floor_climb_side(WrestlerCtx *ctx, u32 mask);
s32 input_place40_dive(WrestlerCtx *ctx, u32 mask);
s32 input_weapon_grab(WrestlerCtx *ctx, u32 mask);
void opponent_changed_stub(s32 slot, s32 opponent);
void wrestlers_by_distance(Wrestler *w, const Vec3 *from, void *out, u16 mask);
s32 dpad_side_for_facing(Wrestler *w, u16 dpad);
s32 wrestler_snap_to_rope_line(Wrestler *w);

// ---- vp_strike.cpp ----
void state_36_off_balance(WrestlerCtx *ctx);
void state_4F_block(WrestlerCtx *ctx);
void wrestler_set_step(Wrestler *w, s32 step);
s32 body_in_reach(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode);
void apron_line_pos(const Wrestler *w, Vec3 *out);
void wrestler_add_spirit(Wrestler *w, s32 n);
void wrestler_bbox(Wrestler *w);
s32 strike_hit_test(Wrestler *w, s32 kind);
s32 strike_counter_check(Wrestler *d, Wrestler *w);
void relative_side(Wrestler *w, const Wrestler *other);
void relative_facing(const Wrestler *w, Wrestler *d);
void state_1A_corner_rebound_strike(WrestlerCtx *ctx);
void state_07_running_shoulder_block(WrestlerCtx *ctx);
void state_1F_apron_strike(WrestlerCtx *ctx);
void state_22_strike(WrestlerCtx *ctx);
void state_23_strong_strike(WrestlerCtx *ctx);
void state_24(WrestlerCtx *ctx);
void state_2B(WrestlerCtx *ctx);
void state_2C_strike_held_upside_down(WrestlerCtx *ctx);
void state_30_knocked_down(WrestlerCtx *ctx);
s32 strike_reaction_anim(const Wrestler *w, s32 fallback);
void strike_slide(Wrestler *w);
s32 angle_to_side(s32 angle);
s32 lying_anim_check(const Wrestler *w, s32 *angle);
void input_history_clear(s32 slot);
void input_press_kind(s32 slot, u8 *out);
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op);
s32 input_b(WrestlerCtx *ctx);
void apron_strike_start(WrestlerCtx *ctx);
void state_31_tko_check(WrestlerCtx *ctx);
void state_38_knocked_back(WrestlerCtx *ctx);
void state_50_block_hit(WrestlerCtx *ctx);
void wrestler_start_move(Wrestler *w, s32 from, s32 move);
void wrestler_set_generic_move(Wrestler *w, s32 move);
void stats_count(const Wrestler *w, s32 kind);
void wrestler_settle_pose(Wrestler *w);
void point_rule_deduct(Wrestler *w, s32 kind);
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind);
s32 wrestler_health_eff(const Wrestler *w);
void strike_land(Wrestler *w, Wrestler *target, u32 flags);
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how);
void state_28_weapon_ground_attack(WrestlerCtx *ctx);
void state_26_weapon_swing(WrestlerCtx *ctx);
void state_29_break_up(WrestlerCtx *ctx);
void state_AC_strike_raised_at_floor(WrestlerCtx *ctx);
s32 move_anim_id(const Wrestler *w, s32 part);
void wrestler_pair_set_state_move(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void wrestler_pair_set_state(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void pair_link_clear_others(Wrestler *w);
void damage_history_add(Wrestler *w, s32 damage, s32 mode);
s32 apply_damage(Wrestler *a, Wrestler *b, Wrestler *c);
void region_add(Wrestler *w, s32 region, f32 amount);
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad);
void hit_candidates(Wrestler *w, s32 kind, s32 *out);
void strike_keep_in_bounds(Wrestler *w);
s32 input_c_left_held(WrestlerCtx *ctx);

// ---- vp_strike_exchange.cpp ----
void state_5A_grapple_strikes_attacker(WrestlerCtx *ctx);
void state_5B_grapple_strikes_defender(WrestlerCtx *ctx);
void state_5C_ground_strikes_start_attacker(WrestlerCtx *ctx);
void state_5D_ground_strikes_start_defender(WrestlerCtx *ctx);
void state_5E_ground_strikes_approach_attacker(WrestlerCtx *ctx);
void state_5F_ground_strikes_approach_defender(WrestlerCtx *ctx);
void state_60_ground_strikes_attacker(WrestlerCtx *ctx);
void state_61_ground_strikes_defender(WrestlerCtx *ctx);
void ground_strikes_attacker_buttons(WrestlerCtx *ctx);
s32 ground_strikes_check_broken_up(WrestlerCtx *ctx);
s32 ground_strikes_defender_guard(WrestlerCtx *ctx);
s32 strikes_defender_guard_count(s32 slot);
void grapple_strikes_move_pick(WrestlerCtx *ctx);
s32 grapple_strikes_attacker_next_blow(WrestlerCtx *ctx);
s32 grapple_strikes_defender_block(WrestlerCtx *ctx);
void grapple_strikes_defender_reverse(WrestlerCtx *ctx);
s32 grapple_strikes_blows_left(s32 slot);

// ---- vp_strings.cpp ----
s32 music_select(s16 id);

// ---- vp_tag.cpp ----
void state_A9_run_to_side(WrestlerCtx *ctx);
void state_87_walk_to_climb(WrestlerCtx *ctx);
s32 walk_to_angle(WrestlerCtx *ctx, s32 angle);
s32 wrestler_slide_b(Wrestler *w, f32 scale);
s32 pair_slide_step(Wrestler *w, Wrestler *other);
s32 apron_partner_start(Wrestler *w);
s32 apron_side_ok(const Wrestler *w);
s32 tag_try_partner(WrestlerCtx *ctx);
void state_95_tag_received(WrestlerCtx *ctx);
void tag_in(Wrestler *w);
s32 tag_may_be_in_ring(Wrestler *w);
s32 may_stay_inside(Wrestler *w);
s32 input_tag(WrestlerCtx *ctx);
void wrestler_move_pos_to_pelvis(Wrestler *w);
void state_02_apron_corner_walk(WrestlerCtx *ctx);
void state_A7_run_in(WrestlerCtx *ctx);
void state_98_leave_after_fall(WrestlerCtx *ctx);
void state_A8_illegal_leave(WrestlerCtx *ctx);
void state_94_illegal_return(WrestlerCtx *ctx);
void pair_scripted_place(Wrestler *w, Wrestler *other, u16 dpad);
void state_97_apron_partner(WrestlerCtx *ctx);
s32 dist_between(Wrestler *a, Wrestler *b);
void tag_exchange(Wrestler *w, Wrestler *p, s32 corner);
void partner_in_move(Wrestler *w);

// ---- vp_uncategorized.cpp ----
void state_B2_test_pose(WrestlerCtx *ctx);
void state_A6_do_nothing(WrestlerCtx *ctx);
void nullsub_4();
void nullsub_5();
void nullsub_7();
void nullsub_8();
s32 func_800FBF90(void);

// ---- vp_walk.cpp ----
f32 wrestler_region_condition(Wrestler *w, s32 region);
s32 walk_anim_starting(const Wrestler *w);
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle);
s32 walk_anim_pick(Wrestler *w, Wrestler *opp, s32 angle);
s32 dpad_dir8(u16 buttons);
void state_AF_grapple_across_ropes(WrestlerCtx *ctx);
s32 anim_style_variant(const Wrestler *w);
f32 walk_speed(Wrestler *w, Vec3 *out, s32 mode);
s32 side_input_check(const Wrestler *w, u16 dpad);
u32 walk_step(WrestlerCtx *ctx, u16 buttons, s32 mode, f32 opp_distance);
void state_96_tag_out(WrestlerCtx *ctx);
s32 idle_anim_pick(Wrestler *w, Wrestler *opp, s32 kind);
s32 angle_to_corner(Wrestler *w, s32 dir);
void state_B0_place_40_grapple_defender(WrestlerCtx *ctx);
void state_AA_place_40_to_apron(WrestlerCtx *ctx);
void state_AB_apron_to_place_40(WrestlerCtx *ctx);

// ---- vp_wrestler.cpp ----
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag);
void wrestlers_update_all(s32 op);
void wrestler_tick(s32 slot);
void hit_flash(Wrestler *w, s32 op);
s32 spirit_update(Wrestler *w, s32 op);
void hits_taken_decay(Wrestler *w, s32 op);
void wrestler_joints_update();
void input_remap(s32 pad, u32 word);
void input_history_push(s32 slot);
void tag_rules_check(Wrestler *w);
void wrestler_update(s32 slot);
void wrestler_set_state_now(Wrestler *w, s32 state);
void wrestler_set_state_free_now(Wrestler *w, s32 state);
void wrestler_unpair(Wrestler *w);
void state_move_step(WrestlerCtx *ctx, s32 step_from, s32 kind, u32 flags);
void anim_end_location(Wrestler *w);
s32 pose_lying(const Wrestler *w);
s32 pose_lying_set_flags(Wrestler *w);
void wrestler_set_state(Wrestler *w, s32 state);
void wrestler_set_state_free(Wrestler *w, s32 state);
s32 match_play_stopped(void);
void run_in_fresh_clear(Wrestler *w);
void state_move_step_auto(WrestlerCtx *ctx);
void out_of_place_timer(Wrestler *w);
void finisher_mode_end(Wrestler *w, u32 mask);
s32 wrestler_points(s32 slot);
s32 is_special_alt_badge(s32 slot);
void wrestler_angle_dist_to(Wrestler *a, Wrestler *b, s32 *angle_out, f32 *dist_out);

// ---- not decompiled yet: declared as the decompiled code calls them ----
void ai_decide_engage_chance();  // N64 0x800FE418
void ai_mode_run(s32 mode);  // N64 none (table g_ai_modes at 0x80152E20)
void ai_try_running_attack(s32 kind);  // N64 0x800FE854
s32 sfx_reverb_set(s32 handle, s32 vol);  // N64 0x80024180
void audio_voices_stop(s32 mask, s32 value);  // N64 0x80023D5C
u32 cur_frame_sp(u32 frame);  // N64
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz);  // N64 0x80030F80
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);  // N64 0x80031690
void ram_mtx_load(u32 addr, f32 *m);  // N64
void ram_mtx_store(u32 addr, const f32 *m);  // N64
f32 sqrtf_n64(f32 x);  // N64 0x80030A80
u32 virt_to_phys(u32 addr);  // N64 0x80030A20
typedef void (*StateHandler)(WrestlerCtx *); StateHandler state_handler(s32 state);  // N64 0x80152130
Wrestler *wrestler_ptr(u32 n64_addr);  // N64 host

}  // namespace vpw2
