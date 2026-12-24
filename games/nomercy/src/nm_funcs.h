// Every decompiled function, by file, with the original's names (see games/nomercy/symbols/).
#pragma once
#include "nm_math.h"
#include "nm_state_ids.h"
#include "nm_ai_mode_ids.h"
#include "nm_state.h"

namespace nm {

// Wrestler.anim_player bytes (anim_player_set copies them from the animation's file 703 record).
enum {
    AP_FRAMES = 4,          // frame count (anim_frame_count)
    AP_LOOP = 5,            // record byte 1 bit 7: the animation starts over when it runs out
    AP_END_PLACE = 6,       // where the animation ends: 1 ring, 2 floor, 3 apron, 6 cage wall, 7 on top
    AP_END_POSE = 7,        // the pose class it ends in (anim_pose_class)
    AP_HIT_FROM = 8,        // record byte 3: first frame a strike can hit (strike_hit_test), the strike turns toward the opponent before it
    AP_HOLD_FRAME = 9,      // record byte 4; also the last frame a strike can hit
    AP_ACTIVE_FROM = 0x0E,  // record byte 7: first frame of the active window
    AP_ACTIVE_TO = 0x0F,    // record byte 8: last frame of the active window
    AP_PAIR_FRAME = 0x11,   // record byte 10
    AP_FRAMES_B = 0x14,     // record byte 17: the frame at which the animation counts as ended
    AP_REPLAY_FRAME = 0x1A, // record byte 15 (or the frame count): 15 frames after it a replay may start
};

// A body for the wrestler-against-wrestler push (move_step_collide): an ellipse rx by rz round
// `center`, turned by `angle`.
struct Body {
    f32 rx, ry, rz;
    Vec3 center;
    s32 angle;
};
// One collision candidate: a slot (or 100 + an object), the angle and xz distance to it, its body.
struct Contact {
    s32 slot;
    s32 angle;
    f32 dist;
    Body body;
};
static_assert(sizeof(Contact) == 40, "Contact is the original's 40-byte entry");

// point_120 is joint 0 of the record's joint list, joints[] the rest.
inline Vec3 *wrestler_joint(Wrestler *w, s32 k) { return k == 0 ? &w->point_120 : &w->joints[k - 1]; }
inline const Vec3 *wrestler_joint(const Wrestler *w, s32 k) { return k == 0 ? &w->point_120 : &w->joints[k - 1]; }

typedef void (*StateHandler)(WrestlerCtx *);
StateHandler state_handler(s32 state);  // g_state_handlers (0x80144CF0)

// ---- host side (nm_host.cpp): presentation and ROM access ----
void host_hud(const char *what, s32 a, s32 b);       // HUD calls (ignored by the oracle)
void host_model_visible(s32 slot, s32 visible);     // wrestler_model_visible (0x800159FC), rendering
void host_texture_stamp(s32 slot, s32 obj);         // texture_stamp_by_class (0x8001A7B0), rendering
u32 host_text_create(u32 str, s32 size);             // text_create (0x80009F6C): a text's handle (0: none)
void host_text_release(u32 text);                    // text_release (0x8000A1BC)
void host_sfx(s32 id);                               // sfx_play (0x800173C0)
void host_sfx_slot(s32 slot, s32 id);                // sfx_play_slot (0x80017780)
void host_rom_read(u32 rom_addr, u8 *dst, u32 n);   // the PI DMA of anim_stream_fetch (0x80011340)
void host_rope_push(s32 kind, s32 side, f32 along);  // ring_rope_push (0x800225BC), rendering
void host_anim_event_special(s32 slot, s32 kind);   // anim_event_special (0x800172D4), rendering
void set_unported_hook(void (*hook)(const char *func, const char *what));

// ---- nm_rng.cpp ----
u32 rng_main();
s32 rng_match();
s32 rand_pool_next();
s32 chance_check(s32 n);

// ---- nm_frame.cpp ----
void clock_init(s32 *p, s32 a, s32 b);
s32 clock_tick(s32 *c, s32 frames_per_second);
s32 any_wrestler_leaving_area();
s32 run_in_try(s32 slot, s32 side);
void run_in_check();
void pin_count_reset(s32 slot);
void referee_count_tick();
void damage_history_tick();
s32 match_clock_tick();
s32 countout_tick(s32 op);
s32 match_result(u32 code, s32 arg);
s32 match_end(u32 cause);
s32 result_stats_record(const s32 *winners, const s32 *losers, u32 code);
s32 elimination_record(s32 slot);
s32 wrestler_out_ends_match(s32 slot);
void match_record_fall(const s32 *winners, const s32 *losers, u32 code, s32 record_stats);
s32 match_end_start(s32 winner, s32 loser, u32 code);
s32 match_events();
void match_tick();
s32 match_area_exit_running();
s32 match_hud_hidden();
s32 replay_new_frame();

// ---- nm_hud.cpp ----
// What hud_text takes (the original's 24-byte stack record): a place, anchors, scales and a colour.
struct HudTextStyle {
    s16 x, y;
    f32 anchor_x, anchor_y, scale_x, scale_y;
    u8 r, g, b, a;
};
void hud_message_show(u32 message);
void hud_text(u32 node, u32 sprite, const HudTextStyle *st);
void sprite_pair_bind(u32 node, u32 pair);
void name_text_build(s32 slot);
void name_text_load(s32 slot);
s32 wrestler_opponent_slot(s32 slot);
u16 slots_in_state_c4();
u16 slots_in_use();
u16 slots_beaten();
u16 slots_on_cage_wall();
s32 cage_wall_climber_near();
u16 wrestlers_status_bits();
s32 wrestler_health_low(s32 slot);
u8 team_status_bits();
s32 slot_stat(s32 slot);
s32 falls_total();
s32 falls_left(s32 slot);
s32 hud_spirit_value(s32 slot, u32 value, u32 timer);
s32 is_special(s32 slot);

// ---- nm_ai.cpp ----
void ai_set_mode(s32 mode);
void ai_set_mode_now(s32 mode);
u16 ai_pick_dpad(u32 table);
s32 illegal_man_may_be_in_ring(s32 slot);
void ai_mode_28_do_nothing();
void ai_mode_93_do_nothing();
void ai_mode_137_do_nothing();
void ai_mode_140_do_nothing();
void ai_mode_142_do_nothing();

// ---- nm_wrestler.cpp ----
void wrestler_set_state(Wrestler *w, s32 state);
void wrestler_set_state_now(Wrestler *w, s32 state);
void wrestler_unpair(Wrestler *w);
void wrestler_set_state_free(Wrestler *w, s32 state);
void wrestler_set_state_free_now(Wrestler *w, s32 state);
s32 wrestler_turn_toward(Wrestler *w, s32 angle, s32 step, u16 flag);
s32 pose_lying(const Wrestler *w);
s32 pose_lying_set_flags(Wrestler *w);
void anim_end_location(Wrestler *w);
void input_remap(s32 pad, u16 *word);
void input_history_push(s32 slot);
s32 match_play_stopped();
void airborne_fall_step(Wrestler *w);
void hits_taken_decay(Wrestler *w, s32 op);
s32 spirit_update(Wrestler *w, s32 op);
void out_of_place_timer(Wrestler *w);
void tag_rules_check(Wrestler *w);
void hit_flash(Wrestler *w, s32 op);
void run_in_fresh_clear(Wrestler *w);
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op);
void state_move_step(WrestlerCtx *ctx, s32 step_from, s32 kind, u32 flags);
void state_move_step_auto(WrestlerCtx *ctx);
void wrestler_update(s32 slot);
void wrestler_tick(s32 slot);
void wrestlers_update_all(s32 op);
void wrestler_joints_update();
void finisher_mode_end(Wrestler *w, u32 bits);

