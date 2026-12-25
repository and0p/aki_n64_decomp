// Every decompiled function, by file, with the original's names (see games/worldtour/symbols/).
// Written by tools/decomp/decomp_integrate.py --game worldtour: one heading per file, then what the decompiled
// code calls that is not decompiled yet. Empty until the first batch.
#pragma once
#include "wt_host.h"
#include "wt_libultra.h"

namespace wt {

// ---- helpers with no N64 address of their own, shared between files ----
f32 fabs_s(f32 value);  // defined in wt_camera.cpp
u32 hud_panel_f32_to_u32(f32 v);  // wt_hud_draw.cpp
s64 vtx_bounds_ll_div(s64 a, s64 b);  // wt_main_texdl.cpp: __ll_div with its traps

// ---- wt_aerial.cpp ----
void state_5D_turnbuckle_dive_moves256_and257();
s32 dive_aim(Wrestler *w, Wrestler *o);
s32 dive_counter(Wrestler *d, Wrestler *w);
void dive_land_hit(Wrestler *w, Wrestler *d);
void state_5D_turnbuckle_dive_moves256_and257_body();
void state_09_turnbuckle_perch();
void aerial_step(Wrestler *w, Wrestler *o);
void state_09_turnbuckle_perch_body();
s32 special_move_kind(Wrestler *w);
s16 dive_pick(Wrestler *w, Wrestler *target);
void dive_crash(Wrestler *w);

// ---- wt_ai.cpp ----
s32 ai_wants_tag_out(Wrestler *w);
f32 ai_perceive(f32 value, f32 cap);
void ai_update_perception();
void ai_mode_1_engage();
void ai_mode_3_strike();
void ai_mode_4_hold_r();
void ai_mode_7_run_and_strike();
void ai_mode_9_meet_runner();
void ai_mode_12_strike_downed();
void ai_mode_14_lockup_choose();
void ai_mode_16_grappled_struggle();
void ai_mode_17_whip_reverse();
void ai_mode_19_wait();
void ai_mode_21_apron();
void ai_mode_22_leave_ring();
void ai_mode_27_approach();
void ai_mode_30_run_away();
void ai_mode_35_running_strike();
void ai_mode_37_react_dazed();
void ai_mode_38_get_up();
void ai_mode_43_strike_facing();
void ai_mode_44_walk_to_corner();
void hud_text(u32 node, u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r, u8 g, u8 b, u8 a);
void ai_update();
s32 apron_walk_allowed(Wrestler *w, u16 buttons);
s8 grapple_attempt_target(Wrestler *w);
s16 ai_situation(Wrestler *w, Wrestler *self);
void ai_set_mode(s16 mode);
s16 ai_weighted_pick(u32 table);
void ai_vs_floor();
void ai_vs_apron_to_floor();
s32 ai_maybe_climb_in();
s32 ai_check_target_tag();
void ai_vs_grappler();
void ai_vs_cornered();
void ai_vs_turnbuckle();
void ai_pick_mode_weighted(u32 table);
s16 ring_quadrant(Wrestler *w);
void ai_mode_0_think();
void ai_mode_2_grapple_approach();
void ai_mode_5_pin();
void ai_mode_6_strong_strike();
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
void ai_mode_29_wait_then_grapple();
void ai_mode_31_hold_block();
void ai_mode_32_timed_block();
s16 ai_block_timer();
void ai_mode_33_approach_downed();
void ai_mode_34_taunt_hold();
void ai_mode_36_flip_over();
void ai_mode_39_wander();
void ai_mode_40_dodge_dive();
void ai_mode_41_move_to_corner();
void ai_mode_42_move_to_corner_run();
void ai_mode_45_tag();
void ai_vs_dazed();
void ai_learn_strike_reach(Wrestler *w);
s16 ai_run_strike_dir();
s16 angle_dir8_back(s32 angle);
void ai_state_init(s8 slot);
void ai_choose_mode();
void ai_decide_in_ring();
void ai_decide_apron_vs_ring();
void ai_decide_floor_vs_ring();
void ai_decide_floor_vs_apron();
s16 ai_read_opponent();
s32 ai_try_switch_target();
void ai_vs_attacker();
void ai_vs_downed();
void ai_decide_close();
void ai_learn_reset(s8 slot);
void ai_set_mode_now(s16 mode);
s16 ai_evade_timer();
void ai_mode_46_whip_wait();
void ai_mode_47_go_outside();
u16 ai_steer();
u16 ai_steer_axis();
void ai_decide_mid();
void nullsub_18();
void nullsub_19();
s16 dir8_to(Vec3 *from, Vec3 *to);

// ---- wt_anim.cpp ----
s32 head_look_update(s8 slot, Vec3 *lean);
void wrestler_set_anim(Wrestler *w, s16 anim, s32 mode);
void wrestler_restart_anim(Wrestler *w, s16 anim, s32 mode);
s16 anim_frame_count(s16 anim_id);
s16 anim_pose_class(s16 anim_id);
void anim_player_set(u8 *player, s16 anim_id);
s16 anim_meta_class(s16 slot);
void anim_table_load();
void anim_table_free();
void wrestlers_animate();
void wrestler_anim_invalidate(Wrestler *w);

// ---- wt_bounds.cpp ----
f32 body_radius_toward(const Vec3 *pos, const Vec3 *point, s32 facing);
void wrestler_translate(Wrestler *w, Vec3 *step);
u32 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, u32 three_points_at, u32 point_at, u16 mask, u32 joints, s32 apply);
s32 run_step_keep_off_corner(Wrestler *w);
s8 wrestler_push_apart(Wrestler *w, u16 mask, s8 exclude, s16 mode);

