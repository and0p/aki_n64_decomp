// wt_match.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_match.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009B310: sets up the match's scene: graphics thread, frame records, models, wrestler count, camera,
// light, ropes, arena, the four wrestler models, the fade quad, rumble, HUD and text layer.
// Revenge: match_setup (0x80099F70). What differs:
// - The model is loaded straight from the roster word and the costume word 0x80061838 (no func_8002B7E0 profile
//   record, no bank tables, no low-health byte, no hiding of empty slots: empty slots are skipped instead).
// - The light is set by 0x80006934 (Revenge's gfx_frame_clear).
// - The camera block writes start with the pull (no view angle write).
// - weapon_models_build follows arena_build.
// - The fade alpha is passed as its s16 (the callee reads the low byte).
// In order:
// - The graphics thread (480), the frame records (0x80003388, Revenge's func_80002BA0), the model system.
// - The wrestler count 0x800F0438: slots whose roster word is not negative.
// - The camera block (eye 0, 400, 500; target 0, 150, 0), the two camera records 0x800F03D0 / 0x800F03DC, the
//   light position 0x800F0540 (0, 400, 0), the camera flags 0x800F054C = 0, the pull 16, the current and goal
//   camera (0, 400, 400, 0, 0, 0).
// - Ropes, the arena (count, arena byte 0x80062018), the arena props, 0x80010F74 (Revenge's func_80011334).
// - Per present slot: its focus point record (0x800F03E8 + 20 * slot) cleared, the model, the floor snap and
//   node tree, the model pose.
// - The fade node (alpha 255, white), rumble patterns, the HUD (with the low byte of the count), the text layer.
void match_setup() {
    gfx_thread_init(480);
    gfx_frame_clear(A_CAMS, 0x800F03DC);  // misnamed: clears the two camera/frame records (+10 = 1), Revenge's func_80002BA0
    models_init();
    mem_w16(A_WRESTLER_COUNT, 0);  // the wrestler count (s16)
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_s16(A_WRESTLER_COUNT) + 1));
    }
    camera_set(0.0f, 400.0f, 500.0f, 0.0f, 150.0f, 0.0f);
    // The camera block 0x800F0520 (eye) / 0x800F0530 (target), set by camera_set.
    camera_set_view(A_CAMS, mem_f32(A_CAM_VIEW_BLOCK), mem_f32((A_CAM_VIEW_BLOCK + 0x4)), mem_f32((A_CAM_VIEW_BLOCK + 0x8)), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32((A_CAM_VIEW_TARGET + 0x4)), mem_f32((A_CAM_VIEW_TARGET + 0x8)));
    camera_set_view(0x800F03DC, mem_f32(A_CAM_VIEW_BLOCK), mem_f32((A_CAM_VIEW_BLOCK + 0x4)), mem_f32((A_CAM_VIEW_BLOCK + 0x8)), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32((A_CAM_VIEW_TARGET + 0x4)), mem_f32((A_CAM_VIEW_TARGET + 0x8)));
    vec3_set(A_MATCH_LIGHT_POS, 0.0f, 400.0f, 0.0f);  // the match light position (Revenge's gfx_frame_clear)
    mem_w16(A_CAM_REQUEST, 0);       // camera flags / request (s16), read by camera_update
    mem_wf32(A_CAM_PULL, 16.0f);  // the camera pull (Revenge's A_CAM_PULL)
    // The current camera (Revenge's A_CAM_CUR).
    mem_wf32(A_CAM_CUR, 0.0f);
    mem_wf32((A_CAM_CUR + 0x4), 400.0f);
    mem_wf32((A_CAM_CUR + 0x8), 400.0f);
    mem_wf32((A_CAM_CUR + 0xC), 0.0f);
    mem_wf32((A_CAM_CUR + 0x10), 0.0f);
    mem_wf32((A_CAM_CUR + 0x14), 0.0f);
    // The goal camera (Revenge's A_CAM_GOAL).
    mem_wf32(A_CAM_GOAL, 0.0f);
    mem_wf32((A_CAM_GOAL + 0x4), 400.0f);
    mem_wf32((A_CAM_GOAL + 0x8), 400.0f);
    mem_wf32((A_CAM_GOAL + 0xC), 0.0f);
    mem_wf32((A_CAM_GOAL + 0x10), 0.0f);
    mem_wf32((A_CAM_GOAL + 0x14), 0.0f);
    ropes_build();
    arena_build(mem_s16(A_WRESTLER_COUNT), mem_u8(0x80062018));  // the count; 0x80062018: the arena chosen for the match (u8)
    weapon_models_build();
    barrier_update();  // Revenge's func_80011334 (No Mercy's barrier_update) in this place
    for (s32 i = 0; i < 4; i++) {
        s32 roster_word = mem_s32(A_ROSTER_SLOTS + 4 * i);
        s16 slot = (s16)i;
        if (roster_word < 0)
            continue;
        // The slot's camera focus record (Revenge's 0x800F9AA8 + 20 * slot).
        u32 focus_point = A_SLOT_POINTS + 20 * (u32)i;
        mem_wf32(focus_point + 0, 0.0f);
        mem_wf32(focus_point + 4, 0.0f);
        mem_wf32(focus_point + 8, 0.0f);
        mem_wf32(focus_point + 12, 0.0f);
        mem_w32(focus_point + 16, 0);
        u32 nodes = A_MODEL_NODES + 5060 * (u32)i;
        // The costume: the low half of the s32 at 0x80061838 + 4 * slot (read as s16).
        wrestler_model_load(slot, (s16)roster_word, mem_s16(A_SLOT_BANK_IN + 4 * i + 2), 0, 0, 0, 0);
        camera_floor_snap(nodes, focus_point);
        node_tree_update(nodes);
        wrestler_model_update(slot, 90.0f, 0.0f);
    }
    mem_w16(A_FADE_ALPHA, 255);  // the fade alpha (s16)
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);  // the fade node
    // The alpha is passed as its s16; fade_quad_build reads the low byte.
    fade_quad_build(A_FADE_NODE, 255, 255, 255, (u8)mem_s16(A_FADE_ALPHA));
    node_tree_update(A_FADE_NODE);
    rumble_patterns_clear();  // Revenge's rumble_patterns_clear
    hud_init(mem_u8(0x800F0439));  // the low byte of the wrestler count (hud_init stores it at 0x800EFE80)
    text_layer_build();
}

