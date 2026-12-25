// Every decompiled function, by file, with the original's names (see games/revenge/symbols/).
// Written by tools/decomp/decomp_integrate.py --game revenge: one heading per file, then what the decompiled
// code calls that is not decompiled yet. Empty until the first batch.
#pragma once
#include "rv_host.h"
#include "rv_libultra.h"

namespace revenge {

// ---- helpers with no N64 address of their own, shared between files ----
u32 text_pixel_colour(s32 px);  // defined in rv_main_object_fx.cpp
Wrestler *wrestler_from_ptr(u32 ptr);  // defined in rv_grapple.cpp
u32 hud_popup_f32_to_u32(f32 v);   // rv_hud_draw.cpp
void layout_node_hide(u32 word);    // rv_hud_panels.cpp
void layout_node_show(u32 word);    // rv_hud_panels.cpp
// mtx_mul_point (0x8001B3EC) on a host matrix, and the same on a matrix in RDRAM (node + 92 / + 156: copied
// out, then the host form). Both in rv_model.cpp.
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

// ---- rv_aerial.cpp ----
s32 dive_aim(Wrestler *w, Wrestler *o);
s32 dive_counter(Wrestler *d, Wrestler *w);
void dive_land_hit(Wrestler *w, Wrestler *d);
void state_6B_turnbuckle_dive_moves256_and257();
void state_6B_turnbuckle_dive_moves256_and257_body();
void state_0A_turnbuckle_perch();
s16 dive_move_standard(Wrestler *w);
void aerial_step(Wrestler *w, Wrestler *o);
u8 special_move_kind(Wrestler *w, Wrestler *o);
void state_0A_turnbuckle_perch_body();
u8 can_climb_turnbuckle(Wrestler *w, Wrestler *o);
s16 turnbuckle_dive_move(Wrestler *w, Wrestler *o);

// ---- rv_ai.cpp ----
void ai_update_perception();
f32 ai_perceive(f32 value, f32 cap);
s16 ai_weighted_pick(u32 table);
void ai_mode_9_meet_runner();
void ai_mode_38_get_up();
void ai_mode_44_walk_zone();
void ai_mode_48_walk_to_edge_and_dive();
void ai_mode_56_run();
void ai_mode_61_circle_then_block();
s16 angle_dir8_back(s32 angle);
s32 angle_dir8(s32 angle);
s32 ai_wants_tag_out(const Wrestler *w);
s32 illegal_man_may_be_in_ring(s8 slot);
void hud_text(u32 node, u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r, u8 g, u8 b, u8 a);
void ai_state_init(s8 slot);
void ai_update();
void ai_choose_mode();
void ai_decide_close();
s32 ai_situation(const Wrestler *w, const Wrestler *self);
void ai_set_mode(s16 mode);
void ai_set_mode_if_new(s16 mode);
void ai_mode_1_engage();
void ai_mode_3_strike();
void ai_mode_4_hold_r();
void ai_mode_7_run_and_strike();
void ai_mode_12_strike_downed();
void ai_mode_14_lockup_choose();
void ai_mode_16_grappled_struggle();
void ai_mode_17_whip_reverse();
void ai_mode_19_wait();
void ai_mode_21_apron();
void ai_mode_22_leave_ring();
void ai_mode_27_approach();
void ai_mode_30_run_away();
void ai_mode_35_running_corner_strike();
void ai_mode_37_react_dazed();
void ai_mode_43_strike_facing();
s8 grapple_attempt_target(Wrestler *w);
void ai_vs_floor();
void ai_vs_apron_to_floor();
u8 ai_maybe_climb_in();
u8 ai_check_target_tag();
void ai_vs_grappler();
void ai_vs_downed();
void ai_decide_mid();
void ai_vs_cornered();
void ai_vs_turnbuckle();
u8 ai_try_pin();
u8 ai_pick_favourite();
void ai_set_mode_now(s16 mode);
void ai_pick_mode_weighted(u32 table);
s32 ring_quadrant(const Wrestler *w);
void ai_mode_0_think();
void ai_mode_2_grapple_approach();
void ai_mode_5_pin();
void ai_mode_6_strong_strike();
s16 ai_run_strike_dir();
void ai_mode_8_whip_follow_up();
void ai_mode_10_pickup();
void ai_mode_11_counter_l();
void ai_mode_13_grapple();
void ai_mode_15_run_at_cornered();
void ai_mode_18_ground_hold();
void ai_mode_20_walk_to_opponent_timed();
void ai_mode_23_dive_to_floor();
void ai_mode_24_taunt();
void ai_mode_25_walk_to_opponent();
void ai_mode_26_run();
void ai_mode_28_evade_grapple();
s16 ai_evade_timer();
void ai_mode_29_wait_then_grapple();
void ai_mode_31_hold_block();
void ai_mode_32_block_dive();
s16 ai_block_timer();
void ai_mode_33_approach_downed();
void ai_mode_34_taunt_hold();
void ai_mode_36_c_left();
void ai_mode_39_wait_long();
void ai_mode_40_dodge_dive();
void ai_mode_41_move_to_corner();
void ai_mode_42_move_to_corner_run();
void ai_mode_45_tag();
void ai_mode_46_go_outside();
void ai_mode_47_run_to_corner_and_climb();
void ai_mode_49_running_strike();
void ai_mode_50_kick_catch();
void ai_mode_51_leg_caught();
f32 ai_struggle_rate(AiBlock *b);
void ai_mode_52_walk_down();
void ai_mode_53_walk_to_team_corner();
void ai_mode_54_c_left_then_strike();
void ai_mode_57_c_left_or_ground_hold();
void ai_strike_reach_reset(s8 slot);
void ai_learn_strike_reach(Wrestler *w);
void ai_decide_in_ring();
void ai_decide_apron_vs_ring();
void ai_decide_floor_vs_ring();
u8 ai_try_switch_target();
u8 ai_try_corner_climb();
void ai_vs_attacker();
void ai_vs_dazed();
u8 ai_try_approach();
void ai_decide_ring_simple();
s32 dir8_to(Vec3 *from, Vec3 *to);

// ---- rv_anim.cpp ----
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode);
s32 head_look_update(s8 slot, Vec3 *lean);
void wrestler_restart_anim(Wrestler *w, s16 anim, s32 mode);
void anim_player_set(u8 *player, s16 anim);
void wrestler_anim_invalidate(Wrestler *w);
void wrestlers_animate();