// ---- wt_camera.cpp ----
void node_floor_place(u32 node, u32 place);
s32 fade_in_step(s32 r, s32 g, s32 b);
s32 fade_out_step(s32 r, s32 g, s32 b);
void camera_update(s16 paused);
void camera_slot_point_get(u32 out, s32 slot);
void camera_smooth(u32 goal, u32 cur);
f32 angle_wrap_f(f32 angle);
void camera_target();
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z);
void camera_manual();

// ---- wt_camera_frame.cpp ----
void camera_frame_pair(s16 request);
u16 wrestler_camera_bits(s16 slot);

// ---- wt_camera_preset.cpp ----
void camera_preset(s16 request);

// ---- wt_counter.cpp ----
void state_51_strike_counter_attacker();
void state_6D_catch_flyer_attacker();
void state_52_strike_counter_defender();
void state_6E_catch_flyer_defender();

// ---- wt_crowd.cpp ----
void crowd_anim_step();
void arena_crowd_build();
void crowd_frame_swap();
void crowd_lists_free();

// ---- wt_down.cpp ----
s16 ground_approach_plan(Wrestler *o, Wrestler *w, Vec3 *target, u32 plan);
s32 mash_count(Wrestler *w, u16 pressed, s16 op);
s32 recover_tick_ground(Wrestler *w, u16 pressed, s8 hold);
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, u32 pts3, u32 joints);
void state_29_dazed();
void state_2C_flip_downed_opponent_defender();
void state_2D_pick_up_downed_opponent_attacker();
void state_2E_pick_up_downed_opponent_defender();
void state_2F_cover_from_standing();
void state_31_pin_attacker();
void state_33_ground_grapple_attacker();
void state_34_ground_grapple_defender();
void state_37_pin_from_move_attacker();
void state_38_pin_from_move_defender();
void state_3B_crouch_after_get_up();
void state_56_knocked_over_top_rope();
s16 get_up_anim(Wrestler *w);
void state_56_knocked_over_top_rope_body();
s16 cover_side_pick(Wrestler *lying, s32 angle);
void state_32_pin_defender_body();
void state_33_ground_grapple_attacker_body();
void state_34_ground_grapple_defender_body();
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed);
void state_2D_pick_up_downed_opponent_attacker_body();
void state_2E_pick_up_downed_opponent_defender_body();
void state_2B_flip_downed_opponent_attacker_body();
s32 recover_tick(Wrestler *w, u16 pressed);
void state_28_lying_down();
void state_32_pin_defender();
void state_53_grapple_evade();
void state_2C_flip_downed_opponent_defender_body();
s16 escape_time(Wrestler *w, Wrestler *o, u16 kind);
void state_20_get_up_attack();
void state_3C_get_up();
void state_3B_crouch_after_get_up_body();
void state_3C_get_up_body();
void state_20_get_up_attack_body();
void state_2F_cover_from_standing_body();
void state_30_pin_start_defender_body();
void state_31_pin_attacker_body();
s32 ground_approach_step(Wrestler *w, u32 plan);
void state_30_pin_start_defender();
void state_77_unused_test_pose();
s32 ground_grapple_start(Wrestler *w, Wrestler *o);
s32 recover_tick_zero(Wrestler *w, u16 pressed, s8 hold);
void state_53_grapple_evade_body();
s32 wait_for_diver(Wrestler *w);
void quadratic_bspline_weights(f32 t, f32 *out);
void state_50_hit_while_down();

// ---- wt_frame.cpp ----
void clock_tick(u32 clock, s16 frames_per_second);
void match_tick();
s32 match_result(u32 reason);
s32 referee_count_tick();
s32 countout_tick();
void match_record_fall(s8 *winners, s8 *losers, u32 result);
void match_init_wrestlers();
void pause_menu_free();
void countout_reset();
void clock_set(u32 clock, s16 minutes, s16 seconds);
void state_14_turning_in_corner();
u16 match_alive_mask();
void tag_partner_takes_over(s8 idx);
s32 match_clock_tick();
s32 match_check_finish_flags(u32 hi_mask, u32 lo_mask);
s32 wrestler_out_ends_match(s8 idx);
void result_hook_stub();
void match_phase_flags();
s8 match_events();