// ---- nm_anim.cpp ----
s32 anim_frame_count(s32 anim);
s32 anim_pose_class(s32 anim);
void anim_player_set(u8 *p, s16 anim);
void wrestler_anim_invalidate(Wrestler *w);
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode);
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode);
void model_pose_in_place(Wrestler *w, Vec3 *lean, s32 mode);
s32 head_look_update(s32 slot, Vec3 *lean);
void wrestlers_animate();

// ---- nm_strike.cpp ----
s32 angle_to_side(s32 angle);
void input_history_clear(s32 slot);
void input_press_kind(s32 slot, u8 *out);
void wrestler_start_move(Wrestler *w, s32 from, s32 move);
void wrestler_set_generic_move(Wrestler *w, s32 move);
s32 move_anim_id(const Wrestler *w, s32 part);
void wrestler_set_step(Wrestler *w, s32 step);
void hit_move_copy(const Wrestler *src, Wrestler *dst);
void pair_link_clear_others(const Wrestler *w);
void wrestler_pair_set_state(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
void wrestler_pair_set_state_move(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
s32 wrestler_health_eff(const Wrestler *w);
void wrestler_add_spirit(Wrestler *w, s32 n);
void spirit_exchange(Wrestler *att, Wrestler *def, const Wrestler *rec);
void damage_history_add(Wrestler *w, s32 damage, s32 mode);
void region_add(Wrestler *w, s32 region, f32 d);
s32 apply_damage(Wrestler *w, Wrestler *d);
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind);
void stats_count(const Wrestler *w, const Wrestler *d, s32 kind);
void strike_dq_check(Wrestler *w, const Wrestler *d);
void relative_facing(const Wrestler *w, Wrestler *d, s32 no_reversal);
void relative_side(Wrestler *w, const Wrestler *other);
s32 strike_reaction_anim(const Wrestler *w, s32 fallback);
s32 strike_counter_check(Wrestler *d, Wrestler *w);
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how);
void hit_candidates(const Wrestler *w, s32 obj, s32 kind, s32 *out);
s32 strike_hit_test(Wrestler *w, s32 obj, s32 kind);
void strike_land(Wrestler *w, s32 target, u32 flags);
void strike_keep_in_bounds(Wrestler *w);
void strike_slide(Wrestler *w);
s32 body_in_reach(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode);
s32 lying_anim_check(const Wrestler *w, s32 *angle);
void apron_strike_start(WrestlerCtx *ctx);
s32 input_b(WrestlerCtx *ctx);
s32 input_r(WrestlerCtx *ctx);
s32 input_l(WrestlerCtx *ctx);
s32 input_run(WrestlerCtx *ctx);
s32 input_stick(WrestlerCtx *ctx);
s32 input_a(WrestlerCtx *ctx);
s32 input_c_left_held(WrestlerCtx *ctx);
s32 dpad_side(u16 buttons);
void taunt_hold_opponent(WrestlerCtx *ctx);
s32 apron_line_snap(Wrestler *w);
void taunt_stir_check(Wrestler *w, Wrestler *o);
s32 zone_landing_sound(u32 zone);
void apron_line_pos(const Wrestler *w, Vec3 *out);
s32 knockdown_dir_from_zone(Wrestler *w);
void wrestler_settle_pose(Wrestler *w);

