// Every decompiled function, by file, with the original's names (see _re_docs/symbols/vpw2/).
// Written by tools/decomp/port_integrate.py: one heading per file, then what the ported code calls
// that is not ported yet.
#pragma once
#include "vp_host.h"

namespace vpw2 {

// ---- vp_aerial.cpp ----
void dive_aim(Wrestler *w, Wrestler *o);
s32 special_move_kind(Wrestler *w, Wrestler *o, s32 kind);
void dive_land_hit(Wrestler *w, Wrestler *d);
void state_0A_turnbuckle_perch(WrestlerCtx *ctx);
void state_82_dive(WrestlerCtx *ctx);
void aerial_step(Wrestler *w, Wrestler *o, s32 aim);
s32 dive_counter(Wrestler *d, Wrestler *w);
void state_7B_rope_taunt(WrestlerCtx *ctx);
void state_7C_apron_move(WrestlerCtx *ctx);
void state_7E_apron_dive(WrestlerCtx *ctx);

// ---- vp_ai.cpp ----
void ai_decide_engage_chance();
void ai_try_grapple(s32 kind);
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
void ai_decide_apron_vs_apron();
void ai_think();
s32 ai_decide_tag();
s32 ai_tag_partner_check();
s32 ai_tag_help_check();
s32 ai_tag_reach_check();
s32 ai_tag_reach();
s32 ai_press_focus_switch();
s32 ai_tag_extra();
s32 ai_tag_position(u16 loc, s32 quad, s32 zone);
s32 ai_decide_floor_timeout();
s32 ai_trait_flag2();
s32 ai_decide_apron_jump();
void ai_decide_close();
void ai_decide_opponent_focused();
void ai_decide_in_ring_main();
s32 ai_decide_ropes();
void ai_decide_wait_or_engage();
s32 ai_decide_vs_down();
s32 ai_decide_floor_b();
s32 ai_side_target(s32 *out);
s32 ai_decide_vs_down_b();
void ai_decide_special();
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
void ai_style_lookup(s32 slot);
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
u16 ai_pick_grapple_move(s32 flags, s32 kind, s32 *out_index);
void ai_mode_12_strike_follow();
s32 ai_evade_direction();
void ai_mode_18_partner_decide();
s32 ai_partner_mode(s32 kind);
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
s32 ai_runner_target(s32 dir);
void ai_mode_77_vs_carried();
f32 ai_struggle_rate(u32 b);
void ai_mode_96_circle_then_block();
s32 ai_run_time(s32 walk_frames);
void ai_mode_102_walk_to();
void ai_stick_taunt();
s32 ai_tag_side_check();
s32 angle_dir8_back(s32 angle);
s32 angle_dir8(s32 angle);
s32 apron_walk_dpad(s32 slot);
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
void ai_style_class(s32 slot);
s32 ai_situation(const Wrestler *w, const Wrestler *self, s32 prev);
void ai_set_mode(s32 mode);
s32 ai_faced_by(const Wrestler *a, const Wrestler *b);
void ai_mode_1_engage();
void ai_mode_3_run_in_and_counter();
void ai_mode_4_line_up_and_run_in();
void ai_mode_7_hold_r();
void ai_mode_13_evade();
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
void ai_mode_54_run_at();
void ai_mode_55_back_off();
void ai_mode_57_block_dive();
void ai_mode_59_apron_wait_taunt();
void ai_mode_61_grapple_move();
void ai_mode_64_get_up();
void ai_mode_70_walk_zone();
void ai_mode_71_apron_walk();
void ai_mode_72_go_outside();
s32 ai_go_outside_steps();
void ai_mode_73_walk_to_edge_and_dive();
void ai_mode_75_run_to_corner_and_climb();
void ai_mode_78_run();
void ai_mode_79_kick_catch();
void ai_mode_80_leg_caught();
void ai_mode_82_walk_to_centre();
void ai_mode_92_approach_downed_opponent_and_act();
void ai_mode_100_vs_lying();
void ai_mode_101_run_to();
void ai_mode_106_vs_runner_reply();
void ai_mode_107_approach_downed_opponent_by_angle();
void ai_mode_112_go_to_area();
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

// ---- vp_anim.cpp ----
void wrestlers_ground_contact();
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode);
s32 head_look_update(s32 slot, u32 lean);
void wrestler_anim_invalidate(Wrestler *w);

// ---- vp_bounds.cpp ----
s32 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale);
f32 lying_body_dist(Body *b, const Vec3 *point);
s32 wrestler_slide(Wrestler *w, f32 scale);
s32 wrestler_move_step(Wrestler *w, f32 scale, u16 mask, s32 exclude, s32 mode);
u32 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, Vec3 *pts3, Vec3 *pt, u16 mask, u32 joints, s32 apply);
void wrestler_translate(Wrestler *w, const Vec3 *d);

