// rv_match.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_match.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80090000: the match. Runs match_run (start, frame loop, end) again for as long as the restart flag
// 0x800F99B0 is set at the end; the flag is cleared before each run.
// No Mercy: match_main (0x800D9960). No difference found (the loop body is match_run in both).
void match_main() {
    do {
        mem_w32(A_MATCH_RESTART, 0);  // the restart flag (No Mercy's A_MATCH_RESTART)
        match_run();
    } while (mem_u32(A_MATCH_RESTART) != 0);
}

// N64 0x80099F70: sets up the match's scene.
// No Mercy: match_setup (0x800E1980).
// - Takes no argument: the arena is the byte 0x8007FC10, passed to ring_build with the wrestler count.
// - The camera records are 12 bytes apart (8 there).
// - No A_TLUT_GREYSCALE clear, no lights_init, no music word.
// - The camera block is set by camera_set (No Mercy's camera_set, here a separate overlay function taking the six
//   floats).
// - The model bank comes from the s32 table 0x8007E930 into the s16 table 0x8007DFA8, and wrestler_model_load takes
//   five bytes of the record attire_record_get(name, bank) returns.
// - The fade quad is always white, and there is no camera-mode / replay-off tail.
// - The graphics thread (480), the frame records, the model system; the wrestler count from the roster.
// - The camera block (eye 0, 400, -500; target 0, 150, 0), the two camera records, the light (0, 400, 0), the
//   view angle 0, the camera request 0, the current and goal camera (0, 400, 400, 0, 0, 0), the pull 16.
// - Ropes, the arena, barrier_update (No Mercy's barrier_update in this place).
// - Per slot: the bank, the five words at 0x800F9AA8 + 20 * slot, the model, the floor snap and node tree, the
//   model pose, the slot's 0x800706A0 byte; a slot with roster < 0 is hidden.
// - The fade node (alpha 255, white), rumble patterns, match_hud_init (No Mercy's hud_init), the text layer.
void match_setup() {
    gfx_thread_init(480);  // the asm sets a0 = 480; Revenge's gfx_thread_init never reads a0
    gfx_frame_clear(A_CAMS, A_CAMS + 12);  // No Mercy's gfx_frame_clear
    anim_system_init();
    mem_w16(A_WRESTLER_COUNT, 0);
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_u16(A_WRESTLER_COUNT) + 1));
    }
    // The camera block: eye 0x800EB37C (z negated), target A_CAM_VIEW_TARGET (z negated).
    camera_set(0.0f, 400.0f, 500.0f, 0.0f, 150.0f, 0.0f);
    camera_set_view(A_CAMS, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(0x800EB380), mem_f32(0x800EB384), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    camera_set_view(A_CAMS + 12, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(0x800EB380), mem_f32(0x800EB384), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    vec3_set(A_MATCH_LIGHT_POS, 0.0f, 400.0f, 0.0f);  // the match light position (No Mercy's A_MATCH_LIGHT_POS)
    mem_wf32(A_CAM_ROLL, 0.0f);
    mem_w16(A_CAM_REQUEST, 0);
    mem_wf32(A_CAM_CUR, 0.0f);
    mem_wf32(A_CAM_CUR + 0x4, 400.0f);
    mem_wf32(A_CAM_CUR + 0x8, 400.0f);
    mem_wf32(A_CAM_CUR + 0xC, 0.0f);
    mem_wf32(A_CAM_CUR + 0x10, 0.0f);
    mem_wf32(A_CAM_CUR + 0x14, 0.0f);
    mem_wf32(A_CAM_GOAL, 0.0f);
    mem_wf32(A_CAM_GOAL + 0x4, 400.0f);
    mem_wf32(A_CAM_GOAL + 0x8, 400.0f);
    mem_wf32(A_CAM_GOAL + 0xC, 0.0f);
    mem_wf32(A_CAM_GOAL + 0x10, 0.0f);
    mem_wf32(A_CAM_GOAL + 0x14, 0.0f);
    mem_wf32(A_CAM_PULL, 16.0f);
    ropes_build();
    ring_build(mem_s16(A_WRESTLER_COUNT), mem_u8(A_MATCH_ARENA));  // 0x8007FC10: the arena (u8)
    arena_props_build();
    barrier_update();  // No Mercy's barrier_update in this place
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(A_SLOT_ROSTER + 2 * i) > 0) {
            name = mem_u16(A_SLOT_ROSTER + 2 * i);
            // 0x8007E930: s32 per slot (No Mercy's A_SLOT_BANK); 0x8007DFA8: s16 per slot (No Mercy's A_MODEL_BANK).
            u32 bank = mem_u32(A_SLOT_BANK_IN + 4 * i);
            mem_w16(A_SLOT_BANK + 2 * i, (u16)bank);
            if ((s16)bank < 0)
                mem_w16(A_SLOT_BANK + 2 * i, 0);
        } else {
            name = 1;
            mem_w16(A_SLOT_BANK + 2 * i, 0);
        }
        // 0x800F9AA8: five words per slot (No Mercy's A_SLOT_POINTS).
        for (u32 k = 0; k < 5; k++)
            mem_w32(A_SLOT_POINTS + 20 * i + 4 * k, 0);
        s32 slot = (s16)i;
        u32 profile = attire_record_get((s16)name, mem_s16(A_SLOT_BANK + 2 * i));  // a record address; bytes 36-40 read
        wrestler_model_load(slot, (s16)name, mem_u8(profile + 37), mem_u8(profile + 36), mem_s8(profile + 38),
                            mem_s8(profile + 39), mem_s8(profile + 40));
        u32 nodes = A_MODEL_NODES + 5060 * i;
        camera_floor_snap(nodes, A_SLOT_POINTS + 20 * i);
        node_tree_update(nodes);  // No Mercy's node_tree_update
        wrestler_model_update(slot, 90.0f, 0.0f);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);  // the slot's byte (No Mercy's A_SLOT_LOW_HEALTH)
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(A_FADE_ALPHA, 255);
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);
    fade_quad_build(A_FADE_NODE, 255, 255, 255, mem_u8(A_FADE_ALPHA + 1));
    node_tree_update(A_FADE_NODE);  // No Mercy's node_tree_update
    rumble_patterns_clear();
    match_hud_init();  // No Mercy's hud_init; the original passes the low byte of A_WRESTLER_COUNT, which the callee never reads
    text_layer_build();
}