// ---- rv_bounds.cpp ----
u8 run_step_keep_off_corner(Wrestler *w, Wrestler *o);
s8 wrestler_push_apart(Wrestler *w, f32 scale, s32 mask, s8 exclude, s16 mode);
u32 keep_in_bounds_self(Wrestler *w, f32 scale, s32 mask, s32 joints);
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, u32 pts3, u32 pt, u16 mask, u32 joints, s32 apply);
s8 wrestler_slide(Wrestler *w, f32 amount);
f32 body_radius_toward(const Vec3 *pos, const Vec3 *point, s32 facing);
void wrestler_translate(Wrestler *w, Vec3 *step);
s8 wrestler_move_step_b(Wrestler *w, u16 turn, f32 speed);

// ---- rv_camera.cpp ----
void node_floor_place(u32 node, u32 place);
void camera_update(s32 hold);
void camera_target();
s32 fade_in_step(s32 r, s32 g, s32 b);
s32 fade_out_step(s32 r, s32 g, s32 b);
s32 camera_state_class(s16 slot);
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z);

// ---- rv_camera_frame.cpp ----
void camera_frame_pair(s16 word, u16 *slots);

// ---- rv_camera_preset.cpp ----
void camera_preset(s16 word, u16 *slots);

// ---- rv_counter.cpp ----
void state_59_strike_counter_defender();
void state_58_strike_counter_attacker();
void state_5C_dive_dodge();
void state_5D_caught_leg_holder();
void state_5E_caught_leg_held();
void state_7C_catch_flyer_defender();
void state_18_corner_taunt();
void state_5A_weapon_take_away_attacker();
void state_5B_weapon_take_away_defender();
void state_7B_catch_flyer_attacker();
void object_hand_over(Wrestler *taker, Wrestler *from);

// ---- rv_down.cpp ----
void state_2C_lying_down();
void state_31_flip_downed_opponent_defender();
void state_32_pick_up_downed_opponent_attacker();
void state_33_pick_up_downed_opponent_defender();
void state_39_pin_defender();
void state_3A_ground_grapple_attacker();
void state_3B_ground_grapple_defender();
void state_3F_pin_from_move_defender();
void state_62_knocked_over_top_rope();
void state_84_spin_dazed_opponent_defender();
void lying_anim_settle(Wrestler *w);
u8 down_count_allowed(Wrestler *w);
void state_62_knocked_over_top_rope_body();
void ropes_step_through(Wrestler *w, f32 margin);
void state_32_pick_up_downed_opponent_attacker_body();
void state_33_pick_up_downed_opponent_defender_body();
void state_30_flip_downed_opponent_attacker_body();
void state_31_flip_downed_opponent_defender_body();
s32 cover_side_pick(Wrestler *lying, s32 angle);
void state_39_pin_defender_body();
void state_3A_ground_grapple_attacker_body();
void state_3B_ground_grapple_defender_body();
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed);
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, u32 pts3, u32 joints);
s32 mash_count(Wrestler *w, u16 pressed, s16 op);
u8 recover_tick(Wrestler *w, u16 pressed);
s32 wait_for_diver(Wrestler *w);
void state_2D_dazed();
void state_34_corner_pull_down_attacker();
void state_35_corner_pull_down_defender();
void state_36_cover_from_standing();
void state_38_pin_attacker();
void state_3E_pin_from_move_attacker();
void state_42_crouch_after_get_up();
void state_5F_grapple_evade();
void state_83_spin_dazed_opponent_attacker();
s16 ground_approach_plan(Wrestler *o, Wrestler *w, Vec3 *target, u32 plan);
u8 recover_tick_ground(Wrestler *w, u16 pressed, s8 stick_pushed);
s16 get_up_anim(Wrestler *w);
void state_21_get_up_attack();
void state_30_flip_downed_opponent_attacker();
void state_37_pin_start_defender();
void state_43_get_up();
void state_91_unused_test_pose();
s16 escape_time(Wrestler *w, Wrestler *o, s32 kind);
void state_21_get_up_attack_body();
void state_34_corner_pull_down_attacker_body();
void state_35_corner_pull_down_defender_body();
void state_36_cover_from_standing_body();
void state_37_pin_start_defender_body();
void state_38_pin_attacker_body();
u8 ground_grapple_start(Wrestler *w, Wrestler *o);
u8 ground_approach_step(Wrestler *w, u32 plan);
u8 recover_tick_clamped(Wrestler *w, u16 pressed, s8 clamp);
void state_42_crouch_after_get_up_body();
void state_43_get_up_body();
void state_57_hit_while_down();
void state_8E_side_roll_get_up();
void quadratic_bspline_weights(f32 t, f32 *out);
void state_8E_side_roll_get_up_body();