// N64 0x8009B6A8: draws a frame. `paused` is the pause state (0 running).
// Revenge: match_draw (0x8009A374). What differs:
// - A first pass per present slot sets the slot's camera focus point (camera_slot_point_get) and, when the
//   camera flags word 0x800F054C is clear, raises a close-up from the animation's camera class.
// - camera_set_view takes no angle.
// - crowd_anim_step runs when 0x8000E180 returns non-zero, on running frames with frame & 7 == 0.
// - The light slot uses a signed remainder.
// - ropes_tick only while running and weapons_draw always (no HUD-hidden / replay test).
// - No wrestler_models_load_tick.
// In order:
// - Per present slot: its focus point, the animation's camera class; a class outside 8..11 (and not 0) while
//   0x800F054C is 0 sets 0x800F054C = class + 19 | (slot + 1) << 8.
// - The camera, the view for this frame's camera record, 0x80010F74; crowd_anim_step.
// - Per present slot: its shadow nodes, its model, and the light on one of them, rotating with the frame count
//   (frame % count == the slot's place among the present ones).
// - Ropes (running only), weapons, rumble, 0x800022EC(1), the HUD, the results page, gfx_sync; flips the camera
//   record and counts the frame.
void match_draw(s16 paused) {
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) < 0)
            continue;
        camera_slot_point_get(A_SLOT_POINTS + 20 * (u32)i, i);
        s16 cam_class = anim_meta_class((s16)i);
        if (mem_s16(A_CAM_REQUEST) != 0)  // a close-up is already requested
            continue;
        if (cam_class == 0)
            continue;
        if (cam_class < 8 || cam_class >= 12) {
            mem_w16(A_CAM_REQUEST, (u16)(cam_class + 19));
            mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST) | (i + 1) << 8));
        }
    }
    camera_update(paused);
    s32 cam_index = mem_s32(0x800E6788);  // 0 / 1 (Revenge's 0x800E2FA8)
    camera_set_view(A_CAMS + (u32)cam_index * 12, mem_f32(A_CAM_VIEW_BLOCK), mem_f32((A_CAM_VIEW_BLOCK + 0x4)), mem_f32((A_CAM_VIEW_BLOCK + 0x8)),
                    mem_f32(A_CAM_VIEW_TARGET), mem_f32((A_CAM_VIEW_TARGET + 0x4)), mem_f32((A_CAM_VIEW_TARGET + 0x8)));
    barrier_update();  // Revenge's func_80011334 (No Mercy's barrier_update) in this place
    s16 objects_due = crowd_reaction_tick();  // counts 0x80032B68 down (clearing 0x80032B64 at 0) and returns 0x80032B64
    if (objects_due != 0 && paused == pause_result::Running && (mem_u32(0x800E678C) & 7) == 0)  // 0x800E678C: drawn frames
        crowd_anim_step();
    s32 present = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) < 0)
            continue;
        u32 nodes = A_MODEL_NODES + 5060 * (u32)i;
        shadow_nodes_update(nodes, i);
        wrestler_model_update((s16)i, 90.0f, 0.0f);
        // div (signed): the frame count as s32 by the wrestler count (s16).
        // ? the original traps (break) on a count of 0; match_setup counts this slot, so it is not 0 here.
        s32 wrestler_count = mem_s16(A_WRESTLER_COUNT);
        if (present == WT_REM(mem_s32(0x800E678C), wrestler_count))
            light_set(nodes, A_MATCH_LIGHT_POS, mem_u8(A_MATCH_LIGHT_SCALE), mem_u8(A_MATCH_LIGHT_AMBIENT));
        present++;
    }
    if (paused == pause_result::Running)
        ropes_tick();
    weapons_draw();
    rumble_patterns_update((s16)(paused | mem_s16(A_RESULT_SHOWN)));  // 0x800EFE84: s16 HUD word cleared by hud_init (Revenge's A_RESULT_SHOWN)
    scene_depth_sort(1);  // Revenge's func_80001EA8(1) (No Mercy's scene_nodes_sort)
    hud_draw_all(paused);
    results_page_draw();
    gfx_sync(A_CAMS + (u32)mem_s32(0x800E6788) * 12);
    mem_w32(0x800E6788, mem_u32(0x800E6788) ^ 1);
    mem_w32(0x800E678C, mem_u32(0x800E678C) + 1);
}