// ---- nm_grapple.cpp ----
u16 relative_position(const Wrestler *w, const Wrestler *other);
void slide_vector(Wrestler *w, const Vec3 *from, const Vec3 *to, s32 frames);
s32 lockup_time_limit(const Wrestler *w, const Wrestler *other);
u16 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints);
u16 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, Vec3 *pts3, u32 joints);
u16 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints);
s32 cover_side_pick(const Wrestler *rec, s32 angle);
s32 ground_approach_plan(WrestlerCtx *ctx, const Vec3 *target, s32 advance);
u16 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints);
void grapple_anim_attacker(Wrestler *w, Wrestler *other);
void grapple_defender_anim(Wrestler *w, Wrestler *att);
s32 lockup_slide_in(WrestlerCtx *ctx);
s32 lockup_slide_in_defender(Wrestler *w, const Wrestler *att);
void grapple_walk(WrestlerCtx *ctx, u32 pair);
s32 grapple_timer(WrestlerCtx *ctx);
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed);
s32 lockup_input(WrestlerCtx *ctx);
s32 grapple_double_team_check(Wrestler *att, Wrestler *def);
s32 grapple_attempt_double(WrestlerCtx *ctx);
s32 grapple_attempt_from_floor(WrestlerCtx *ctx);
void grapple_start_pair(Wrestler *att, Wrestler *def);
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def);
s32 grapple_attempt_target(Wrestler *w);
void grapple_attempt_start_anim(WrestlerCtx *ctx);