// ---- rv_frame.cpp ----
void match_tick();
s32 match_result(u32 code);
u8 referee_count_tick();
u8 match_clock_tick();
void match_record_fall(s8 *winners, s8 *losers, u32 code, u8 record_stats);
void result_stats_record(const s8 *winners, const s8 *losers, u32 code);
void match_init_wrestlers();
s32 match_events();
void match_buffers_reset();
void match_frame_extras();
s32 match_hud_hidden();
s32 replay_new_frame();
void clock_tick(u32 clock, s16 frames_per_second);
u8 countout_tick();
s32 run_in_try(s8 slot);
void pause_menu_free();
void state_15_turning_in_corner();
void countout_reset();
u8 match_end(s32 mask_hi, s32 mask_lo);
u8 br_next_entrant(s8 slot);
void run_in_check();
void match_end_start(s8 winner, s8 loser, s32 code);
void clock_set(u32 clock, s32 minutes, s32 seconds);
void match_hud_init();
u8 wrestler_out_ends_match(s8 slot);
void wrestler_reset(s8 slot, s16 roster_id, s16 a2);

// ---- rv_grapple.cpp ----
void state_4D_move_follow_up_walk_attacker();
void whip_place_runner(Wrestler *w, Wrestler *o);
s32 rope_push_steer(Wrestler *w, Wrestler *o, u32 at);
u16 rope_push_targets(Wrestler *w, Wrestler *o);
s32 rope_push_end(Wrestler *w, Wrestler *o, u16 dpad);
s32 rope_push_blocked(Wrestler *w, Wrestler *o);
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist);
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def);
s32 grapple_double_team_check(Wrestler *att, Wrestler *def);
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind);
void grapple_defender_anim(Wrestler *w, Wrestler *att);
void double_team_place(Wrestler *w, Wrestler *o, u32 place);
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_at);
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 buttons, s32 angle);
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed);
void state_4D_move_follow_up_walk_attacker_body();
s32 move_walk_target(Wrestler *w, Wrestler *o);
void move_walk_step(Wrestler *w, Wrestler *o);
u8 grapple_floor_reach(Wrestler *w, Wrestler *o, u32 rec);
s8 wrestler_slide_with(Wrestler *w, s8 slot, f32 amount);
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *o, f32 margin, s32 mask);
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 pt, u32 joints);
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons);
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s16 mode);
void state_0B_irish_whip_attacker();
void state_0C_irish_whip_runner();
void state_0D_ropes_lockup_push_from_ring_attacker();
void state_0E_ropes_lockup_push_from_ring_defender();
void state_0F_ropes_lockup_push_from_apron_attacker();
void state_10_ropes_lockup_push_from_apron_defender();
void state_44_grapple_attempt();
void state_4E_move_follow_up_defender();
void state_73_rear_hold_defender();
void state_74_carry_attacker();
void wrestler_set_generic_move(Wrestler *w, s32 move);
void state_0D_ropes_lockup_push_from_ring_attacker_body();
void state_73_rear_hold_defender_body();
void grapple_start_pair(Wrestler *att, Wrestler *def);
u8 double_team_slide(Wrestler *w, Wrestler *o, Wrestler *other2, u32 rec, u32 at);
void state_44_grapple_attempt_body();
void state_45_lockup_attacker();
void state_46_lockup_defender();
void state_47_lockup_struggle_attacker();
void state_48_lockup_struggle_defender();
void state_49_move_attacker();
void state_4A_move_defender();
void state_4B_strike_exchange_attacker();
void state_4C_strike_exchange_defender();
void state_4F_catch_whipped_runner_attacker();
void state_50_catch_whipped_runner_defender();
void state_51_chain_move_attacker();
void state_52_chain_move_defender();
void state_53_carry_move_attacker();
void state_54_carry_move_defender();
void state_72_rear_hold_attacker();
void state_75_carry_defender();
void state_76_double_team_first_attacker();
void state_77_double_team_partner();
void state_78_double_team_victim();
void state_79_grapple_from_floor_attacker();
void state_7A_grapple_from_floor_defender();
void state_87_grapple_from_floor_to_apron_attacker();
void state_88_grapple_from_floor_to_apron_defender();
void move_record_unpack(u8 *params, u32 rec);
void move_use_count(Wrestler *w);
s16 move_anim_offset(Wrestler *w, Wrestler *other);
void state_0B_irish_whip_attacker_body();
void state_0C_irish_whip_runner_body();
u8 whip_target(Wrestler *w, Wrestler *o, s16 dir);
void state_0E_ropes_lockup_push_from_ring_defender_body();
void state_72_rear_hold_attacker_body();
void state_74_carry_attacker_body();
void state_75_carry_defender_body();
void grapple_anim_attacker(Wrestler *w, Wrestler *o);
s32 grapple_struggle_frames(Wrestler *w, Wrestler *o);
void state_45_lockup_attacker_body();
void state_46_lockup_defender_body();
void state_47_lockup_struggle_attacker_body();
void state_48_lockup_struggle_defender_body();
void state_4E_move_follow_up_defender_body();
void move_texture_stamp(Wrestler *w, Wrestler *other);
void move_stat_count(Wrestler *w, s32 move);
u8 move_chain_check(Wrestler *w, Wrestler *o);
u8 move_allowed(Wrestler *w, Wrestler *o, s16 kind);
u8 grapple_hand_reach(Wrestler *w, Wrestler *t);
s16 lockup_input(Wrestler *w, Wrestler *o, u16 dpad);
u8 grapple_reversal_start(Wrestler *w, Wrestler *o);
u8 floor_reach_into_ring(Wrestler *w, Wrestler *o, s32 angle);
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames);
void state_4B_strike_exchange_attacker_body();
void state_4C_strike_exchange_defender_body();
s32 scripted_slide_step(Wrestler *w, s32 facing);
u8 strike_combo_input(Wrestler *w, u16 buttons, u16 pressed, s8 stick_pushed, u32 out);
void strike_combo_meter(Wrestler *w);