// ---- wt_grapple.cpp ----
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons);
void state_0A_irish_whip_attacker();
void state_0B_irish_whip_runner();
void state_0E_ropes_lockup_push_from_apron_attacker();
void state_0F_ropes_lockup_push_from_apron_defender();
void state_3D_grapple_attempt();
void state_46_move_follow_up_walk_attacker();
void state_47_move_follow_up_defender();
void state_65_rear_hold_defender();
void state_66_carry_attacker();
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def);
void grapple_defender_anim(Wrestler *w, Wrestler *att);
void double_team_place(Wrestler *w, Wrestler *o, u32 place);
void state_3D_grapple_attempt_body();
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 input, s32 angle);
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed);
void state_0C_ropes_lockup_push_from_ring_attacker_body();
s32 rope_push_steer(Wrestler *w, Wrestler *o, u32 dpad_at);
u16 rope_push_targets(Wrestler *w, Wrestler *o);
s32 rope_push_end(Wrestler *w, Wrestler *o, u16 dpad);
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist);
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, f32 scale, u32 joints);
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 point_at, u32 joints);
void wrestler_set_generic_move(Wrestler *w, s16 move);
void state_0C_ropes_lockup_push_from_ring_attacker();
void state_0D_ropes_lockup_push_from_ring_defender();
void state_19_runner_hop_over();
s32 double_team_slide(Wrestler *w, Wrestler *o, Wrestler *other2, u32 rec, u32 victim_rec);
void state_46_move_follow_up_walk_attacker_body();
s32 move_walk_target(Wrestler *w, Wrestler *o);
void whip_place_runner(Wrestler *w, Wrestler *o);
s32 rope_push_blocked(Wrestler *w, Wrestler *o);
void state_3E_lockup_attacker();
void state_3F_lockup_defender();
void state_40_lockup_struggle_attacker();
void state_41_lockup_struggle_defender();
void state_42_move_attacker();
void state_43_move_defender();
void state_44_strike_exchange_attacker();
void state_45_strike_exchange_defender();
void state_48_catch_whipped_runner_attacker();
void state_49_catch_whipped_runner_defender();
void state_4C_carry_move_attacker();
void state_64_rear_hold_attacker();
void state_67_carry_defender();
void state_6A_double_team_victim();
void state_6C_grapple_from_floor_defender();
void grapple_anim_attacker(Wrestler *w, Wrestler *o);
void state_3E_lockup_attacker_body();
void state_3F_lockup_defender_body();
void state_40_lockup_struggle_attacker_body();
void state_41_lockup_struggle_defender_body();
void state_47_move_follow_up_defender_body();
void state_0A_irish_whip_attacker_body();
void state_0B_irish_whip_runner_body();
s32 whip_target(Wrestler *w, Wrestler *o, s16 dir);
void state_64_rear_hold_attacker_body();
void state_66_carry_attacker_body();
void state_67_carry_defender_body();
void state_4A_chain_move_attacker();
void state_4B_chain_move_defender();
void state_4D_carry_move_defender();
void state_68_double_team_first_attacker();
void state_69_double_team_partner();
void state_6B_grapple_from_floor_attacker();
void state_0D_ropes_lockup_push_from_ring_defender_body();
u32 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, f32 scale, u16 mask, u32 joints);
s32 move_chain_check(Wrestler *w, Wrestler *o);
s16 move_anim_offset(Wrestler *att, Wrestler *def);
void grapple_lock(Wrestler *att, Wrestler *def);
s32 double_team_check(Wrestler *att, Wrestler *def);
void double_team_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind);
s32 grapple_lock_attacker(Wrestler *w, Wrestler *def);
s32 grapple_lock_defender(Wrestler *w, Wrestler *att);
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_out);
s32 grapple_choose_move(Wrestler *att, Wrestler *def, u16 buttons);
s32 grapple_check_reversal(Wrestler *att, Wrestler *def);
void state_65_rear_hold_defender_body();
void state_44_strike_exchange_attacker_body();
void state_45_strike_exchange_defender_body();
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames);
void move_record_unpack(u8 *params, u32 rec);
s32 scripted_slide_step(Wrestler *w, s32 facing);
void move_use_count(Wrestler *w);
void move_use_count_strike_total(Wrestler *w);
void move_stat_count(Wrestler *w, Wrestler *other, s16 category);
s32 strike_combo_input(Wrestler *w, u16 held, u16 pressed, s8 far, u32 input_at);
void strike_combo_meter(Wrestler *w);
s32 strike_combo_hits_left(s16 slot);

// ---- wt_hold.cpp ----
void state_36_ground_hold_defender();
void state_36_ground_hold_defender_body();
void state_35_ground_hold_attacker();
void pin_counts_reset(s8 slot);
void state_35_ground_hold_attacker_body();
void ground_hold_crawl(Wrestler *w, Wrestler *o, u16 held);

// ---- wt_hud.cpp ----
void sprite_pair_bind(u32 sprite, u32 pair);
void hud_count_hide();
void hud_count_show(s16 count);
void hud_countout_number(s16 n);
s32 hud_spirit_value(s8 slot, u32 value, u32 timer);
void hud_countout_hide();
void hud_result_message(u32 cause);
void hud_message_show(s16 kind);
void hud_clock_draw(s16 seconds, s16 minutes);
void hud_message_banner_tick();
void hud_count_show_n(s32 cue);
void hud_rope_break_message();
void hud_near_fall_message();
void hud_count_show_1();
void hud_count_show_6();
s32 wrestler_opponent_slot(s16 slot);
void hud_cue_stub();
void hud_names_init();
void hud_names_free();
void hud_names_show(s16 page);