// ---- vp_camera.cpp ----
void camera_floor_snap(u32 node, u32 place);
void camera_set(u32 src);
void camera_update(s32 hold);
void camera_target();
s32 fade_in_step(s32 r, s32 g, s32 b);
s32 fade_out_step(s32 r, s32 g, s32 b);
s32 camera_state_class(s32 slot);

// ---- vp_camera_frame.cpp ----
void camera_frame_all(s16 word, u16 *slots);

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

// ---- vp_down.cpp ----
void state_34_down(WrestlerCtx *ctx);
void state_35_dazed(WrestlerCtx *ctx);
void state_6C_hit_while_down(WrestlerCtx *ctx);
void state_99_spin_dazed(WrestlerCtx *ctx);
void state_9A_spun(WrestlerCtx *ctx);
s32 cover_side_pick(const Wrestler *rec, s32 angle);
s32 down_count_allowed(const Wrestler *w);
void ground_grapple_start(WrestlerCtx *ctx);
void state_3E_pair_receiver(WrestlerCtx *ctx);
void state_42_corner_reversal(WrestlerCtx *ctx);
void state_37_held_upside_down(WrestlerCtx *ctx);
void state_39_cover_approach(WrestlerCtx *ctx);
void state_3A_flipped(WrestlerCtx *ctx);
void state_45_cover_from_standing(WrestlerCtx *ctx);
void state_46_pin_start(WrestlerCtx *ctx);
void state_47_pin_attacker(WrestlerCtx *ctx);
void state_48_pin_defender(WrestlerCtx *ctx);
void state_79_over_ropes(WrestlerCtx *ctx);
void state_25_getup_attack(WrestlerCtx *ctx);
u16 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, Vec3 *pts3, u32 joints);
s32 ground_approach_plan(WrestlerCtx *ctx, const Vec3 *target, s32 advance);
s32 mash_count(Wrestler *w, u16 pressed, s32 op);
s32 recover_tick(Wrestler *w, u16 pressed);
s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay);
void state_3B_pickup_attacker(WrestlerCtx *ctx);
void state_3C_pickup_defender(WrestlerCtx *ctx);
void state_49_ground_grapple_approach(WrestlerCtx *ctx);
void state_4A_ground_grappled(WrestlerCtx *ctx);
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed);
s32 down_count_others(const Wrestler *w);
void state_52_get_up(WrestlerCtx *ctx);
void get_up_finish(WrestlerCtx *ctx);
s32 get_up_anim(const Wrestler *w);
void state_74_grapple_evade(WrestlerCtx *ctx);
void state_3D_pull_down(WrestlerCtx *ctx);
void state_3F_place_up(WrestlerCtx *ctx);
void state_41_corner_hang_flip(WrestlerCtx *ctx);
void state_43_yank_down(WrestlerCtx *ctx);
void state_2F_bleeding(WrestlerCtx *ctx, f32 scale);
void state_51(WrestlerCtx *ctx);

// ---- vp_frame.cpp ----
void stats_clear(s32 slot);
s32 move_metrics_measure(s32 slot);
void damage_history_init(Wrestler *w);
void damage_history_tick();
void referee_count_tick();
s32 match_clock_tick();
s32 match_end(u32 cause);
s32 tag_partner_takes_over(s32 slot);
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
void match_flags_clear(s32 *p, s32 a, s32 b);
void match_tick();
void run_in_check();
s32 match_hud_hidden();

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
void state_88_rear_lift(WrestlerCtx *ctx);
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist);
void whip_place_runner(Wrestler *w, Wrestler *o);
void state_11_apron_lockup_c_down(WrestlerCtx *ctx);
void state_12_apron_lockup_pushed(WrestlerCtx *ctx);
s32 whip_ctx_steer(const Wrestler *w, const Wrestler *o, u32 at);
u16 whip_ctx_targets(const Wrestler *w, const Wrestler *o);
s32 whip_ctx_dpad(const Wrestler *w, const Wrestler *o, u16 dpad);
s32 whip_push_check(Wrestler *w, Wrestler *o);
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
void grapple_anim_defender(Wrestler *w, Wrestler *other);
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
u16 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints);
u16 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
u16 keep_in_bounds_masked(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints);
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
u16 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask);
void state_8F_floor_grapple_attacker(WrestlerCtx *ctx);
void state_90_pulled_from_above(WrestlerCtx *ctx);
void state_9F_floor_to_apron_grappled(WrestlerCtx *ctx);
s32 floor_grapple_slide(WrestlerCtx *ctx);
void move_texture_stamp(Wrestler *w, Wrestler *other);