// ---- rv_hold.cpp ----
void pin_counts_reset();
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons);
void state_3C_ground_hold_attacker();
void state_3D_ground_hold_defender();
void state_3D_ground_hold_defender_body();
void state_3C_ground_hold_attacker_body();

// ---- rv_hud.cpp ----
void sprite_pair_bind(u32 node, u32 pair);
void hud_count_hide();
void hud_count_show(s16 count);
void hud_countout_hide();
void hud_countout_number(s16 n);
void hud_result_message(u32 cause);
s32 wrestler_opponent_slot(s16 slot);
s32 hud_combo_hits_left(s16 slot);
void hud_clock_draw(s16 seconds, s16 minutes);
s32 wrestler_health_low(s16 slot);
u8 hud_spirit_value(s8 slot, u32 value, u32 timer);
void hud_message_show(s16 kind);
void hud_count_update();
void hud_count_show_n(s32 n);
void hud_rope_break_message();
void hud_near_fall_message();
void hud_count_show_1();
void hud_count_show_6();
void hud_count_reset();
u16 wrestlers_status_bits();
u8 is_special(s8 slot);
void hud_count_message_tick();
void banner_text_set(s16 slot, s16 value);

// ---- rv_hud_bars.cpp ----
s32 hud_countout_digit_popup(u32 node, u32 sprite, u32 shadow, u32 shadow_sprite, f32 x, s16 step, s16 count);
void hud_banner_play();
void arena_props_build();
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step);
void hud_intro_banner_start();

// ---- rv_hud_draw.cpp ----
void hud_node_build(u32 node);
void hud_text_dl(u32 *dl, u32 item);
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y);
void hud_sprite_alloc(u32 sprite, u16 mode);
void hud_sprite_set_texture(u32 sprite, s16 texture_file, s16 palette_file, u8 channel);
void tlut_channel_to_ia16_alpha(u32 tlut, u8 channel);
void node_sprite_init(u32 node, u32 part, s8 kind, f32 x, f32 y, f32 z);

// ---- rv_hud_layout.cpp ----
void hud_panels_hide();
void hud_counts_tick();
s32 hud_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, f32 y, s16 step, s32 flag);

// ---- rv_hud_panels.cpp ----
void hud_draw_all(s32 skip);
void hud_free_nodes();
void hud_panel_copy_template(u8 slot);
void hud_panels_draw();
void hud_layout();

// ---- rv_ladder.cpp ----
s16 grapple_timer(Wrestler *w, u16 buttons, u16 pressed, s8 stick_pushed, u32 out);

// ---- rv_main_anim_setup.cpp ----
void tlut_channel_to_ia16(u32 tlut, u8 channel);
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd);
void gfx_pool_free(u32 pool);
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz);
u32 anim_slot_event(s16 slot);
void vtx_bounds(u32 node, u32 center, u32 max, u32 min);
void model_part_bounds(s16 slot);
void gfx_pool_reset(u32 pool);
u32 gfx_pool_take_vtx(u32 pool, u16 n);
u32 gfx_pool_take_cmds(u32 pool, u16 n);
s16 anim_frame_count(s16 anim);
u32 anim_events_ptr(s16 anim);
void anim_system_free();
void model_scale_apply(s16 slot);
f32 model_size_scale(s16 slot);

// ---- rv_main_appearance.cpp ----
void match_load_movesets();

// ---- rv_main_arena_fx.cpp ----
void ring_free();
void arena_crowd_build();
void arena_crowd_swap();
void arena_crowd_free();
void crowd_animate();

// ---- rv_main_attires.cpp ----
void texts_init();
s16 roster_name_id(s16 slot);
u32 attire_record_get(s16 name, s16 bank);

// ---- rv_main_boot.cpp ----
void sched_add_client(u32 client, u32 mq);
void rom_dma(u32 rom, u32 dst, s32 len);
void sched_client_add(u32 sc, u32 client, u32 mq);
void gfx_thread_init(s32 a0);
void camera_viewproj_set(u32 cam, u32 proj, u32 view);
void camera_persp_norm_set(u32 cam, u16 persp_norm);
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z);
void draw_list_add_unique(u32 node);
void node_attach_display(u32 node, s32 vtx_count);
u32 node_display_append(u32 node);
u32 draw_rec_alloc();
u32 heap_alloc(u32 size);
void heap_free(u32 ptr);
void nullsub_1(s32 value);

// ---- rv_main_cam_material.cpp ----
void vec3_set(u32 out, f32 x, f32 y, f32 z);
void material_dl_build_prim(u32 mat);
void material_dl_build_untextured(u32 mat);
u32 material_dl_build(u32 part, s16 mode);
void camera_eye_get(f32 *x, f32 *y, f32 *z);
void gfx_frame_clear(u32 cam_a, u32 cam_b);
void camera_view_build(u32 cam, f32 angle, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z);

// ---- rv_main_gfx_audio.cpp ----
void gfx_sync(u32 cam);
void gfx_sync_none();
void gfx_sync_end();
void gfx_sync_reset();
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);
s32 sfx_is_playing(u32 handle);
void lzss_decode(u32 src, u32 dst);
// info: the 16-byte record (start, end, size, packed length), written through a0 and returned. Every caller
// keeps it in its own stack frame (addiu a0, sp, N), so it is a host u32[4] here.
u32 *file_read(u32 *info, u16 id, u32 dest);
u32 sfx_start(s16 n);
u32 music_song_start(u32 song);
void music_stop(s32 speed);
s32 music_songs_playing();
void music_master_volume_set(s8 volume);