u16 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask);
s32 move_follow_up(WrestlerCtx *ctx);
void move_table_break(Wrestler *w);
void object_spawn_for_move(Wrestler *w, Wrestler *other, s32 mode);
void move_texture_stamp(Wrestler *w, Wrestler *other);
s32 move_chain_check(WrestlerCtx *ctx);
s32 move_allowed(const Wrestler *w, const Wrestler *opp, s32 move);
s32 lockup_place_move(WrestlerCtx *ctx);

// ---- nm_tag.cpp ----
s32 wrestler_slide_b(Wrestler *w, f32 scale);
void pair_scripted_place(Wrestler *w, Wrestler *other, u16 dpad = 0);
s32 pair_slide_step(Wrestler *w, Wrestler *other);
void wrestler_move_pos_to_pelvis(Wrestler *w);
void place_from_zone(Wrestler *w, s32 frames, s32 angle, f32 dist);
s32 apron_side_ok(const Wrestler *w);
s32 dist_between(const Wrestler *a, const Wrestler *b);
void tag_exchange(Wrestler *a, Wrestler *b, s32 at_step2);
s32 tag_try_partner(WrestlerCtx *ctx);
s32 climb_place_free(s32 side);
void place_from_zone_pair(Wrestler *w, Wrestler *other);
void turnbuckle_check(WrestlerCtx *ctx, s32 moving);
s32 special_move_kind(Wrestler *w, Wrestler *o, s32 kind);
void aerial_push_apart(Wrestler *w, s32 always);
void aerial_step(Wrestler *w, Wrestler *o, s32 aim);
void special_move_land(Wrestler *w);
s32 apron_partner_start(Wrestler *w);
void partner_in_move(Wrestler *w);
s32 dpad_to_side(u16 buttons);
void tag_in(Wrestler *w);
s32 may_stay_inside(const Wrestler *w);
s32 walk_to_angle(WrestlerCtx *ctx, s32 angle);
s32 tag_may_be_in_ring(Wrestler *w);
s32 input_tag(WrestlerCtx *ctx);

// ---- nm_hold.cpp ----
void hud_bell_message_set(s32 kind, s32 count);
void fall_count_add(Wrestler *w, s32 slot);
void ground_hold_crawl(Wrestler *held, Wrestler *holder, u16 buttons);

// ---- nm_down.cpp ----
s32 escape_time(Wrestler *w, Wrestler *other, s32 op);
s32 mash_count(Wrestler *w, u16 pressed, s32 op);
s32 recover_tick(Wrestler *w, u16 pressed);
s32 down_count_allowed(const Wrestler *w);
s32 wait_for_diver(const Wrestler *w);
void lying_anim_settle(Wrestler *w);
s32 get_up_anim(const Wrestler *w);
void get_up_finish(WrestlerCtx *ctx);
s32 damage_history_ratio(const Wrestler *w, s32 *hits, s32 *ratio);
s32 anim_event_frame(s16 anim, s32 kind);
void wrestler_pair_set_state_now(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b);
s32 input_c_left(WrestlerCtx *ctx);
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held);

// ---- nm_model.cpp (main segment: the model posing) ----
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 facing, const Vec3 *lean, s8 mode, s32 tilt_a,
                   s32 tilt_b);