// ---- wt_hud_bars.cpp ----
void hud_banner_play();
s32 hud_countout_digit_popup(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, f32 x, s16 step, s16 count);
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step);
void hud_intro_banner_start();
s32 hud_popup_slide_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step);
void hud_init(u8 wrestler_count);

// ---- wt_hud_draw.cpp ----
void hud_sprite_set_texture(u32 sprite, s16 texture_file, s16 palette_file, u8 channel);
void hud_text_dl(u32 *dl, u32 item);
void hud_sprite_alloc(u32 sprite);
void hud_node_build(u32 node);
void hud_node_init(u32 node);
void hud_rect_dl(u32 sprite);
void hud_quad_dl(u32 *dl, s16 x0, s16 y0, s16 x1, s16 y1);
void hud_sprite_alloc_b(u32 sprite);
void hud_quad_bind_texture(u32 quad, u32 texture_pair);
void hud_sprite_place(u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r, u8 g, u8 b, u8 a);

// ---- wt_hud_layout.cpp ----
void hud_counts_tick();
void hud_panels_hide();
s32 hud_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, f32 y, s16 step, s16 flag);

// ---- wt_hud_panels.cpp ----
void hud_free_nodes();
void hud_layout();
void hud_draw_all(s16 paused);
void hud_panels_draw();

// ---- wt_ladder.cpp ----
s32 grapple_timer(Wrestler *w, u16 buttons, u16 pressed, s8 stick_pushed, u32 out);

// ---- wt_main_anim_setup.cpp ----
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz);
void vtx_bounds(u32 node, u32 center, u32 max, u32 min);
void model_part_bounds(s16 slot);
f32 angle_wrap_deg(f32 deg);
f32 angle_diff_deg(f32 a, f32 b);
void anim_system_free();
void model_scale_apply(s16 slot);
f32 model_size_scale(s16 slot);
void tlut_channel_to_ia16_alpha(u32 tlut, u8 channel);
void anim_headers_load();

// ---- wt_main_appearance.cpp ----
void match_load_movesets();

// ---- wt_main_arena_fx.cpp ----
void arena_free();

// ---- wt_main_attires.cpp ----
void tex_pal_load(u32 obj, s16 tex_file, s16 pal_file);
void texts_init();
void texts_free();
s32 roster_group_find(s32 id);
u32 roster_record(s32 id);
u32 roster_name_text(s32 roster, u32 costume);
u32 roster_name_text_b(u32 roster, u32 extra);

// ---- wt_main_boot.cpp ----
void heap_free(u32 ptr);
void camera_persp_norm_set(u32 cam, u16 persp_norm);
void node_init(u32 node, s8 type, f32 x, f32 y, f32 z);
void node_attach_display(u32 node, s32 vtx_count);
u32 draw_rec_alloc();
void sched_add_client(u32 client, u32 mq);
void rom_dma(u32 rom, u32 dst, s32 len);
u32 heap_alloc(u32 size);
void sched_client_add(u32 sc, u32 client, u32 mq);
void gfx_thread_init(s32 size);
void camera_viewproj_set(u32 cam, u32 proj, u32 view);
void draw_list_add_unique(u32 node);
u32 sched_frame_count();
u32 node_display_append(u32 node);

// ---- wt_main_cam_material.cpp ----
void gfx_frame_clear(u32 rec_a, u32 rec_b);
void material_dl_build_prim(u32 mat);
void material_dl_build_untextured(u32 mat);
u32 material_dl_build(u32 mat, s16 state_from_caller);
void vec3_set(u32 out, f32 x, f32 y, f32 z);

// ---- wt_main_gfx_audio.cpp ----
void gfx_sync(u32 frame);
void gfx_sync_reset();
void gfx_sync_end();
void lzss_decode(u32 src, u32 dst);
s16 audio_base_volume_get();
s32 music_song_start(s32 song);
void music_stop();
s32 music_seq_state();
void music_volume_set(s8 volume);
void sfx_master_volume_set(s8 value);
void music_volume_apply();

// ---- wt_main_hands_sfx.cpp ----
void sfx_play(s16 id);
s16 wrestler_voice_sound(s16 slot, s16 k);
void sound_release_send(s16 msg);
void voice_init(u32 voice);
void voice_sound_alloc(u32 voice, s32 sound);
void voice_sound_release(u32 voice);
void voice_params_apply(u32 voice);
void voice_play(u32 voice);
void voice_stop(u32 voice);
void sound_voice_setup(u32 voice, s16 sound, u8 volume, u8 pitch);
void crowd_sound_stop_last(s32 value);
void slot_voices_init(s16 slot);
void slot_voices_free(s16 slot);
s16 crowd_reaction_tick();
void crowd_sfx_play(s16 id);
void sfx_play_slot(s16 slot, s16 code);

// ---- wt_main_mesh_tex.cpp ----
void sprite_flip_x(u32 sprite);
void disp_rec_set_verts(u32 rec, u32 verts, s16 count, s16 first);
void node_buffers_free(u32 node, u32 part);
void camera_set_view(u32 cam, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z);
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a);
void node_set_model(u32 node, u32 model);