// ---- rv_main_hands_sfx.cpp ----
void sfx_play_slot(s32 slot, s32 id);
s32 sfx_play(s32 id);
void crowd_loop_stop(s32 unused);
s16 wrestler_voice_sound(s16 slot, s16 n);

// ---- rv_main_mesh_tex.cpp ----
void sprite_flip_x(u32 sprite);
void node_buffers_free(u32 node, u32 rec);
void camera_set_view(u32 cam, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z);
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a);
void node_buffer_set(u32 node, u32 buf);

// ---- rv_main_model_nodes.cpp ----
void limb_shadows_init(u32 nodes, u32 parts);
void limb_shadows_free(u32 nodes, u32 parts);
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b);
void wrestler_models_load_tick();
void model_nodes_build(s16 slot);

// ---- rv_main_model_tex.cpp ----
void ring_build(s16 count, u8 arena);
void tex_paint_mask(u32 sprite, u32 mask, u16 colour);
void blood_apply(s16 slot);
s8 torn_mask_loaded(s16 slot);
void torn_mask_apply(s16 slot);
void wrestler_masks_paint_colour(s16 slot, s16 colour_index);
void model_load_parts(s16 slot, s16 which);

// ---- rv_main_models.cpp ----
void wrestler_model_load(s32 slot, s32 name, u8 b37, u8 b36, s8 b38, s8 b39, s8 b40);
void wrestler_model_free(s16 slot);
void wrestler_nodes_mode_set(s32 slot, u8 mode);
s32 point_in_ring_area(f32 x, f32 z);
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z);
void wrestler_model_update(s32 slot, f32 y_a, f32 y_b);
void wrestler_node_modes_pick(s32 slot);
void wrestler_model_reload(s32 slot, s32 name, u8 b37, u8 b36, s8 b38, s8 b39, s8 b40);
u32 wrestler_model_set_name(s16 slot, s16 roster);
void anim_system_init();

// ---- rv_main_music.cpp ----
s32 music_master_volume_get();
void rumble_patterns_clear();
void rumble_patterns_stop();
void rumble_patterns_update(s16 paused);
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off);
void music_update(s32 track, s32 fade, s32 enabled);

// ---- rv_main_object_fx.cpp ----
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind);
void object_fx_draw(s16 obj);
u16 object_fx_colour(s16 i);
void object_models_free();
void objects_draw();

// ---- rv_main_pads.cpp ----
void pads_read(s32 mode);
void rumble_probe(s32 a0);
void rumble_start(s32 a0);
void rumble_stop(s32 a0);
void rumble_reset(s32 mode);
void pads_read_mask_set(s32 value);

// ---- rv_main_ring.cpp ----
void rope_shape(u32 vtx, s32 side);
u32 rope_dl(u32 dl);

// ---- rv_main_ropes.cpp ----
void ropes_follow_limbs();
void ring_rope_push(s32 kind, s32 side, f32 along);
void ropes_build();
void ropes_tick();
u32 barrier_side_get(s32 q);
void rope_build_side(s32 side);
void rope_pull_to(s16 side, s16 rope, s32 kind, s32 frames, f32 along, f32 out, f32 height);
void ropes_free();
void barrier_update();

// ---- rv_main_scene.cpp ----
void node_recs_centre(u32 node);
void light_set(u32 nodes, u32 pos, s32 a2, s32 a3);
void node_tree_light(u32 node);
void draw_rec_centre(u32 rec);
void mtx_mul(const f32 *a, const f32 *b, f32 *out);
s32 view_x_less(u32 a, u32 b);
void node_tree_update(u32 node);
void scene_depth_sort(s32 a0);

// ---- rv_main_texdl.cpp ----
void match_texts_free();
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h, s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);
void tex_pair_load(u32 pair, s16 file, s16 palette);
void hud_image_build(u32 node, u32 image, f32 x, f32 y);
void node_free_buffers(u32 node);
void sprite_free(u32 sprite);
void ptr_pair_free(u32 pair);
void tex_mirror_x(u32 tex);
u32 scenery_object(u32 parts, u32 files, u32 palettes, s16 count);
void vtx_set_xy(u32 vtx, s32 x, s32 y, s32 s, s32 t, u8 r, u8 g, u8 b, u8 a);
void fade_quad_build(u32 node, s32 r, s32 g, s32 b, s32 alpha);
void node_bind_model(u32 node, u32 table, u32 dl, s16 index);
void node_bind_model_ex(u32 node, u32 models, u32 data, s16 index);
void scenery_object_free(u32 nodes, u32 list, s16 count);

// ---- rv_main_text.cpp ----
void text_measure(u32 rec, u32 flags);
s32 glyph_width(u32 str, u32 flags);
s32 glyph_draw(u32 str, u32 dest, s32 x, s32 y, s32 stride, s32 flags);
void texts_free();

// ---- rv_main_text_objects.cpp ----
void text_italic(u32 rec, u32 flags);
u32 text_create(u32 str, u32 flags);
void text_outline_in_place(u32 rec);
void text_render(u32 rec, u32 flags);
u8 text_outline_edge(u32 rec, s32 col, s32 row, s32 level, u8 pixel);
u32 number_format(u32 out, s32 value, u32 flags);
void text_glow(u32 rec);

// ---- rv_main_textures.cpp ----
void mesh_tris_build(u32 part, u32 mesh);
void mesh_verts_build(u32 vtx, u32 mesh);
void mesh_part_load(u32 part, u16 file);
void sprite_init(u32 sprite);
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2);
void tlut_greyscale(u32 tlut, u16 count);
void texture_load(u32 sprite, s16 tex, s16 pal);
void texture_load_bind(u32 node, s32 a1, s32 a2);
void texture_load_bind_recolour(u32 node, s16 tex, s16 pal, s16 slot, s16 idx);
void text_release(u32 sprite);
void part_palette_recolour(u32 tlut, s16 slot, s16 idx);

