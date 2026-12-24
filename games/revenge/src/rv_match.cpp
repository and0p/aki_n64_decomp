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
        node_floor_place(nodes, A_SLOT_POINTS + 20 * i);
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
    // No Mercy's hud_init; the original passes the low byte of A_WRESTLER_COUNT, which the callee never reads
    match_hud_init();
    text_layer_build();
}

// N64 0x8009A374: draws a frame. `paused` is the pause state.
// No Mercy: match_draw (0x800E1E60).
// - No HUD-hidden byte written; camera records 12 bytes apart.
// - The "arena tick" is crowd_animate, run only on every 16th frame while not paused.
// - No ramp lift (the shadows are always placed with lift 0).
// - ropes_tick then objects_draw stand where objects_draw is; no scene_depth_update / hand_meshes_update.
// - gfx_sync comes before wrestler_models_load_tick.
// - The camera, the view build for this frame's camera record (the view angle in radians, eye and target),
//   barrier_update; crowd_animate on running frames with frame & 15 == 0.
// - Per slot with a roster entry: its nodes' draw modes, its shadows, and the light on one of them, rotating with the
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
        // The original runs `break 7` (a trap) when the count is 0, as RV_REMU does; match_setup counts this slot, so
        // it is not 0 here.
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
    text_layer_draw();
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
    // a0 is not set; Revenge's 0x800984C8 ignores it (frees 0x800EB18C[3] and match texts; No Mercy's match_texts_free)
    match_texts_free();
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

// N64 0x80090030: one run of the match: set-up, the frame loop, and the tear-down. Each frame reads the pads,
// runs the opening white fade-out, the closing white fade-in (match flag 0x800FADCF & 0x80) and match_tick while
// not paused, then the pause menu, the end timer, the pause button, match_draw and the music.
// - Set-up: rumble_reset(0), pads_read_mask_set(15), match_load (the match globals: rng seed, flags, roster),
//   match_setup, pause_menu_init, nullsub_1(byte 0x8007E831), gfx_sync_reset.
// - Not paused: the opening fade (fade_out_step) until it returns 0; once the match flag 0x80 is set, the fade to
//   white (fade_in_step) ends the loop when it returns 0; match_tick unless the loop is ending.
// - pause_menu_update(pause pad): 2 resumes; any result above 2 starts the 60-frame end timer (3 also sets the
//   restart flag 0x800F99B0); 2 and above clear the pause pad.
// - The end timer counts down to 1 and then, every frame, sets match flag 0x80 and audio_voices_set(1, 60).
// - With no end timer: no pause pad, the opening fade over, the match not ending and 0x800F9A9C clear: the last of
//   pads 0-3 with Start (0x1000) pressed pauses; a pause pad pressing B or Start (0x5000) unpauses.
// - match_draw(pause result); then the music: the first frame with 0x800F9A9C clear takes the track from byte
//   0x8007E84C; from then on music_update(track, fade, byte 0x8007E830) each frame. Once the result is shown,
//   0x8006E440 is cleared while the HUD is hidden, the track becomes 0 (end timer running) or 15 / 0 (HUD hidden /
//   shown) and the fade 8 (from 30).
// - Tear-down: an end timer still set clears the result cause; rumble_reset(1), pads_read(0), crowd_loop_stop(0),
//   audio_voices_set(1, 1), gfx_sync_reset twice, pause_menu_free, match_free.
// No Mercy: match_run (0x800D9990).
void match_run() {
    s16 opening_fade = 1;   // the opening fade-out still runs
    s32 music_track = 0;
    s32 music_on = 0;       // the track has been picked
    s32 music_fade = 30;
    s16 pause = 0;          // pause_menu_update's result (0: running)
    s16 pause_pad = 0;      // 1-4: the pad that paused
    s32 done = 0;           // the closing fade is over: leave the loop
    s16 end_timer = 0;
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load();
    match_setup();
    pause_menu_init();
    nullsub_1(mem_s8(0x8007E831));
    gfx_sync_reset();
    do {
        pads_read(0);
        if (pause == pause_result::Running) {
            if (opening_fade != 0)
                opening_fade = (s16)fade_out_step(255, 255, 255);
            // 0x800FADCF: the match flags byte (0x80: the match is ending)
            if ((mem_u8(0x800FADCF) & match_flags1::Ended) && fade_in_step(255, 255, 255) == 0)
                done = 1;
            if (done == 0)
                match_tick();
        }
        pause = pause_menu_update(pause_pad);
        if (pause >= pause_result::Resume) {
            if (pause != pause_result::Resume) {
                // Any result above 2 starts the end timer (set in a delay slot, before the 3 test).
                end_timer = 60;
                if (pause == pause_result::Restart)
                    mem_w32(A_MATCH_RESTART, 1);  // the restart flag (match_main runs the match again)
            }
            pause_pad = 0;
        }
        if (end_timer != 0) {
            if (end_timer < 2) {
                // The timer stops at 1: every frame from here the match flag 0x80 and the voices.
                mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::Ended));
                audio_voices_set(1, 60);
            } else {
                end_timer = (s16)(end_timer - 1);
            }
        } else if (pause_pad == 0) {
            // 0x800F9A9C: s16, set: no pausing (No Mercy's A_PLAY_LOCK in this place)
            if (opening_fade == 0 && !(mem_u8(0x800FADCF) & match_flags1::Ended) && mem_s16(A_PLAY_LOCK) == 0) {
                for (u32 i = 0; i < 4; i++) {
                    // 0x8006E17E: pad i's newly pressed buttons (12-byte pad records)
                    if (mem_u16(A_PAD_PRESSED + 12 * i) & btn::Start)
                        pause_pad = (s16)(i + 1);
                }
            }
        } else if (mem_u16(A_PAD_PRESSED + 12u * (u32)(s32)(pause_pad - 1)) & (btn::B | btn::Start)) {
            // B or Start: unpause
            pause_pad = 0;
        }
        match_draw(pause);
        if (music_on != 0) {
            if (mem_s16(A_RESULT_SHOWN) != 0) {
                // 0x8006E440: s16, cleared once the result is shown with the HUD hidden
                if (mem_s16(0x8006E440) != 0 && (u8)match_hud_hidden() != 0)
                    mem_w16(0x8006E440, 0);
                if (end_timer != 0)
                    music_track = 0;
                else if ((u8)match_hud_hidden() != 0)
                    music_track = 15;
                else
                    music_track = 0;
                music_fade = 8;
            }
            // 0x8007E830: s8, music enabled (track 0 when clear)
            music_update(music_track, music_fade, mem_s8(0x8007E830));
        } else if (mem_s16(A_PLAY_LOCK) == 0) {
            music_on = 1;
            music_track = mem_u8(0x8007E84C);  // the match's music track
        }
    } while (done == 0);
    if (end_timer != 0)
        mem_w32(A_RESULT_CAUSE, 0);
    rumble_reset(1);
    pads_read(0);
    crowd_loop_stop(0);
    audio_voices_set(1, 1);
    gfx_sync_reset();
    gfx_sync_reset();
    pause_menu_free();
    match_free();
}