// ---- wt_main_model_nodes.cpp ----
void limb_shadows_init(u32 nodes, u32 parts);
void limb_shadows_free(u32 nodes, u32 parts);
void limb_shadows_place(u32 nodes, s16 slot, f32 height_a, f32 height_b);

// ---- wt_main_model_tex.cpp ----
void arena_build(s16 wrestler_count, s16 arena);
void torn_mask_apply(s16 slot);

// ---- wt_main_models.cpp ----
void wrestler_model_load(s16 slot, s16 roster_entry, s16 costume, s16 unused, s8 a4, s8 a5, s8 a6);
void wrestler_model_free(s16 slot);
void models_init();
void model_build_nodes(s16 slot);
void model_load_textures(s16 slot, s16 which);
void tex_paint_mask(u32 part, u32 mask, u16 color);
void blood_apply(s16 slot);
void texture_load_bind_s16(u32 part, s16 a1, s16 a2, s16 a3, s32 a4);
void model_nodes_free(s16 slot);
void wrestler_node_modes_pick(u32 nodes, s32 slot);
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z);
s16 costume_count(s32 roster);
s32 costume_variant_count(s32 arg);
void model_load_nop(s16 slot, s8 a1, s8 a2, s8 a3);
void model_reload(s16 slot, s16 roster, s16 costume, s16 a3, s8 a4, s8 a5, s8 a6);
void model_reload_textures(s16 slot, s16 half);
void wrestler_model_update(s16 slot, f32 a, f32 b);

// ---- wt_main_music.cpp ----
s32 music_volume_get();
void rumble_patterns_stop();
void rumble_patterns_update(s16 paused);
void music_update(s16 track, s16 fade);
void rumble_patterns_clear();
void rumble_pattern_set(s8 pad, s8 count, s8 on_time, s8 off_time);

// ---- wt_main_objects_draw.cpp ----
void weapon_models_free();

// ---- wt_main_pads.cpp ----
void pads_read(s32 mode);
void rumble_probe(s32 a0);
void rumble_start(s32 a0);
void rumble_stop(s32 a0);
void pads_read_mask_set(s32 value);
void rumble_reset(s32 mode);

// ---- wt_main_ring.cpp ----
void rope_vertices_init(u32 node);
void rope_shape(u32 vtx, s32 side);
void rope_dl(u32 dl);

// ---- wt_main_ropes.cpp ----
void rope_anim_set(u32 rec, s16 kind, s16 frames, f32 along, f32 out, f32 up);
void ropes_follow_limbs();
void ring_rope_push(s16 kind, s16 side, f32 along);
void ropes_build();
void ropes_tick();
s32 point_in_ring_area(f32 x, f32 z);
void rope_build_side(s32 side);
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height);
void ropes_free();
void rope_side_free(u32 node);
void barrier_update();
s32 view_x_less(u32 a, u32 b);
s32 view_x_less(const f32 *a, const f32 *b);  // the same, host points

// ---- wt_main_scene.cpp ----
void light_set(u32 nodes, u32 pos, u8 a, u8 b);
void node_tree_light(u32 node);
void draw_rec_centre(u32 rec);
void node_recs_centre(u32 node);
void scene_depth_sort(s32 mode);
void mtx_mul(const f32 *a, const f32 *b, f32 *out);

// ---- wt_main_texdl.cpp ----
void match_texts_free();
void hud_image_build(u32 node, u32 image, f32 x, f32 y);
void node_free_buffers(u32 node);
void sprite_free(u32 sprite);
void ptr_pair_free(u32 pair);
void node_bind_model(u32 node, u32 parts, u32 list, s16 index);
void node_bind_model_ex(u32 node, u32 parts, u32 list, s16 index);
void dl_textured_rect(u32 *dl, u32 tex, s32 fmt, s32 siz, s32 width, s32 height, s32 block_w, s32 block_h, s32 s_start, s32 t_start, s32 s_end, s32 t_end, f32 x, f32 y);
void fade_quad_build(u32 node, u8 r, u8 g, u8 b, u8 a);
u32 scenery_object(u32 parts, u32 meshes, u32 palettes, s16 count);
void vtx_set_xy(u32 vtx, s32 x, s32 y, s32 s, s32 t, u8 r, u8 g, u8 b, u8 a);
void scenery_object_free(u32 parts, u32 list, s16 count);
void tex_mirror_x(u32 tex);