// ---- rv_match.cpp ----
void match_main();
void match_setup();
void match_draw(s32 paused);
void match_free();
void match_abort_draw();
void match_tick_stub();
void rng_seed_match(s32 skip);
void match_run();
void match_load();
void match_fill_empty_slots();

// ---- rv_math.cpp ----
s32 abs_i(s32 v);
s32 angle_wrap(s32 angle);
f32 angle_to_float(s32 angle);
s32 float_to_angle(f32 radians);
f32 vec2_len(f32 x, f32 z);
void point_at_offset(const Vec3 *origin, const Vec3 *offset, s32 angle, Vec3 *out);
s32 ring_zone_of(Vec3 *pos);
f32 absf(f32 v);
s32 angle_add(s32 a, s32 b);
s32 angle_diff(s32 a, s32 b);
s32 vec_xz_angle(f32 x, f32 z);
void vec_from_angle(s32 angle, f32 length, Vec3 *out);
f32 cosf_n64(f32 x);
f32 sinf_n64(f32 x);
f32 atan2f_n64(f32 x, f32 z);
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out);
void vec_to_polar(f32 x, f32 z, f32 *length, s32 *angle);
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out);
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out);
s32 angle_to(const Vec3 *from, const Vec3 *to);
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out);
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out);
u8 point_in_reach(const Vec3 *from, const Vec3 *to, f32 reach, void *out);
u8 point_in_reach_xy(const Vec3 *from, const Vec3 *to, f32 reach, void *out);

// ---- rv_model.cpp ----
f32 absf_b(f32 x);
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az);
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z);
void mtx_rotate_y(f32 *m, f32 deg);
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 a4, s8 mode);
void model_build_skin(s32 slot);
void model_decode_frame(s32 slot);
u32 anim_decode_joint(u32 src, u32 rot, u32 pos);
void anim_frame_events(s32 slot, s32 frame);
void rope_release(s32 slot, s32 limb);
s16 wrestler_model_visible(s32 slot, s32 visible);
void rope_attach(s32 slot, s32 limb, s32 side, s32 rope);
void file_lookup(u32 *out, u16 id);
void anim_stream_open(s16 slot, s16 anim);
void model_blend_prev(s16 slot, s16 frame, s8 mode);
void mtx_identity(u32 m);
void mtx_scale(f32 *m, f32 x, f32 y, f32 z);
void mtx_translate(u32 m, f32 x, f32 y, f32 z);
void anim_load(s32 slot, s32 anim, s32 frame);
void anim_stream_fetch(s16 slot);
void model_decode_frame_interp(s16 slot, s16 phase);
void ropes_release_all(s16 slot);

// ---- rv_object.cpp ----
void weapon_mid_point(Wrestler *w, Vec3 *out);
s8 object_free_slot();
void state_7D_crowd_weapon_grab();
void state_7D_crowd_weapon_grab_body();
void object_model_update(s32 obj, s32 holder, s32 type, void *io);
s32 weapon_pick_type(Wrestler *w, s32 flags);
void objects_match_init();
void weapon_release(Wrestler *w);
void state_8D_fetch_weapon_off_screen();
void objects_update();
void objects_cleanup();

// ---- rv_pause.cpp ----
s32 pause_menu_backdrop(u32 *dl, s16 opening);
void pause_menu_item(u32 *dl, s16 image, s16 palette);
void pause_menu_cursor(u32 *dl, s16 at);
void pause_menu_init();
s16 pause_menu_update(s32 player);
s32 pause_menu_sprites(u32 *dl, s16 mode);

// ---- rv_replay_rec.cpp ----
void replay_record();
void replay_record_objects(u32 rec);

// ---- rv_results.cpp ----
void text_layer_build();
void banner_text_draw(u32 *dl);
s32 text_layer_draw();
void results_screen(s16 health_gap);

// ---- rv_rng.cpp ----
s16 rand_pool_next();
s32 rng_match();
u8 chance_check(s32 chance);
u32 rng_main();