// ---- vp_hold.cpp ----
void state_4B_hold(WrestlerCtx *ctx);
void state_4C_held(WrestlerCtx *ctx);
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons);

// ---- vp_hud.cpp ----
void hud_text(u32 node, u32 sprite, const HudTextStyle *st);
void hud_count_hide();
void hud_count_show(s16 count);
void hud_countout_show();
void hud_countout_number(s16 n);
void hud_result_message(u32 cause);
s32 wrestler_byte_363(s32 slot);
u16 wrestlers_status_bits();
s32 hud_health_value(s32 slot);
s32 hud_spirit_value(s32 slot, u32 value, u32 timer);
void hud_clock_draw(s16 seconds, s16 minutes);

// ---- vp_hud_bars.cpp ----
void hud_draw_bars();
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step);
void hud_message_tick();
s32 hud_panel_3(const u32 *nodes, f32 x, s32 step, s32 count);

// ---- vp_hud_draw.cpp ----
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y);
void hud_text_dl(u32 *dl, u32 item);
void hud_font_height(u32 sprite, u32 out);
void hud_sprite_alloc(u32 sprite, u16 mode);
void hud_quad_reset(u32 sprite, u32 rec);

// ---- vp_hud_layout.cpp ----
void hud_panels_hide();
void hud_draw_panels();

// ---- vp_hud_panels.cpp ----
void hud_draw_all(s32 skip);
void hud_free_nodes();
void hud_portrait_load(u8 slot);
void hud_slots_layout();
void hud_panels_draw(s32 unused);

// ---- vp_ladder.cpp ----
void objects_wrestler_contact();

// ---- vp_main_objects_draw.cpp ----
void weapon_models_free();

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

// ---- vp_model.cpp ----
void slot_load_b(s32 slot, u32 data);

// ---- vp_new.cpp ----
void state_1D_anim_frame_event_a(WrestlerCtx *ctx);
void state_32(WrestlerCtx *ctx);
void state_75_hit_holding_weapon(WrestlerCtx *ctx);
void state_B1(WrestlerCtx *ctx);
void state_5A_grapple_strikes_attacker(WrestlerCtx *ctx);
void state_5B_grapple_strikes_defender(WrestlerCtx *ctx);
void state_5C_ground_strikes_start_attacker(WrestlerCtx *ctx);
void state_5D_ground_strikes_start_defender(WrestlerCtx *ctx);
void state_5E_ground_strikes_approach_attacker(WrestlerCtx *ctx);
void state_5F_ground_strikes_approach_defender(WrestlerCtx *ctx);
void state_60_ground_strikes_attacker(WrestlerCtx *ctx);
void state_61_ground_strikes_defender(WrestlerCtx *ctx);
void ai_mode_22_walk_and_pick_up();
void ai_mode_23_pick_up();
void ai_mode_25_strike_downed();
void ai_mode_26_grapple();
void ai_mode_30_grapple_strikes();
void ai_mode_31_grapple_strikes_defend();
void ai_mode_43_leave_ring_through_ropes();
void ai_mode_48();
void ai_mode_49();
void ai_mode_50();
void ai_mode_53();
void ai_mode_56();
void ai_mode_62();
void ai_mode_65();
void ai_mode_66();
void ai_mode_67();
void ai_mode_81();
void ai_mode_83_c_left_at_downed();
void ai_mode_87_c_left_or_strike_at_downed();
void ai_mode_97_hit_candidates();
void ai_mode_99();
void ai_mode_103();
void ai_mode_104();
void ai_mode_105();
void ai_mode_111();
void ai_mode_116_ground_strikes();
void ai_mode_117_ground_strikes_defend();
void ai_mode_124_lockup_l_or_c_up();
void ai_mode_126();
void ai_mode_128();
void ai_mode_132();
void ai_mode_133();
void ai_mode_134();
void state_89_lift_object(WrestlerCtx *ctx);
void state_78(WrestlerCtx *ctx);
void state_2D(WrestlerCtx *ctx);
void state_56(WrestlerCtx *ctx);
void state_57(WrestlerCtx *ctx);
void state_A4(WrestlerCtx *ctx);
void state_A5(WrestlerCtx *ctx);
void state_B0(WrestlerCtx *ctx);
void state_96_cage_yank(WrestlerCtx *ctx);
void state_80(WrestlerCtx *ctx);
void state_A6(WrestlerCtx *ctx);
void state_AA(WrestlerCtx *ctx);
void state_AB(WrestlerCtx *ctx);
void state_93(WrestlerCtx *ctx);