// ---- wt_main_text.cpp ----
void text_buf_free(u32 buf);
s32 text_char_find(u32 ch, u32 kind);
u32 glyph_get(u32 ch, u32 kind);
s32 glyph_width(u32 ch, u32 kind);
s32 base36_digit(u8 c);
void text_key_hash(u32 text);
void text_measure(u32 text, u32 kind);
u8 text_color_nibble(s32 x);
s32 glyph_draw(u32 ch, u32 bitmap, s32 x, s32 y, s32 pitch, u32 kind);
u32 big_digit_glyph(s32 n);
s32 big_digit_draw(u32 c, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
s32 charset_index(u8 c, u32 kind);

// ---- wt_main_text_objects.cpp ----
u32 text_create(u32 text, u16 kind);
void text_release(u32 text);
void text_render(u32 text, u32 kind);
u32 text_outline_edge(u32 text, s32 x, s32 y, u32 cur);
u32 number_suffix(u32 flags);
s32 number_pow10(s32 value, u32 flags);
u32 number_format(u32 out, u32 value, u32 flags);
void text_thicken(u32 text);
void text_italic(u32 text, u32 kind);
void text_bold(u32 text);
void text_outline_pass(u32 text);
u32 text_slot_find(u32 text, u32 kind);

// ---- wt_main_textures.cpp ----
u32 *file_read(u32 *info, u16 id, u32 dest);
void mesh_tris_build(u32 part, u32 mesh);
void mesh_verts_build(u32 vtx, u32 mesh);
void mesh_part_load(u32 part, u16 file);
void node_attach_part(u32 node, u32 part, u32 w0, u32 w1, u32 w2);
void texture_load_bind(u32 part, s16 a1, s16 a2);
void sprite_init(u32 sprite);
void mesh_part_load_s16(u32 part, s16 mesh);
void node_sprite_init(u32 node, u32 part, s8 type, f32 x, f32 y, f32 z);
void node_setup_part(u32 node, u32 part, s16 mesh, u32 a3, u32 a4, u32 a5);
void texture_load(u32 part, s16 tex, s16 pal);
void texture_load_bind_scenery(u32 part, s16 tex_file, s16 pal_file);

// ---- wt_match.cpp ----
void match_setup();
void match_draw(s16 paused);
void match_free();
void rng_seed_match(s8 skip);
void match_abort_draw();
void match_tick_stub();
void match_main();
void match_run();
void scripted_cutscene_run();

// ---- wt_math.cpp ----
void point_at_offset(const Vec3 *origin, const Vec3 *offset, s32 angle, Vec3 *out);
s32 abs_i(s32 value);
f32 absf(f32 value);
s32 angle_wrap(s32 angle);
s32 angle_add(s32 a, s32 b);
f32 angle_to_float(s32 angle);
s32 angle_diff(s32 a, s32 b);
s32 vec_xz_angle(f32 x, f32 z);
f32 vec2_len(f32 x, f32 z);
void vec_from_angle(s32 angle, f32 length, Vec3 *out);
s16 ring_zone_of(Vec3 *pos);
f32 sinf_n64(f32 x);
f32 atanf_n64(f32 x);
f32 atan2f_n64(f32 x, f32 z);
f32 cosf_n64(f32 x);
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out);
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out);
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out);
s32 float_to_angle(f32 radians);
void vec_to_polar(f32 x, f32 z, f32 *distance, s32 *angle);
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out);
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out);
void nullsub_12();
void nullsub_13();
s32 xz_within(Vec3 *from, Vec3 *to, f32 radius, void *out);
s32 point_in_reach_xy(Vec3 *from, Vec3 *to, f32 radius, void *out);

// ---- wt_model.cpp ----
void node_tree_update(u32 node);
void mtx_rotate_y(f32 *m, f32 deg);
void model_animate(s16 slot, s16 anim, s16 frame, Vec3 *pos, u32 look, s8 mode);
void model_build_skin(s16 slot);
void model_decode_frame(s16 slot);
u32 anim_decode_joint(u32 src, u32 rot, u32 pos);
void anim_frame_events(s16 slot, s16 frame);
void rope_release(s16 slot, s16 limb);
void rope_attach(s16 slot, s16 limb, s16 side, s16 rope);
void mtx_mul_point(u32 mtx, f32 x, f32 y, f32 z, f32 *out_x, f32 *out_y, f32 *out_z);  // N64 0x80013950
void mtx_mul_point(u32 mtx, f32 x, f32 y, f32 z, u32 out_x, u32 out_y, u32 out_z);  // the same, RDRAM outputs
void file_lookup(u32 *out, u16 id);
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z);
void anim_stream_open(s16 slot, s16 anim);
void model_blend_prev(s16 slot, s16 frame, s8 mode);
void model_decode_frame_interp(s16 slot, s16 a1);
s32 ring_side_draw_mode(s32 index);
void mtx_translate(u32 m, f32 x, f32 y, f32 z);
void mtx_identity(u32 m);
void mtx_identity(f32 *m);  // the same, host matrix
void mtx_scale(f32 *m, f32 x, f32 y, f32 z);
void anim_stream_next(s16 slot);
void ropes_release_all(s16 slot);
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az);

// ---- wt_object.cpp ----
void state_6F_crowd_weapon_grab();
void weapon_mid_point(Wrestler *w, Vec3 *out);
void state_6F_crowd_weapon_grab_body();
void objects_match_init();
void weapon_models_build();
void weapon_model_set(s16 weapon, s16 holder, s16 type, u32 pose);
void weapon_drop(Wrestler *w);
s8 weapon_alloc();
void weapons_draw();
void weapons_update_models();

// ---- wt_pause.cpp ----
void pause_menu_init();
s16 pause_menu_update(s32 player);
s32 pause_menu_backdrop(u32 *dl, s16 opening);
s32 pause_menu_sprites(u32 *dl, s16 mode);