void mtx_identity(f32 *m);                                              // 0x80038820 (guMtxIdentF)
void mtx_translate(f32 *m, f32 x, f32 y, f32 z);                       // 0x80038AC0 (guTranslateF)
void mtx_scale(f32 *m, f32 x, f32 y, f32 z);                           // 0x80038A00 (guScaleF)
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z);                 // 0x80010FC4
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az);                 // 0x80010E50
void mtx_rotate_xyz_b(f32 *m, f32 ax, f32 ay, f32 az);                 // 0x80036140
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);  // 0x80038B20 (guMtxXFMF)
// The same routines on matrices in N64 RAM (the host routine on a copy, written back).
void mtx_identity(u32 m);
void mtx_mul(u32 a, u32 b, u32 out);                                   // out may be a or b, as in the original
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
void mtx_translate(u32 m, f32 x, f32 y, f32 z);
void mtx_set_translation(u32 m, f32 x, f32 y, f32 z);
void mtx_rotate_joint(u32 m, f32 ax, f32 ay, f32 az);
void node_tree_update(u32 node);                                       // 0x80002268 on a tree of nodes in N64 RAM
void anim_stream_fetch(s32 slot, s32 pri);                            // 0x80011340
void anim_stream_advance(s32 slot);                                    // 0x80012B24
void ropes_release_all(s32 slot);                                      // 0x80013EB0
unsigned long long bits_read(u32 data, s32 n, s32 go);                 // 0x80006154: top bit first; go 0 restarts
void mtx_rotate_y(f32 *m, f32 deg);
void mtx_mul(const f32 *a, const f32 *b, f32 *out);
f32 absf_b(f32 x);
void file_lookup(u32 *out, u16 id);

// ---- nm_ladder.cpp (main-segment helpers it holds) ----
void ring_steps_hide(s32 group);                                      // 0x8001B1D8: sets the hide bit of a group's 3 nodes
void effect_group_show(s32 group);                                     // 0x8001F264: sets the hide bit of a group's 5 nodes

// ---- nm_bounds.cpp ----
f32 plane_distance(const Vec3 *origin, const Vec3 *n, const Vec3 *p);
f32 vec_cos_angle(const Vec3 *a, const Vec3 *b);
s32 quad_contains_point(u32 wall, const Vec3 *p);
s32 segment_hit(const Vec3 *from, const Vec3 *to, u32 wall, Vec3 *push, f32 *dist, s32 kind);
u16 move_hits_segment(Wrestler *w, const Vec3 *move);
s32 sphere_touches_wall(u32 wall, const Vec3 *center, f32 radius, f32 *depth);
u16 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, Vec3 *pts3, Vec3 *pt,
                   u16 mask, u32 joints, s32 apply);
u16 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints);
f32 segment_distance(const Vec3 *a, const Vec3 *b, f32 out[9]);
f32 body_radius_toward(Body *b, const Vec3 *point);
void lying_body_axis(Wrestler *w, Body *out);
void move_step_collide(Wrestler *w, Contact entries[11]);
s32 wrestler_push_apart(Wrestler *w, Wrestler *other, f32 scale, u32 mask, s32 exclude, s32 mode);
s32 wrestler_push_apart_window(Wrestler *w, Wrestler *other, f32 scale, u32 mask);
s32 wrestler_slide(Wrestler *w, f32 scale);
void wrestler_translate(Wrestler *w, const Vec3 *d);
void plane_normal(const Vec3 *a, const Vec3 *b, const Vec3 *c, Vec3 *out);  // nm_ladder.cpp
s32 wrestler_probe_contact(Wrestler *w, const Vec3 *d, s32 exclude);

// ---- nm_walk.cpp ----
f32 wrestler_region_condition(const Wrestler *w, s32 region);
f32 walk_speed(Wrestler *w, u32 flags);
s32 dpad_dir8(u16 buttons);
s32 side_input_check(const Wrestler *w, u16 dpad);
s32 walk_anim_starting(const Wrestler *w);
s32 anim_style_variant(const Wrestler *w);
s32 weapon_anim_family(const Wrestler *w, s32 carry);
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle);
s32 object_sfx(s32 slot, s32 obj, s32 kind);
void object_underfoot(Wrestler *w);
u16 walk_step(WrestlerCtx *ctx, u16 buttons, s32 flags);

// ---- nm_stand.cpp ----
s32 wrestler_may_act(const Wrestler *w);
s32 stand_flags_update(Wrestler *w);
s32 illegal_check(Wrestler *w);
void tag_reach_flags_update(Wrestler *w);
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode);
void health_regen(Wrestler *w, s32 op);
void weapon_release(Wrestler *w, s32 how);