// ---- vp_object.cpp ----
void object_pose_in_place();
s32 object_free_slot();
f32 weapon_tip_point(Wrestler *w, Vec3 *out);

// ---- vp_pause.cpp ----
s32 pause_menu_draw(u32 *dl, s16 opening);
void pause_menu();
void pause_menu_free();
s16 pause_menu_update(s32 player);

// ---- vp_replay_rec.cpp ----
void replay_record();

// ---- vp_results.cpp ----
void results_screen_build();
void results_page_text(u32 *dl);
s32 results_page_draw();

// ---- vp_rng.cpp ----
s32 rand_pool_next();
s32 rng_match();
s32 chance_check(s32 n);

// ---- vp_run.cpp ----
void state_33_settle(WrestlerCtx *ctx);
void state_A0_leapfrog(WrestlerCtx *ctx);
void state_A1_run_dodge(WrestlerCtx *ctx);
void state_18_corner_slump(WrestlerCtx *ctx);
void state_19_run_stop_turn(WrestlerCtx *ctx);
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing);
void state_03_run(WrestlerCtx *ctx);
void state_04_run_rebound(WrestlerCtx *ctx);
void state_05_run_collide_hit(WrestlerCtx *ctx);
void state_06_run_r_move(WrestlerCtx *ctx);
s32 run_start(WrestlerCtx *ctx, s32 *dir);
s32 run_inputs(WrestlerCtx *ctx, f32 opp_distance);
s32 whip_run_inputs(Wrestler *w, Wrestler *opp, u16 pressed);
s32 run_attack_input(WrestlerCtx *ctx);
s32 run_step(WrestlerCtx *ctx, s32 mode);
s32 run_collide(Wrestler *w, s32 mode, u16 held);
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held);
s32 corner_run_step(WrestlerCtx *ctx);
s32 run_corner_stop(Wrestler *w, s32 mode);
void state_0E_shoved(WrestlerCtx *ctx);
void state_9B_roll(WrestlerCtx *ctx);
void state_9C_climb(WrestlerCtx *ctx);
void state_A2_running_grapple_attacker(WrestlerCtx *ctx);
void state_A3_running_grapple_defender(WrestlerCtx *ctx);
s32 wrestler_translate_pushed(Wrestler *w, const Vec3 *d, s32 exclude);
u16 wrestler_translate_bounded(Wrestler *w, u32 joints, const Vec3 *d);
s32 dpad_to_side(u16 buttons);
s32 dpad_diagonal_quadrant(u16 buttons);
s32 climb_check(Wrestler *w, Wrestler *o);
void settle_zone(Wrestler *w);
void state_15_run_into_corner(WrestlerCtx *ctx);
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
void illegal_man_check(Wrestler *w);
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o);
s32 input_apron_moves(WrestlerCtx *ctx, u16 dpad);
s32 may_act_b(const Wrestler *w, u16 dpad);
s32 input_weapon_grab_zone(WrestlerCtx *ctx, u16 dpad_hi);
s32 input_climb_turnbuckle(WrestlerCtx *ctx, u16 dpad);
s32 input_a(WrestlerCtx *ctx);
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held);
s32 input_r(WrestlerCtx *ctx);
s32 input_l(WrestlerCtx *ctx);
s32 input_stick(WrestlerCtx *ctx);
s32 corner_free(const Wrestler *w);
void state_1C_corner_taunt(WrestlerCtx *ctx);
void state_77_climb_onto(WrestlerCtx *ctx);
s32 input_leapfrog(WrestlerCtx *ctx);
void state_00_pre_bell(WrestlerCtx *ctx);
void taunt_hold_opponent(WrestlerCtx *ctx);

// ---- vp_strike.cpp ----
void state_36_off_balance(WrestlerCtx *ctx);
void state_4F_block(WrestlerCtx *ctx);
void wrestler_set_step(Wrestler *w, s32 step);
s32 running_ground_attack_check(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode);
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
s32 dazed_turn_target(const Wrestler *w, s32 *angle);
void input_history_clear(s32 slot);
void input_press_kind(s32 slot, u8 *out);
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op);
s32 input_cup_opponent(WrestlerCtx *ctx);
void strike_across_ropes(WrestlerCtx *ctx);
void state_31_tko_check(WrestlerCtx *ctx);
void state_38_knocked_back(WrestlerCtx *ctx);
void state_50_block_hit(WrestlerCtx *ctx);
void wrestler_start_move(Wrestler *w, s32 from, s32 move);
void wrestler_set_generic_move(Wrestler *w, s32 move);
void stats_count(const Wrestler *w, s32 kind);
void wrestler_settle_pose(Wrestler *w);
void apply_damage(Wrestler *w, s32 kind);
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind);
s32 wrestler_health_eff(const Wrestler *w);
void strike_land(Wrestler *w, Wrestler *target, u32 flags);
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how);
void state_28_weapon_ground_attack(WrestlerCtx *ctx);
void state_26_weapon_swing(WrestlerCtx *ctx);
void state_29_break_up(WrestlerCtx *ctx);
void state_AC_strike_raised_at_floor(WrestlerCtx *ctx);
s32 anim_style(const Wrestler *w, s32 variant);