// ---- wt_results.cpp ----
void banner_text_draw(u32 *dl);
void text_layer_build();
void text_layer_draw();
void results_screen(s16 margin);
void results_text_init();
void hud_buffers_free();
void results_text_draw(u32 *dl);
u32 results_name_text(u32 cursor, s16 slot);
void results_screen_layout();

// ---- wt_rng.cpp ----
s16 rand_pool_next();
s16 rng_match();
s32 chance_check(s16 chance);
u32 rng_main();

// ---- wt_run.cpp ----
s32 dpad_to_side(u16 buttons);
s32 dpad_diagonal_quadrant(u16 buttons);
s8 wrestler_probe_contact(Wrestler *w, Vec3 *step);
u32 wrestler_probe_walls(Wrestler *w, u32 joints, Vec3 *step);
void rope_rebound_slide(Wrestler *w);
void state_04_running_rope_rebound();
void state_06_running_r_button_move();
void state_13_slumped_in_corner();
void state_27_settle_after_animation();
s32 run_start(Wrestler *w, u16 buttons, s32 *heading);
s32 run_step(Wrestler *w, u16 buttons, s16 running);
s32 run_collide(Wrestler *w, s16 running);
s32 whip_run_inputs(Wrestler *w, Wrestler *o, u16 pressed);
void apron_settle_on_side(Wrestler *w);
void state_54_drop_down_body();
s16 side_point(const Vec3 *from, s32 angle, Vec3 *out);
void state_03_running();
void state_05_runner_bump();
void state_10_run_into_wall();
void state_74_intro_pose();
void run_inputs(Wrestler *w, Wrestler *o, u16 held, u16 pressed, s8 far);
s32 corner_run_step(Wrestler *w);
s16 dpad_to_side_any(Wrestler *w, u16 dpad);
void state_54_drop_down();
void state_57_running_move_off_the_side();
void state_58_rope_taunt();
void state_63_roll_out_of_ring();
void state_5C_running_flying_move_body();
void state_57_running_move_off_the_side_body();
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_flags, u32 hit_bits);
void anim_end_apply(Wrestler *w);
void anim_end_height(Wrestler *w);
void state_12_run_knockout_fall();
void state_59_apron_dive_move271();
void state_5A_apron_dive_move272();
void state_5C_running_flying_move();
void state_5B_apron_to_ring_move();
s32 run_corner_stop(Wrestler *w, s16 kind);
void state_5B_apron_to_ring_move_body();
void state_74_intro_pose_body();
void state_58_rope_taunt_body();
void state_59_apron_dive_move271_body();
void state_5A_apron_dive_move272_body();
void state_18_ducking_runner();

// ---- wt_stand.cpp ----
void health_regen(Wrestler *w, s16 op);
void state_01_standing();
void state_55_climb_onto();
s32 input_apron_moves(Wrestler *w, Wrestler *o, u16 held, u16 pressed, u16 dpad);
s32 input_l(Wrestler *w, Wrestler *o, u16 held, u32 toward);
s32 input_stick(Wrestler *w, s8 far);
s32 input_crowd_weapon(Wrestler *w, u16 held, u16 pressed, u16 sides);
s32 wrestler_may_act(Wrestler *w);
void wrestler_add_health(Wrestler *w, s16 delta, s16 mode);
void taunt_stir_check(Wrestler *w, Wrestler *o);
void state_08_apron_dodge();
void state_16_taunt();
s32 input_run(Wrestler *w, Wrestler *o, u16 held, f32 dist);
s32 input_r(Wrestler *w, Wrestler *o, u16 held, f32 dist);
s32 input_climb_turnbuckle(Wrestler *w, u16 pressed, u16 held, u16 dpad);
s32 corner_free(Wrestler *w);
s32 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad);
void state_55_climb_onto_body();
s32 stand_flags_update(Wrestler *w);
s32 input_apron_dpad(Wrestler *w, u16 buttons, u16 dpad, s16 mode);
s16 nearest_corner(Wrestler *w, Vec3 *point, s16 kind);
s32 opponent_switch_nearest(Wrestler *w, u16 held, u16 pressed);
void state_00_pre_bell();
s32 input_grapple(Wrestler *w, Wrestler *o, u16 held, u32 toward);
void state_00_pre_bell_body();
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags);
void state_17_special_pose();
void opponent_switch_hook(s8 slot, s8 target);