// N64 0x8009A374: draws a frame. `paused` is the pause state.
// No Mercy: match_draw (0x800E1E60).
// - No HUD-hidden byte written; camera records 12 bytes apart.
// - The "arena tick" is crowd_animate, run only on every 16th frame while not paused.
// - No ramp lift (the model is always posed with 0).
// - ropes_tick then objects_draw stand where objects_draw is; no scene_depth_update / scene_draw.
// - gfx_sync comes before wrestler_models_load_tick.
// - The camera, the view build for this frame's camera record (the view angle in radians, eye and target),
//   barrier_update; crowd_animate on running frames with frame & 15 == 0.
// - Per slot with a roster entry: its shadow nodes, its model, and the light on one of them, rotating with the
//   frame count (frame % count == the slot's place among the present ones).
// - Unless paused: ropes and weapons, when the HUD is not hidden or a replay shows a new frame.
// - Rumble, scene_depth_sort(1), the HUD, the results page, gfx_sync, the model loading step; flips the camera
//   record and counts the frame.
void match_draw(s32 paused) {
    s32 pause_state = (s16)paused;
    camera_update(pause_state);
    s32 cam_index = mem_s32(0x800E2FA8);  // 0 / 1 (No Mercy's A_CAM_INDEX)
    f32 angle = (f32)((f64)mem_f32(A_CAM_ROLL) * mem_f64(0x800E4160));  // pi / 180 (double)
    camera_view_build(A_CAMS + (u32)cam_index * 12, angle, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(0x800EB380), mem_f32(0x800EB384),
                  mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    barrier_update();  // No Mercy's barrier_update in this place
    if (pause_state == pause_result::Running) {
        if ((mem_u32(0x800E2FAC) & 0xF) == 0)  // 0x800E2FAC: drawn frames (No Mercy's A_FRAME_COUNT)
            crowd_animate();
    }
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        s32 slot = (s16)i;
        wrestler_node_modes_pick(slot);
        wrestler_model_update(slot, 90.0f, 0.0f);
        // divu: the frame count and the slot count (sign-extended s16) divide unsigned.
        // The original runs `break 7` (a trap) when the count is 0, as RV_REMU does; match_setup counts this slot, so it is not 0 here.
        u32 count = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (RV_REMU(mem_u32(0x800E2FAC), count) == present)
            light_set(A_MODEL_NODES + 5060 * i, A_MATCH_LIGHT_POS, mem_u8(0x800E2FA6), mem_u8(0x800E2FA7));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if ((u8)match_hud_hidden() == 0 || (u8)replay_new_frame() != 0) {
            ropes_tick();
            objects_draw();
        }
    }
    rumble_patterns_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));
    scene_depth_sort(1);  // No Mercy's scene_nodes_sort(1) in this place
    hud_draw_all(pause_state);
    results_page_draw();
    gfx_sync(A_CAMS + (u32)mem_s32(0x800E2FA8) * 12);
    wrestler_models_load_tick();
    mem_w32(0x800E2FA8, mem_u32(0x800E2FA8) ^ 1);
    mem_w32(0x800E2FAC, mem_u32(0x800E2FAC) + 1);
}