// N64 0x8009B988: frees the match's scene: gfx_sync_end, the models of the present slots, the weapon models,
// the fade node's buffers, rumble, the arena, the ropes, the animation system and the HUD.
// Revenge: match_free (0x8009A5F4). What differs:
// - Only slots whose roster word is not negative are freed, and no per-slot byte is cleared.
// - arena_free stands where Revenge's crowd_fx_free is.
// - No A_TLUT_GREYSCALE clear.
void match_free() {
    gfx_sync_end();
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) >= 0)
            wrestler_model_free((s16)i);
    }
    weapon_models_free();  // Revenge's func_8001211C in this place
    node_free_buffers(A_FADE_NODE);  // the fade node
    rumble_patterns_stop();
    arena_free();      // Revenge's crowd_fx_free in this place
    ropes_free();  // a0 is not set; World Tour's 0x80010F2C frees the 220-byte rope records at 0x800581F0 itself
    anim_system_free();   // Revenge's func_80008AF0 (No Mercy's anim_system_free): frees the animation stream buffers
    hud_free_nodes();
    match_texts_free();    // Revenge's match_texts_free
}

// N64 0x800A02D4: seeds the match RNG from rng_main: the state, `skip & 15` more rng_main draws thrown away, the
// increment (odd), then the 32-entry pool from rng_match.
// Revenge: rng_seed_match (0x800D4088). The skip count is an s8 argument (masked to its low 4 bits).
void rng_seed_match(s8 skip) {
    mem_w32(A_RNG_MATCH_STATE, rng_main());  // the match RNG state
    for (s16 i = 0; i < (skip & 0xF); i++)
        rng_main();
    mem_w32(A_RNG_MATCH_INC, rng_main() | 1);  // the increment
    for (s16 i = 0; i < 32; i++)
        mem_w16(A_RAND_POOL + 2 * i, (u16)rng_match());
}

// N64 0x800B2158: records an abandoned match: a fall with no winners or losers (four -1 bytes for both), result
// 0x100800, and no results copy (0x800F16F6 = 1).
// Revenge: match_abort_draw (0x800B8C94). match_record_fall takes three arguments (no fourth 1).
void match_abort_draw() {
    s8 none[4];
    for (s16 i = 0; i < 4; i++)
        none[i] = -1;
    match_record_fall(none, none, result_cause::MatchOver | result_cause::Draw);  // match over | draw (match_result.md)
    mem_w16(A_NO_RESULTS, 1);  // results not saved (s16)
}

// N64 0x800B4DC8: empty.
// Revenge: match_tick_stub (0x800BC7C8). No difference found.
void match_tick_stub() {}

// N64 0x80090000: entry of the match overlay.
// - When all four roster slots are empty (< 0): runs scripted_cutscene_run once instead.
// - While at least one of the four roster slots is loaded (>= 0): runs match_run again for as long as the restart
//   flag is set at its end (the flag is cleared before each run).
// Revenge: match_main (0x80090000). What differs:
// - Adds the all-slots-empty test and its scripted_cutscene_run path.
// - The restart flag is an s16 here (sh / lh), a word there.
void match_main() {
    if (mem_s32(A_ROSTER_SLOTS + 0) < 0 && mem_s32(A_ROSTER_SLOTS + 4) < 0 && mem_s32(A_ROSTER_SLOTS + 8) < 0 &&
        mem_s32(A_ROSTER_SLOTS + 12) < 0) {
        scripted_cutscene_run();  // every slot empty
        return;
    }
    do {
        mem_w16(A_MATCH_RESTART, 0);
        match_run();
    } while (mem_s16(A_MATCH_RESTART) != 0);
}

}  // namespace wt