// ---- rv_run.cpp ----
void state_03_running();
void state_04_running_rope_rebound();
void state_05_runner_bump();
void state_14_slumped_in_corner();
void state_2B_settle_after_animation();
void state_85_roll_to_ring_side();
void state_8A_running_leap_over_downed_opponent();
void rope_rebound_slide(Wrestler *w);
u8 run_start(Wrestler *w, u16 buttons, s32 *dir);
u8 run_toward_ropes_check(Wrestler *w);
u8 run_step(Wrestler *w, Wrestler *o, u16 buttons, s32 running);
u8 run_collide(Wrestler *w, s16 running, u16 buttons);
u8 run_inputs(Wrestler *w, Wrestler *o, u16 buttons, u16 pressed, u8 stick_pushed, f32 distance);
u8 run_attack_input(Wrestler *w, Wrestler *o, u16 buttons, f32 distance);
u8 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed);
u8 corner_run_step(Wrestler *w, Wrestler *o);
s16 run_target_downed(Wrestler *w, Wrestler *o, u16 buttons);
void state_60_drop_down_body();
void state_85_roll_to_ring_side_body();
s8 wrestler_probe_contact(Wrestler *w, const void *offset, s32 exclude);
u32 wrestler_probe_walls(Wrestler *w, u32 joints, Vec3 *offset);
s32 dpad_to_side(u16 buttons);
s32 dpad_diagonal_quadrant(u16 buttons);
void apron_settle_on_side(Wrestler *w);
void state_06_running_r_button_move();
void state_11_run_into_wall();
void state_86_run_off_or_onto_edge();
void state_89_leap_over_downed_opponent();
s32 side_point(const Vec3 *from, s32 angle, Vec3 *out);
void state_08_running_weapon_strike();
void state_13_run_knockout_fall();
void state_60_drop_down();
void state_63_running_move_off_the_side();
void state_64_rope_taunt();
void state_65_ropes_aerial();
void state_67_apron_dive_move271();
void state_68_apron_dive_move272();
void state_69_apron_to_ring_move();
void state_6A_running_flying_move();
void state_71_roll_out_of_ring();
void state_8B_running_grapple_attacker();
void state_8C_running_grapple_defender();
s16 dpad_to_side_any(Wrestler *w, u16 dpad);
void state_86_run_off_or_onto_edge_body();
u8 may_leave_ring(Wrestler *w);
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_mask, u32 hit_bits);
void state_08_running_weapon_strike_body();
void state_8B_running_grapple_attacker_body();
void state_8C_running_grapple_defender_body();
void anim_end_apply(Wrestler *w);
void anim_end_height(Wrestler *w);
void state_6A_running_flying_move_body();
void state_69_apron_to_ring_move_body();
void state_63_running_move_off_the_side_body();
u8 run_corner_stop(Wrestler *w, s16 mode);
u8 run_exit_check(Wrestler *w, Wrestler *o, u16 buttons, s32 angle);
u16 relative_position(Wrestler *a, Wrestler *b);
void state_19_ducking_runner();
void state_1A_runner_hop_over();
void state_64_rope_taunt_body();
void state_65_ropes_aerial_body();
void state_67_apron_dive_move271_body();
void state_68_apron_dive_move272_body();

// ---- rv_stand.cpp ----
void state_01_standing();
void state_09_apron_dodge();
void state_17_taunt();
void taunt_stir_check(Wrestler *w, Wrestler *o);
void wrestler_add_health(Wrestler *w, s16 amount, s16 mode);
u8 wrestler_may_act(const Wrestler *w);
void tag_reach_flags_update(Wrestler *w);
u8 input_apron_moves(Wrestler *w, Wrestler *o, u16 buttons, u16 pressed, u16 walk_bits);
u8 input_run(Wrestler *w, u16 buttons);
u8 input_r(Wrestler *w, Wrestler *o, u16 buttons, f32 distance);
u8 input_climb_turnbuckle(Wrestler *w, Wrestler *o, u16 pressed, u16 buttons, u8 stick_pushed, u16 walk_bits);
u8 input_l(Wrestler *w, Wrestler *o, u16 buttons, u32 toward);
u8 corner_free(const Wrestler *w);
void state_61_climb_onto();
void health_regen(Wrestler *w, s16 n);
u8 input_stick(Wrestler *w, Wrestler *o, s8 stick_pushed);
u8 input_crowd_weapon(Wrestler *w, u16 buttons, u16 pressed, u16 dpad);
void state_00_pre_bell();
u8 apron_line_snap(Wrestler *w);
void taunt_hold_opponent(Wrestler *w, Wrestler *o);
void state_61_climb_onto_body();
s32 nearest_corner(Wrestler *w, const Vec3 *point, s16 size);
u8 stand_flags_update(Wrestler *w);
s32 input_apron_dpad(Wrestler *w, s32 buttons, s32 dpad, s32 mode);
u8 may_act_b(Wrestler *w, u16 dpad);
u8 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad);
u8 opponent_switch_nearest(Wrestler *w, u16 pressed);
u8 illegal_check(Wrestler *w);
u8 input_a(Wrestler *w, Wrestler *o, u16 buttons, u32 rec);
u8 input_stir(Wrestler *w, Wrestler *o, u16 buttons, f32 dist);
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags);
void nullsub_3(s32 slot, s32 opponent);

// ---- rv_strike.cpp ----
void state_1E_strike();
void state_2E_off_balance();
void state_40_blocking();
void apron_line_pos(Wrestler *w);
s32 lying_anim_check(Wrestler *w, s32 *angle);
s8 chance_roll(Wrestler *w, Wrestler *o, s16 kind);
void region_add(Wrestler *w, s16 region, s32 delta);
void wrestler_add_spirit(Wrestler *w, s32 n);
s32 strike_hit_test(Wrestler *w, s16 kind);
void relative_facing(Wrestler *w, Wrestler *d);
s32 move_aftermath_check(Wrestler *att, Wrestler *d, s32 how);
void state_1E_strike_body();
s16 strike_reaction_anim(Wrestler *w, s32 fallback);
u8 timed_press_check(Wrestler *w, u16 held, u16 pressed, s16 kind);
s32 input_b(Wrestler *w, Wrestler *o, u16 buttons, u32 rec);
void state_1B_apron_strike_into_ring();
void state_29_technical_knockout_stagger();
void state_2F_knocked_back();
void state_41_block_hit();
s16 apply_damage(Wrestler *rec, Wrestler *att, Wrestler *d);
s16 wrestler_health_eff(Wrestler *w);
void state_16_corner_rebound_strike_body();
void state_07_running_shoulder_block();
void state_16_corner_rebound_strike();
void state_1F_strong_strike();
void state_20_strike_at_runner();
void state_27_strike_at_opponent_slumped_in_corner();
void state_28_knocked_down();
void wrestler_pair_set_state_move(Wrestler *w, s32 state, Wrestler *o, s32 state_o);
void wrestler_start_move(Wrestler *w, s8 slot, s16 move);
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left);
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 buttons, u16 pressed);
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed);
void hit_flash_clear(s8 slot);
void hit_flash_tick(Wrestler *w);
u8 knockdown_dir_from_zone(Wrestler *w, u16 bits);
void hit_candidates(Wrestler *w, s16 kind, s8 *out);
s32 strike_counter_check(Wrestler *w, Wrestler *o);
void wrestler_from_behind_flags(Wrestler *w, Wrestler *o);
void state_07_running_shoulder_block_body();
void state_1B_apron_strike_into_ring_body();
void state_1F_strong_strike_body();
void state_20_strike_at_runner_body();
void state_27_strike_at_opponent_slumped_in_corner_body();
void state_28_knocked_down_body();
u8 strike_corner_slump_check(Wrestler *w, Wrestler *o, f32 distance);
s16 move_anim_id(Wrestler *w, s32 n);
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec);
u8 cover_try(Wrestler *w, Wrestler *o, f32 distance);
u8 input_flip_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 opp_rec);
void pair_link_clear_others(Wrestler *w);
void wrestler_settle_pose(Wrestler *w);
void wrestler_bbox(Wrestler *w);
void strike_land(Wrestler *w, Wrestler *target, u32 hit_bits);
void state_22_weapon_swing_light();
void state_25_break_up_pin_or_hold();
void state_2A_bleeding_stagger();
void state_24_weapon_ground_attack();
void state_24_weapon_ground_attack_body();
void state_22_weapon_swing_light_body();
void state_25_break_up_pin_or_hold_body();