// N64 0x800B7A30: match init.
// - Seeds the match RNG (10), clears some match bytes, copies the roster words (0x8007E8B0) to A_SLOT_ROSTER.
// - Reads the global moves (file 294 to 0x8007BD78) and the four move-variant tables (295-298 to 0x80064AE0, 400
//   bytes each, picked by the byte at attrs +0x20, not by slot), loads the move sets,
//   clears every wrestler's flags_hi / flags_lo.
// - In singles (0x100): fills the empty slots (match_fill_empty_slots) and loads the move sets again.
// - Copies A_SLOT_PAD_IN to the u16s at 0x800FAF96.
// No Mercy: match_load (0x80113E30). Medium confidence.
void match_load() {
    u32 globals_info[4];  // sp+16 .. sp+80: file_read's info blocks
    u32 variant_info[4][4];
    rng_seed_match(10);
    u32 roster0 = mem_u32(A_SLOT_ROSTER_IN);  // the match roster words (moves.md)
    u32 roster1 = mem_u32(0x8007E8B4u);
    u32 roster2 = mem_u32(0x8007E8B8u);
    u32 roster3 = mem_u32(0x8007E8BCu);
    mem_w16(0x800FAF8Cu, 0);  // ? unnamed match globals
    mem_w8(0x800FADCFu, 0);
    mem_w8(A_MATCH_FLAGS, 0);
    mem_w8(A_MATCH_PHASE, match_phase::Setup);
    mem_w16(A_SLOT_ROSTER, (u16)roster0);
    mem_w16(A_SLOT_ROSTER + 2, (u16)roster1);
    mem_w16(A_SLOT_ROSTER + 4, (u16)roster2);
    mem_w16(A_SLOT_ROSTER + 6, (u16)roster3);
    file_read(globals_info, 294, A_GENERIC_MOVES);         // global moves
    file_read(variant_info[0], 295, A_BUILD_MOVE_VARIANTS);     // move-variant table 0 (attrs +0x20 picks the table)
    file_read(variant_info[1], 296, 0x80064C70u);     // table 1
    file_read(variant_info[2], 297, 0x80064E00u);     // table 2
    file_read(variant_info[3], 298, 0x80064F90u);     // table 3
    match_load_movesets();
    u16 type_bits = (u16)(g_match_type >> 16);  // lhu, read before the flag words are cleared
    for (s32 i = 0; i < 4; i++) {
        g_wrestlers[i].flags_hi = 0;
        g_wrestlers[i].flags_lo = 0;
    }
    if (type_bits & (match_type::Singles >> 16)) {  // singles
        match_fill_empty_slots();
        match_load_movesets();
    }
    // the u32 per slot at A_SLOT_PAD_IN, kept as u16 at 0x800FAF96
    u32 pad0 = mem_u32(A_SLOT_PAD_IN);
    u32 pad1 = mem_u32(A_SLOT_PAD_IN + 4);
    u32 pad2 = mem_u32(A_SLOT_PAD_IN + 8);
    u32 pad3 = mem_u32(A_SLOT_PAD_IN + 12);
    mem_w16(A_SLOT_PAD, (u16)pad0);
    mem_w16(0x800FAF98u, (u16)pad1);
    mem_w16(0x800FAF9Au, (u16)pad2);
    mem_w16(0x800FAF9Cu, (u16)pad3);
}