// N64 0x8009A5F4: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x800706A0 bytes), then
// eight main-segment frees, and clears A_TLUT_GREYSCALE.
// No Mercy: match_free (0x800E2110). One call (object_models_free) before node_free_buffers where No Mercy has two
// (arena_props_free, weapon_models_free), and one more after rumble_patterns_stop (ring_free, ropes_free,
// anim_system_free where No Mercy has arena_free, anim_system_free).
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        wrestler_model_free((s16)i);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);  // No Mercy's A_SLOT_LOW_HEALTH
    }
    object_models_free();
    node_free_buffers(A_FADE_NODE);
    rumble_patterns_stop();
    ring_free();
    ropes_free();  // a0 is not set; Revenge's 0x80011264 ignores it (heap_free of four 220-byte records' +12/+16)
    anim_system_free();   // No Mercy's anim_system_free in this place
    hud_free_nodes();
    match_texts_free();  // a0 is not set; Revenge's 0x800984C8 ignores it (frees 0x800EB18C[3] and match texts; No Mercy's match_texts_free)
    mem_w16(A_TLUT_GREYSCALE, 0);
}

// N64 0x800B8C94: records an abandoned match: a fall with no winners or losers (four -1 bytes for both), cause
// 0x100800, with the stats; and no results copy (0x800EB472 = 1).
// No Mercy: match_abort_draw (0x80116328). The lists are bytes; the cause is Revenge's 0x100800; the no-results
// word is an s16 here.
void match_abort_draw() {
    s8 none[4];
    for (s16 i = 0; i < 4; i++)
        none[i] = -1;
    match_record_fall(none, none, result_cause::MatchOver | result_cause::Draw, 1);
    mem_w16(A_NO_RESULTS, 1);  // no-results word (No Mercy's A_NO_RESULTS)
}

// N64 0x800BC7C8: empty.
// No Mercy: match_tick_stub (0x800DBB80). No difference found.
void match_tick_stub() {}

// N64 0x800D4088: seeds the match RNG from rng_main: the state, `skip & 15` more rng_main draws thrown away, the
// increment (odd), then the 32-entry pool from rng_match.
// No Mercy: rng_seed_match (0x8012DF70). The skip count is masked to its low 4 bits; the counters are s16.
void rng_seed_match(s32 skip) {
    mem_w32(A_RNG_MATCH_STATE, rng_main());  // the match RNG state (No Mercy's g_rng_match_state)
    u32 count = (u32)skip & 0xF;
    for (s16 i = 0; i < (s32)count; i++)
        rng_main();
    mem_w32(A_RNG_MATCH_INC, rng_main() | 1);  // the increment (No Mercy's g_rng_match_inc)
    for (s16 i = 0; i < 32; i++)
        mem_w16(A_RAND_POOL + 2 * i, (u16)rng_match());  // the pool, s16[32] (No Mercy's g_rand_pool)
}

}  // namespace revenge