// ---- wt_strike.cpp ----
u16 relative_facing(Wrestler *a, Wrestler *b);
void state_1A_apron_strike_into_ring();
void state_1D_strike();
void state_2A_off_balance();
void state_2B_flip_downed_opponent_attacker();
void state_39_blocking();
void state_3A_block_hit();
s32 input_cup_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 rec);
void state_15_corner_rebound_strike_body();
s16 apply_damage(Wrestler *w, Wrestler *attacker, Wrestler *defender);
s32 chance_roll(Wrestler *w, Wrestler *o, u16 kind);
void region_add(Wrestler *w, s16 region, s8 delta);
s16 wrestler_health_eff(Wrestler *w);
void wrestler_add_spirit(Wrestler *w, s16 delta);
void state_25_technical_knockout_stagger();
s32 strike_hit_test(Wrestler *w, s16 kind);
s32 move_aftermath_check(Wrestler *att, Wrestler *def, s16 kind);
void state_1D_strike_body();
void state_07_running_shoulder_block();
void state_15_corner_rebound_strike();
void state_1E_strong_strike();
void state_1F_strike_at_runner();
void state_24_knocked_down();
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec);
s32 input_stir(Wrestler *w, Wrestler *o, f32 distance);
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad);
void hit_candidates(Wrestler *w, s16 kind, s8 *out);
void state_07_running_shoulder_block_body();
void state_1A_apron_strike_into_ring_body();
void state_1E_strong_strike_body();
void state_1F_strike_at_runner_body();
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 pressed);
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed);
s16 move_anim_id(Wrestler *w, s16 part);
void wrestler_start_move(Wrestler *w, s8 slot, s16 move);
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left);
void strike_stat_count(Wrestler *att, Wrestler *def);
s32 cover_try(Wrestler *w, Wrestler *o, f32 distance);
s32 input_strike(Wrestler *w, Wrestler *o, u16 held, u32 toward);
s32 block_counter(Wrestler *blocker, Wrestler *att);
void hit_side_check(Wrestler *w, Wrestler *o);
void strike_keep_in_bounds(Wrestler *w);
void state_24_knocked_down_body();
void wrestler_settle_pose(Wrestler *w);
void strike_land(Wrestler *att, Wrestler *def, u32 hit_bits);
void nullsub_20();
void state_21_weapon_swing_light();
void state_26_bleeding_stagger();
void state_23_weapon_ground_attack();
void state_23_weapon_ground_attack_body();
void state_21_weapon_swing_light_body();

// ---- wt_strings.cpp ----
u32 str_copy(u32 to, u32 from);
u32 str_copy_marked(u32 to, u32 from);

// ---- wt_tag.cpp ----
void wrestler_move_pos_to_pelvis(Wrestler *w);
void state_62_walk_to_climb();
void state_70_illegal_man_return();
void state_71_tag_received();
void state_72_tag_out();
void state_73_apron_partner_waiting();
void pair_scripted_place(Wrestler *w, Wrestler *other);
void state_73_apron_partner_waiting_body();
void state_71_tag_received_body();
void tag_in(Wrestler *w);
void state_70_illegal_man_return_body();
s32 pair_slide_step(Wrestler *w, Wrestler *other);
void tag_exchange(Wrestler *w, Wrestler *p, s16 from_top);
void state_02_apron_corner_walk();
void state_62_walk_to_climb_body();
s32 tag_try_partner(Wrestler *w);
void state_72_tag_out_body();
void state_75_eliminated_leave_ring_body();
void tag_in_health_init();
void state_75_eliminated_leave_ring();
void state_76_eliminated_collapse();
s32 apron_enter_try(Wrestler *w);
s32 on_own_corner(Wrestler *w);
s32 tag_reach(s16 side, Wrestler *w, Wrestler *p);

// ---- wt_uncategorized.cpp ----
void stance_turn_anim(Wrestler *w, s32 angle);
u32 str_clear(u32 dest, s32 unused);
void nullsub_14();
void nullsub_15();
void nullsub_16();

// ---- wt_walk.cpp ----
f32 walk_speed(Wrestler *w, Vec3 *out, s16 kind);
u32 walk_step(Wrestler *w, Wrestler *o, u16 buttons, s16 flag, f32 dist);
s32 dpad_dir8(u16 buttons);
s16 wrestler_region_condition(Wrestler *w, s16 region);
s16 anim_pick(Wrestler *w, s16 kind, f32 dist);
s32 aim_at_corner(Wrestler *w, s16 side);
s32 dpad_vs_zone(Wrestler *w, u16 buttons);

// ---- wt_wrestler.cpp ----
s32 pose_lying_set_flags(Wrestler *w);
void wrestler_set_state(Wrestler *w, s32 new_state);
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u64 flags_on_arrive);
void wrestlers_update_all();
void wrestler_tick();
void hits_taken_decay(Wrestler *w, s16 mode);
void weapons_tick();
void tag_rules_check(Wrestler *w);
void wrestler_set_state_now(Wrestler *w, s16 state);
void wrestler_set_state_free(Wrestler *w, s16 state);
void wrestler_set_state_free_now(Wrestler *w, s16 state);
void wrestler_update();
void input_remap(s16 pad, u16 *word);
s16 spirit_update(Wrestler *w, s16 op);
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance);
void wrestler_joints_update();
void joint_radii_init(Wrestler *w);
void out_of_place_timer(Wrestler *w);

// ---- not decompiled yet: declared as the decompiled code calls them ----
void ai_mode_run(s16 mode);  // N64
u32 hud_panel_f32_to_u32(f32 v);  // N64
void mtx_lookat(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz);  // N64 0x8001C020
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out);  // N64 0x800139F0
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);  // N64 0x8001C7B0
f32 sqrtf_n64(f32 x);  // N64 0x80013BF0
u32 virt_to_phys(u32 addr);  // N64 0x80013C00
typedef void (*StateHandler)(); StateHandler state_handler(s32 state);  // N64

}  // namespace wt