// N64 0x800BFCF0: fills empty slots 2 and 3 (roster word -1 in A_SLOT_ROSTER) with a random pick from a five-entry
// run-in list, run_ins at attrs +0x2E (slot 2: slot 1's list, 0x8007060E; slot 3: slot 0's list, 0x800705CE).
// - Slot 2 skips slot 0's wrestler, slot 3 skips slots 1's and 2's; and, when match type bit 0x1000 and the word at
//   0x80038AA8 are set, the previous pick kept at 0x8007E240 / 0x8007E244.
// - Sets flags_lo 0x22 on the filled wrestler and keeps the pick (0 becomes 1).
// - The search starts at rand_pool_next() % 5 and steps (wrapping 5 -> 0) until a pick passes or it is back at the
//   start, then takes the entry it is on.
void match_fill_empty_slots() {
    // ---- slot 2 ----
    if (mem_s16(A_SLOT_ROSTER + 4) == -1) {
        s16 roll = rand_pool_next();
        s32 i = (s32)roll % 5;  // signed, truncating (mult by 0x66666667)
        s16 start = (s16)i;
        s16 roster0 = mem_s16(A_SLOT_ROSTER);
        u16 type_bits = (u16)(g_match_type >> 16);  // lhu of the upper half
        u32 no_repeat = mem_u32(A_ENTRANT_COUNT_IN);  // word at 0x80038AA8: the "no repeat" switch?
        u32 table = 0x8007060Eu;  // s16[5]: slot 1's attrs run_ins (+0x2E)
        for (;;) {
            s16 pick = mem_s16(table + 2u * (u32)(s32)(s16)i);
            if (pick != roster0) {
                if (!(type_bits & (match_type::Championship >> 16)) || no_repeat == 0)
                    break;
                if ((s32)pick != mem_s32(0x8007E240u))  // 0x8007E240: s32, slot 2's previous pick
                    break;
            }
            s32 next = i + 1;
            i = next & -(s32)((s16)next < 5);
            if ((s16)i == start)
                break;
        }
        u16 roster = mem_u16(table + 2u * (u32)(s32)(s16)i);
        g_wrestlers[2].flags_lo |= (flags_lo::RunIn | flags_lo::FreshRunIn);
        mem_w16(A_SLOT_ROSTER + 4, roster);
        if (roster == 0)
            mem_w16(A_SLOT_ROSTER + 4, 1);
        mem_w32(0x8007E240u, (u32)(s32)mem_s16(A_SLOT_ROSTER + 4));
    }
    // ---- slot 3 ----
    if (mem_s16(A_SLOT_ROSTER + 6) == -1) {
        s16 roll = rand_pool_next();
        s32 i = (s32)roll % 5;
        s16 start = (s16)i;
        s16 roster1 = mem_s16(A_SLOT_ROSTER + 2);
        u16 type_bits = (u16)(g_match_type >> 16);
        u32 no_repeat = mem_u32(A_ENTRANT_COUNT_IN);
        u32 table = 0x800705CEu;  // s16[5]: slot 0's attrs run_ins (+0x2E)
        for (;;) {
            s16 pick = mem_s16(table + 2u * (u32)(s32)(s16)i);
            if (pick != roster1 && pick != mem_s16(A_SLOT_ROSTER + 4)) {
                if (!(type_bits & (match_type::Championship >> 16)) || no_repeat == 0)
                    break;
                if ((s32)pick != mem_s32(0x8007E244u))  // 0x8007E244: s32, slot 3's previous pick
                    break;
            }
            s32 next = i + 1;
            i = next & -(s32)((s16)next < 5);
            if ((s16)i == start)
                break;
        }
        u16 roster = mem_u16(table + 2u * (u32)(s32)(s16)i);
        g_wrestlers[3].flags_lo |= (flags_lo::RunIn | flags_lo::FreshRunIn);
        mem_w16(A_SLOT_ROSTER + 6, roster);
        if (roster == 0)
            mem_w16(A_SLOT_ROSTER + 6, 1);
        mem_w32(0x8007E244u, (u32)(s32)mem_s16(A_SLOT_ROSTER + 6));
    }
}
}  // namespace revenge