// ---- rv_strings.cpp ----
u32 str_copy(u32 to, u32 from);
u32 attire_get(s32 roster, s32 attire);
u32 attire_short_name(s32 roster, u32 attire);
u32 roster_wrestler_index(s32 roster);
u32 attire_ptr(s32 wrestler, s32 attire);

// ---- rv_tag.cpp ----
void state_7E_illegal_man_return();
void state_7F_tag_received();
void state_81_apron_partner_waiting();
void wrestler_move_pos_to_pelvis(Wrestler *w);
void state_7E_illegal_man_return_body();
s8 wrestler_slide_b(Wrestler *w, f32 scale);
void pair_scripted_place(Wrestler *w, Wrestler *other);
s32 pair_slide_step(Wrestler *w, Wrestler *other);
s32 apron_partner_start(Wrestler *w);
u8 may_stay_inside(const Wrestler *w);
s32 apron_side_ok(const Wrestler *w);
void tag_exchange(Wrestler *a, Wrestler *b, s16 at_step2);
void state_81_apron_partner_waiting_body();
void state_7F_tag_received_body();
void tag_in(Wrestler *w);
s32 tag_may_be_in_ring(Wrestler *w);
void state_70_walk_to_climb();
void state_80_tag_out();
void state_82_leave_after_fall();
void state_8F_run_in();
void state_90_illegal_man_leave();
u8 input_tag(Wrestler *w, u16 buttons, u16 pressed);
void state_02_apron_corner_walk();
void state_8F_run_in_body();
void state_70_walk_to_climb_body();
void state_82_leave_after_fall_body();
void state_90_illegal_man_leave_body();
u8 tag_try_partner(Wrestler *w, u16 buttons);
u8 dist_between(Wrestler *a, Wrestler *b);
void state_80_tag_out_body();
void partner_in_move(Wrestler *w);
void tag_health_save(s8 slot);

// ---- rv_uncategorized.cpp ----
void nullsub_5();
void stance_turn_anim(Wrestler *w, s32 angle, s32 fallback_anim);

// ---- rv_walk.cpp ----
s32 wrestler_region_condition(Wrestler *w, s16 region);
f32 walk_speed(Wrestler *w, Vec3 *out, s16 kind);
u32 walk_step(Wrestler *w, Wrestler *o, u16 buttons, s16 flag, s32 base_b);
s16 dpad_dir8(u16 buttons);
s32 side_input_check(Wrestler *w, u16 bits);
s16 anim_pick(Wrestler *w, s32 kind, s32 b);
s32 aim_at_corner(Wrestler *w, s16 side);

// ---- rv_wrestler.cpp ----
void wrestler_update();
u8 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u64 flags_on_arrive);
void wrestlers_update_all();
void wrestler_tick();
u32 input_remap(s16 pad, u16 *word, u32 bit);
void run_in_fresh_clear(Wrestler *w);
void hits_taken_decay(Wrestler *w, s16 op);
void wrestler_joints_update();
void tag_rules_check(Wrestler *w);
void wrestler_set_state(Wrestler *w, s32 new_state);
void wrestler_set_state_now(Wrestler *w, s32 new_state);
void wrestler_set_state_free(Wrestler *w, s32 new_state);
void wrestler_set_state_free_now(Wrestler *w, s32 new_state);
u8 pose_lying_set_flags(Wrestler *w);
u8 match_play_stopped();
s16 spirit_update(Wrestler *w, Wrestler *o, s16 n);
void anim_end_location(Wrestler *w);
void out_of_place_timer(Wrestler *w);
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance);
s32 wrestler_to_recover(Wrestler *w);
void finisher_mode_end(Wrestler *w, u16 buttons);

// ---- not decompiled yet: declared as the decompiled code calls them ----
void ai_mode_run(s16 mode);  // N64
s32 sfx_reverb_set(s32 handle, s32 vol);  // N64 0x80013F7C
void audio_voices_set(s32 mask, s32 value);  // N64 0x80013B58
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz);  // N64 0x8001A980
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);  // N64 0x8001B550
f32 sqrtf_n64(f32 x);  // N64 0x8001A480
u32 virt_to_phys(u32 addr);  // N64 0x8001CE80
typedef void (*StateHandler)(); StateHandler state_handler(s32 state);  // N64 0x800E2FF0

}  // namespace revenge