// ---- vp_tag.cpp ----
void state_A9_run_to_side(WrestlerCtx *ctx);
void state_87_walk_to_climb(WrestlerCtx *ctx);
s32 walk_to_angle(WrestlerCtx *ctx, s32 angle);
s32 wrestler_slide_b(Wrestler *w, f32 scale);
s32 pair_slide_step(Wrestler *w, Wrestler *other);
s32 illegal_man_leave(Wrestler *w);
s32 apron_side_ok(const Wrestler *w);
s32 tag_try_partner(WrestlerCtx *ctx);
void state_95_tag_received(WrestlerCtx *ctx);
void tag_in(Wrestler *w);
s32 idle_check(Wrestler *w);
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

// ---- vp_uncategorized.cpp ----
void state_B2_test_pose(WrestlerCtx *ctx);

// ---- vp_unsorted.cpp ----
s32 func_800E7374(u32 *dl, s16 draw);
void func_800E8948(s16 slot, s16 id);
s32 func_800E8A08();
void func_800E97CC();
s32 func_800EA7F4(const u32 *nodes, s32 step);
void func_800EAA28(s32 count);
void nullsub_4();
void nullsub_5();
void nullsub_6(s32 slot, s32 opponent);
void func_800EF3BC();
void func_800EF698(s16 kind, s16 value);
void func_800EF834();
void func_800EF898();
void func_800EF8FC();
void func_800EF91C();
void func_800EF93C(s16 n);
void func_800EFA0C(s16 n);
void func_800EFADC(s16 n);
void func_800EFBAC();
void func_800EFBD4(s16 kind);
void func_800F0054(s32 paused);
s32 func_800F04B0(s16 id);
s32 func_800F051C();
void nullsub_7();
void nullsub_8();
void func_800F8F88(Wrestler *w, s32 state);
void func_800F9090(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void func_800F90F0(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void func_800F9138(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void func_800F9260(Wrestler *w);
void func_800F9320(Wrestler *a, Wrestler *b, s32 *angle_out, f32 *dist_out);
void func_800F9538(Wrestler *w, const Vec3 *to, s32 frames);
void func_800F96D0(Wrestler *w, const Vec3 *from, void *out, u16 mask);
void func_800F98C4(Wrestler *w, void *out);
s32 func_800F9CA4(Wrestler *w, u16 dpad);
void func_800F9E7C(Wrestler *w);
s32 func_800FA04C(Wrestler *w, u16 pressed);
s32 func_800FB76C(Wrestler *w);
s32 func_800FB8A8(void);
s32 func_800FB940(const Wrestler *w, const Wrestler *o, s32 move);
void func_800FBEF8(Wrestler *w);
s32 func_800FBF90(void);
void func_800FD3DC();
void func_800FDB50();
s32 func_800FE1DC();
void func_8010057C();
void func_80100BD0();
void func_80101334();
void func_80101CAC();
void func_8010232C();
void func_80102970();
void func_80102DCC();
void func_801040D0();
void func_8010619C();
void func_80106284();
void func_8010638C();
s32 func_80107CC4();
void func_80109084();
s32 func_80109B08(s32 slot);
s32 func_80109CF0(s32 slot);
void func_8010C78C(WrestlerCtx *ctx);
s32 func_8010C808(WrestlerCtx *ctx);
s32 func_8010C8D8(WrestlerCtx *ctx);
s32 func_8010CA04(WrestlerCtx *ctx);
s32 func_8010CCC0(WrestlerCtx *ctx);
void func_8010CE50(WrestlerCtx *ctx);
s32 func_8010CF88(s32 slot);
s32 func_8010CFD0(s32 slot);
void func_8010D404(s32 mode);
void func_8010D460(s32 mode);
void func_8010D4B8(u32 table);
void func_8010D590(u32 table);
f32 func_8010DB94(s32 side, const Vec3 *p);
void func_8010DDB8();
s32 func_80111E88();
void func_80113A58(s32 *out);
s32 func_80113B5C();
s32 func_80113CA0();
void func_80114A44(s32 n);
s32 func_8011E6DC();
s32 func_8011E7E4();
s32 func_8012396C(WrestlerCtx *ctx, s32 angle);
void func_801255E0(Wrestler *w, s32 damage, s32 mode);
s32 func_80125630(const Wrestler *w, s32 *hits, s32 *ratio);
s32 func_801256C4(Wrestler *a, Wrestler *b, Wrestler *c);
s32 func_80125B08(Wrestler *w, Wrestler *other, s32 op);
u8 func_80128660();
s32 func_801286C0(s32 slot);
void func_80128A8C();
s32 func_80128AD8();
void nullsub_9();
void func_8012C36C();
void func_8012C75C(s32 *winners, s32 *losers);
void func_8012C9AC(s32 *bins);
s32 func_8012CB50(s32 *bins, s32 from_top);
void func_8012CC2C(u32 *code);
s32 func_8012D024(Wrestler *w, s32 code);
s32 func_8012D118(Wrestler *w, s32 *out, u32 mask);
s32 func_8012D3B4(const s32 *list, s32 *out, u32 mask);
s32 func_8012E9C0(WrestlerCtx *ctx, s32 d);
void func_8013067C(Wrestler *w, s32 region, f32 amount);
s32 func_80130D00(s32 slot);
s32 func_80130D34(s32 slot);
void func_8013100C(Wrestler *w);
s32 func_80133834(Wrestler *w, u16 dpad);
s32 func_80133A34(const Wrestler *w);
void func_80134850(Wrestler *w, s32 kind, s32 *out);
void func_80134AA0(Wrestler *w, s32 a, u32 bits);
void func_80135E90(Wrestler *w);
s32 func_80139380(WrestlerCtx *ctx);
s32 func_8013949C(WrestlerCtx *ctx);
void func_8013A198(Wrestler *att, Wrestler *def);
s32 func_8013E200(Wrestler *w, const Vec3 *p, s32 kind);
s32 func_8013E490(Wrestler *w, u16 mask, s32 exclude, f32 scale);
void func_8013E660(WrestlerCtx *ctx);
u16 func_8013EB78(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
s32 func_8013F5B0(const Vec3 *from, const Vec3 *to);
s32 func_8013F5E4(s32 *angle, s32 target, s32 step);
s32 func_8013F67C(s32 a, s32 b);
void func_8013F73C(f32 x, f32 z, f32 *len, s32 *angle);
void func_8013F830(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out);
f32 func_8013F880(const Vec3 *from, const Vec3 *to, void *out);
s32 func_8013F930(const Vec3 *from, const Vec3 *to);
f32 func_8013F9B4(const Vec3 *from, const Vec3 *to, void *out);
f32 func_8013FA64(const Vec3 *from, const Vec3 *to, void *out);
s32 func_8013FB14(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out);
s32 func_8013FBE8(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out);
u32 func_8013FCBC(Wrestler *a, Wrestler *b);
void func_801400F8(Wrestler *w, Body *out, s32 a2);
void func_80140CF8(Wrestler *w, s32 anim, s32 mode);
void func_8014158C(Wrestler *w);
s32 func_80141C90(Wrestler *w, Wrestler *opp, s32 kind);
void func_80141E2C();
s32 func_80142BCC();
void func_80142C74(Wrestler *w, const Vec3 *d);
s32 func_80142F20(Wrestler *w, s32 dir);
s32 func_801476EC(Wrestler *w, Wrestler *o);
void func_801487D8(Wrestler *w);
s32 func_80148DB8(Wrestler *a, Wrestler *b);
void func_80148E00(Wrestler *w, Wrestler *p, s32 corner);
void func_8014967C(Wrestler *w);
void func_8014D03C(s32 slot, u32 data, u32 attrs);
s32 func_8014DF78(WrestlerCtx *ctx, u32 dpad, s32 mode);
s32 func_8014E198(WrestlerCtx *ctx, u32 dpad);
s32 func_8014E4A0(WrestlerCtx *ctx);
s32 func_8014E570(WrestlerCtx *ctx, u32 mask);
s32 func_8014E784(WrestlerCtx *ctx, u32 mask);
s32 func_8014E81C(WrestlerCtx *ctx, u32 mask);
s32 func_8014F6C8(WrestlerCtx *ctx);
void func_8014F8E4(Wrestler *w, u32 mask);
void func_80150580();
s32 func_801505D8(Wrestler *w, s32 flags);
void func_801509CC(Wrestler *w);
void func_80150C28(u32 rec);
s32 func_80150F8C(WrestlerCtx *ctx, u32 mask);

// ---- vp_walk.cpp ----
f32 wrestler_region_condition(Wrestler *w, s32 region);
s32 walk_anim_step(const Wrestler *w);
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle);
s32 anim_pick_hurt(Wrestler *w, Wrestler *opp, s32 angle);
s32 dpad_dir8(u16 buttons);
void state_AF_cage_yank(WrestlerCtx *ctx);
s32 anim_style_variant(const Wrestler *w);
f32 walk_speed(Wrestler *w, Vec3 *out, s32 mode);
s32 side_input_check(const Wrestler *w, u16 dpad);
u32 walk_step(WrestlerCtx *ctx, u16 buttons, s32 mode, f32 a3);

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
s32 pose_is_lying(Wrestler *w);
void wrestler_set_state(Wrestler *w, s32 state);

// ---- not ported yet: declared as the ported code calls them ----
f32 absf_b(f32 x);  // N64 0x80004494
void ai_mode_run(s32 mode);  // N64 none (table g_ai_modes at 0x80152E20)
void anim_load(s32 slot, s32 anim, s32 frame);  // N64 0x800123FC
void anim_player_set(u8 *p, s16 anim);  // N64 0x8001178C
u32 anim_slot_event(s16 slot);  // N64 0x8001170C
void anim_system_init();  // N64 0x800118F4
s32 audio_sfx_start(s32 handle, s32 vol);  // N64 0x80024180
void audio_voices_set(s32 mask, s32 value);  // N64 0x80023D5C
void barrier_update();  // N64 0x800205CC
unsigned long long bits_read(u32 data, s32 n, s32 go);  // N64 0x80004F64
s32 camera_distance_lod(f32 x, f32 z);  // N64 0x80014C70
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);  // N64 0x8000DF88
f32 cosf_n64(f32 x);  // N64 0x80030E30
void dl_alloc(u32 part, s16 verts, s16 tris, s16 cmds);  // N64 0x8000BEB8
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h, s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);  // N64 0x8000F22C
void draw_call(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);  // N64 0x8000E3AC
void draw_list_add_unique(u32 node);  // N64 0x8000186C
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha);  // N64 0x8000FCC8
void file_lookup(u32 *out, u16 id);  // N64 0x80003DC4
u32 *file_read(u32 *info, u16 id, u32 dest);  // N64 0x80003E88
void file_read_cached(u32 dst, s16 file, s16 palette);  // N64 0x8000F7C0
void func_80003BD4(s8 vol);  // N64 0x80003BD4
f32 func_80004228(f32 x, f32 z);  // N64 0x80004228
void func_800049E8(s32 mode);  // N64 0x800049E8
void func_80009278(u32 text);  // N64 0x80009278
void func_800097F4();  // N64 0x800097F4
u32 func_80009A7C(s16 ch, s16 id);  // N64 0x80009A7C
s32 func_80009F44(s16 ch);  // N64 0x80009F44
u32 func_800118C0(s32 anim);  // N64 0x800118C0
void func_80011CFC(s16 slot, s16 anim, s16 frame, Vec3 *pos, s32 a4, s32 a5);  // N64 0x80011CFC
s16 func_800140CC(s16 slot);  // N64 0x800140CC
void func_800140FC(s16 slot);  // N64 0x800140FC
void func_80014594(s16 slot);  // N64 0x80014594
void func_80014658(s16 slot, s16 tex_class);  // N64 0x80014658
void func_80014A40(s32 slot, f32 a1, f32 a2);  // N64 0x80014A40
void func_8001504C(s32 slot);  // N64 0x8001504C
s32 func_80015A78(s16 slot, s16 roster, s32 costume);  // N64 0x80015A78
void func_8001600C(s32 a0);  // N64 0x8001600C
void func_8001606C(s16 slot, s16 id);  // N64 0x8001606C
void func_800164FC(s32 track, s32 fade, s32 level);  // N64 0x800164FC
void func_80016B54();  // N64 0x80016B54
void func_80016C2C();  // N64 0x80016C2C
void func_80016C88(s16 id);  // N64 0x80016C88
void func_80016DC4();  // N64 0x80016DC4
void func_80016FCC();  // N64 0x80016FCC
void func_800182F0();  // N64 0x800182F0
void func_8001D2F0(f32 a0);  // N64 0x8001D2F0
s16 func_8001E6FC();  // N64 0x8001E6FC
void func_800218AC();  // N64 0x800218AC
void func_800FE418();  // N64 0x800FE418
void func_800FE854(s32 kind);  // N64 0x800FE854
void gfx_flag_clear(u32 a, u32 b);  // N64 0x800032E0
void gfx_sync(u32 frame);  // N64 0x800032EC
void gfx_sync_end();  // N64 0x80003374
void gfx_sync_reset();  // N64 0x80003390
void gfx_thread_init(s32 a0);  // N64 0x800014D0
void glare_update();  // N64 0x8001E93C
u32 heap_alloc(u32 size);  // N64 0x80000898
void heap_free(u32 p);  // N64 0x80000A00
void hud_box_build(u32 node, u32 glyph, f32 x, f32 y);  // N64 0x8000F8D0
void hud_free_all();  // N64 0x80011AA8
void hud_init();  // N64 0x8002122C
void hud_tint_text(u32 tlut, u8 channel);  // N64 0x8001084C
void light_set(u32 nodes, u32 dir, s32 a2, s32 a3);  // N64 0x80001DA4
void lights_init();  // N64 0x8000E5FC
void models_init(s32 slot, s32 name, s32 bank);  // N64 0x80014730
void models_reset();  // N64 0x80018158
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz);  // N64 0x80030F80
void mtx_mul(const f32 *a, const f32 *b, f32 *out);  // N64 0x80002108
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);  // N64 0x80031690
void mtx_rotate_y(u32 m, f32 deg);  // N64 0x80010CE4
void mtx_set_translation(u32 m, f32 x, f32 y, f32 z);  // N64 0x80010CD4
s16 music_track_current();  // N64 0x80003C20
void node_attach_display(u32 node, s32 layer);  // N64 0x800018D4
void node_free_buffers(u32 node);  // N64 0x8000FE60
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z);  // N64 0x80001800
void node_tree_update(u32 node);  // N64 0x80002568
void nullsub_1(s32 a0);  // N64 0x80003C98
void object_model_update(s32 obj, s32 holder, s32 type, ObjectPose *io);  // N64 0x80021D94
void objects_draw();  // N64 0x80022754
void pads_read(s32 a0);  // N64 0x80004628
void ptr_pair_free(u32 pair);  // N64 0x8000FF9C
void ring_build(s32 count, s32 arena);  // N64 0x8001CAD0
void ring_free();  // N64 0x8001D408
void ring_rope_push(s32 kind, s32 side, f32 along);  // N64 0x8001F6AC
u32 rng_main();  // N64 0x80032050
void rope_side_free();  // N64 0x800204FC
void ropes_build();  // N64 0x8001FFCC
void ropes_tick();  // N64 0x80020104
void rumble_reset(s32 mode);  // N64 0x80004BB4
void scene_nodes_select(s32 a0);  // N64 0x80002700
void scene_setup(s32 a0);  // N64 0x80017EF4
s32 sfx_play(s32 id);  // N64 0x80015DC0 (main segment); host_sfx where the voice it returns is not used
void shadows_update();  // N64 0x800025D8
f32 sinf_n64(f32 x);  // N64 0x80032080
void sprite_free(u32 sprite);  // N64 0x8000FEB0
void sprite_init(u32 sprite);  // N64 0x8000C0D8
f32 sqrtf_n64(f32 x);  // N64 0x80030A80
void tex_pal_load(s32 which);  // N64 0x800096E0
u32 text_create(u32 str, u32 flags);  // N64 0x80008EBC
void texture_load(u32 sprite, s16 tex, s16 pal);  // N64 0x8000C4F0
void tlut_greyscale(u32 tlut, u16 count);  // N64 0x8000C294
void vec3_set(u32 out, f32 x, f32 y, f32 z);  // N64 0x8000E5B0
u32 virt_to_phys(u32 addr);  // N64 0x80030A20
void voices_reset();  // N64 0x800171DC
void voices_stop();  // N64 0x80017244
void voices_update(s32 paused);  // N64 0x800172BC
typedef void (*StateHandler)(WrestlerCtx *); StateHandler state_handler(s32 state);  // N64 0x80152130
void vtx_set_xy(u32 vtx, s16 x, s16 y, u16 s, u16 t, u8 r, u8 g, u8 b, u8 a);  // N64 0x80010778
void wrestler_data_unpack(u32 rec, u32 data);  // N64 0x800051CC
void wrestler_model_free(s32 slot);  // N64 0x80014AAC
void wrestler_model_visible(s16 slot, s16 visible);  // N64 0x800159A8
void wrestler_models_draw();  // N64 0x80015B60
Wrestler *wrestler_ptr(u32 n64_addr);  // N64 host

}  // namespace vpw2