// ---- nm_object.cpp ----
// What object_model_update reads and writes back: a position and four angles (x, y, z, yaw).
struct ObjectPose {
    Vec3 pos;
    s32 angle[4];
};
void object_model_update(s32 obj, s32 holder, s32 type, ObjectPose *io);
void object_pose_in_place(s32 obj);
void object_clear(s32 obj);
void objects_probe_points();
s32 object_free_slot();
s32 weapon_type_allowed(s32 type);
s32 weapon_pick_type(Wrestler *w, s32 how);
s32 object_hit_check(s32 obj);
f32 weapon_mid_point(const Wrestler *w, s32 obj, Vec3 *out);
MoveRecord move_record_at(u32 a);
void object_fly(s32 obj, Vec3 *out);
void ladder_object_update(s32 obj);
s32 finisher_full_spirit_roll(const Wrestler *w);
void object_hand_over(Wrestler *w, Wrestler *from);
Vec3 ladder_point(u32 obj_addr, f32 x, f32 z);
void object_contact_faces(s32 obj, u32 out);
s32 object_at_point(const Vec3 *p, f32 radius);
void object_set_motion(s32 obj, s32 kind, const Vec3 *dir);
void ladder_hinge_start(s32 fold, s32 frames);
s32 ladder_pose(Wrestler *w);
f32 arena_area_lookup(f32 x, f32 z, u32 *area);
u16 wall_push_mask(const Vec3 *n);
s32 may_leave_ring(Wrestler *w);
s32 climb_check(const Wrestler *w, const Wrestler *o);
s32 whip_direction(WrestlerCtx *ctx);
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o);
s32 dpad_diagonal_quadrant(u16 buttons);
s32 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale);
s32 opponent_switch_nearest(Wrestler *w, u16 pressed);
s32 nearest_corner(const Vec3 *p, s32 kind);
s32 corner_free(const Wrestler *w);
s32 input_weapon_grab(WrestlerCtx *ctx);
s32 may_act_b(const Wrestler *w);

// ---- nm_run.cpp ----
s32 move_event(WrestlerCtx *ctx, u32 bits);
void anim_end_apply(Wrestler *w);
void anim_end_height(Wrestler *w);

// ---- nm_replay_rec.cpp ----
void replay_record();

// ---- called from the frame: the CPU and the objects ----
void ai_update(s8 slot);
void ai_globals_import();  // the AI globals from RDRAM (nm_fncall)
void objects_update();
void objects_cleanup();
void objects_wrestler_contact();

// Functions shared across the match files; many are not yet validated (see STATUS.md and each symbol entry's `validated` key).
s32 angle_dir8_back(s32 angle);
s32 side_point(const Vec3 *p, s32 angle, Vec3 *out);
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing);
void blood_stamp_apply(s32 slot);
void wrestlers_knock_off_apron(Wrestler *w, u32 bits);
void floor_grapple_anim(WrestlerCtx *ctx);
s32 rope_push_blocked(Wrestler *w, Wrestler *o);
void wrestler_bbox(Wrestler *w);
s32 area_change(Wrestler *a, Wrestler *b);
void arena_zones_swap(s32 place);
void slot_load_b(s32 slot, u32 data);
void wrestler_data_unpack(u32 rec, u32 data);
void wrestler_model_visible(s32 slot, s32 visible);
s32 wrestler_model_set_costume(s32 slot, s32 name, s32 costume);
void ai_state_init(s32 slot);
void objects_match_init(s32 pose);
void wrestler_set_size(Wrestler *w, s32 name, s32 bank);
void wrestler_reset(s32 slot, s32 roster, s32 run_in);
void wrestler_start_place(Wrestler *w);
f32 arena_ramp_height(s32 slot);
s32 move_metrics_measure(s32 slot);
void moveset_unpack(s32 slot, u32 data, u32 attrs);
void match_buffers_reset();
void match_frame_extras();
void match_init_wrestlers();

}  // namespace nm
