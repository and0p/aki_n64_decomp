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

// N64 0x8009007C: one run of the match: set-up, the frame loop, and the tear-down. Each frame reads the pads,
// runs the opening white fade-out, the closing white fade-in (match flag 0x80) and match_tick while not paused,
// then the pause menu, the end timer, the pause button, match_draw and the music.
// Revenge: match_run (0x80090030). Same frame loop, with these differences:
// - Set-up is rumble_reset(0), pads_read_mask_set(15), match_load_movesets, match_setup, pause_menu_init,
//   sfx_master_volume_set(byte 0x8006201B), with no gfx_sync_reset.
// - sched_frame_count (which returns the word at 0x8003CCF4, unused) is called at the start and end of every frame.
// - The end timer at 1 only sets match flag 0x80 (no audio_voices_set); the restart flag is a s16.
// - The pause test checks the pads of slots 3..1 (g_slot_pad) and then pad 0 unconditionally; only Start
//   (not B) unpauses, and the unpause test is also gated by the opening fade / match ending / 0x800EFE86.
// - The music is music_update(track, fade) every frame from the start: the track is picked once 0x800EFE86
//   is clear (byte 0x80062019, +14 when slot 3 is filled, and music_volume_set(byte 0x8006201A)), and becomes 9
//   with fade 8 while 0x800EFE84 is set.
// - Tear-down calls crowd_sound_stop_last(0) three times and no audio_voices_set / gfx_sync_reset.
// - Set-up: rumble_reset(0), pads_read_mask_set(15), match_load_movesets, match_setup, pause_menu_init,
//   sfx_master_volume_set(s8 at 0x8006201B).
// - Not paused: the opening fade (fade_out_step) until it returns 0; once match flag 0x80 is set, the fade to
//   white (fade_in_step) ends the loop when it returns 0; match_tick unless the loop is ending.
// - pause_menu_update(pause pad): 2 and above clear the pause pad; above 2 starts the 60-frame end timer, and 3
//   also sets the restart flag.
// - The end timer counts down to 1 and then, every frame, sets match flag 0x80.
// - With no end timer, the opening fade over, the match not ending and 0x800EFE86 clear: with no pause pad, the
//   pad of slot 3, 2 or 1 pressing Start pauses (the lowest such slot wins), then pad 0 pressing Start makes it
//   1; with a pause pad, that pad pressing Start unpauses.
// - match_draw(pause result); then the music; sched_frame_count.
// - Tear-down: an end timer still set clears g_match_result; rumble_reset(1), pads_read(0),
//   crowd_sound_stop_last(0) x3, match_hud_free, match_free.
void match_run() {
    s16 opening_fade = 1;  // sp+74: the opening fade-out still runs
    s16 music_track = 0;   // s5
    s16 music_on = 0;      // sp+68: the track has been picked
    s16 music_fade = 30;   // sp+64
    s16 pause = pause_result::Running;  // s7: pause_menu_update's result
    s16 pause_pad = 0;     // s0: 1-4, the pad that paused
    s32 done = 0;          // fp: the closing fade is over: leave the loop
    s16 end_timer = 0;     // s4
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load_movesets();
    match_setup();
    pause_menu_init();
    sfx_master_volume_set(mem_s8(0x8006201B));
    do {
        sched_frame_count();  // its result (the word at 0x8003CCF4) is stored to the stack and never read
        pads_read(0);
        if (pause == pause_result::Running) {
            if (opening_fade != 0)
                opening_fade = (s16)fade_out_step(255, 255, 255);
            // g_match_flags Ended: leave the match loop
            if ((mem_u8(A_MATCH_FLAGS) & match_flags::Ended) && fade_in_step(255, 255, 255) == 0)
                done = 1;
            if (done == 0)
                match_tick();
        }
        pause = pause_menu_update(pause_pad);
        if (pause >= pause_result::Resume) {
            pause_pad = 0;
            if (pause != pause_result::Resume) {
                end_timer = 60;  // set (in a delay slot) before the 3 test
                if (pause == pause_result::Restart)
                    mem_w16(A_MATCH_RESTART, 1);  // g_match_restart (s16): match_main runs the match again
            }
        }
        if (end_timer != 0) {
            if (end_timer < 2)
                mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags::Ended));  // leave the match loop
            else
                end_timer = (s16)(end_timer - 1);
        } else if (opening_fade == 0 && !(mem_u8(A_MATCH_FLAGS) & match_flags::Ended) &&
                   mem_s16(A_PLAY_LOCK) == 0) {  // 0x800EFE86: s16, set: no pausing (Revenge's A_PLAY_LOCK here)
            if (pause_pad == 0) {
                // Slots 3, 2, 1 (not 0): g_slot_pad is pad index + 1; the pad's pressed buttons are at +6 of its
                // 12-byte g_pads record. The pressed word is read before the slot's pad is tested for 0 (for 0
                // it reads 6 bytes before g_pads).
                for (u32 slot = 3; slot > 0; slot--) {
                    u32 pad = mem_u32(A_SLOT_PAD + 4 * slot);
                    if ((mem_u16(A_PADS + pad * 12 - 6) & btn::Start) && pad != 0)
                        pause_pad = (s16)pad;
                }
                // Then pad 0 itself, whatever slot it drives.
                if (mem_u16(A_PADS + 6) & btn::Start)
                    pause_pad = 1;
            } else if (mem_u16(A_PADS + (u32)(s32)pause_pad * 12 - 6) & btn::Start) {
                pause_pad = 0;  // the pausing pad pressed Start again
            }
        }
        match_draw(pause);
        if (music_on != 0) {
            // 0x800EFE84: s16 (Revenge's A_RESULT_SHOWN in this place)
            if (mem_s16(A_RESULT_SHOWN) != 0) {
                music_track = 9;
                music_fade = 8;
            }
        } else if (mem_s16(A_PLAY_LOCK) == 0) {
            music_on = 1;
            music_track = mem_u8(0x80062019);  // the match's music track
            if (mem_s32(A_ROSTER_SLOTS + 0xC) != -1)  // slot 3 filled
                music_track = (s16)(music_track + 14);
            music_volume_set(mem_s8(0x8006201A));
        }
        music_update(music_track, music_fade);
        sched_frame_count();
    } while (done == 0);
    if (end_timer != 0)
        mem_w32(A_MATCH_RESULT, 0);
    rumble_reset(1);
    pads_read(0);
    crowd_sound_stop_last(0);
    crowd_sound_stop_last(0);
    crowd_sound_stop_last(0);
    match_hud_free();
    match_free();
}

// N64 0x800903D8: a scripted two-model cut-scene (the attract / intro sequence on the match engine, not the match
// loop).
// - Overview: it loads the match with wrestlers 259 and 1 in slots 0 and 1, then plays nine scenes of two models
//   running fixed animations at fixed places, with camera presets, a white fade-out at the start, a black fade
//   between scenes 2 and 4 and a fade to white at the end or when any pad holds a button. Then frees the match.
// - Set-up: pads_read_mask_set(15); slots 0/1 get roster 259 / 1 (costumes 0 / 1), slots 2/3 empty; match_setup; camera
//   preset 19 (0x800F054C); 0x8004B89C and 0x80032B60 cleared; crowd sounds 187 and 189.
// - Each frame: pads_read(1); any pad holding a button (see the `?` below) marks the skip; a skip while no black fade
//   runs and the scene is not ending starts the ending (crowd_sound_stop_last(0) twice, sounds 188 / 190 before scene 4).
// - The opening fade from white (fade_out_step(255, 255, 255)) until it returns 0 or the ending starts; the fade from
//   black (fade_out_step(0, 0, 0)) started by scene 4; the ending fade to white (fade_in_step(255, 255, 255)) ends the
//   loop when it returns 0.
// - The scene (jump table 0x800E67E0): 0 and 1 loop two animations for 151 / 121 frames; 2 drops model 1 from y 590
//   to the mat and fades to black, then jumps to scene 4 (3 is never reached: it and 9 and above start the ending);
//   4-8 load two other wrestlers and play one animation each; scene 8 starts the ending 32 frames before its end.
// - music_update(0, 1), match_draw(0); after the loop 0x80032B60 = 1 and match_free.
void scripted_cutscene_run() {
    // Two local records the models are animated at: x, y, z then the facing (model_animate reads +12).
    struct ModelPlace {
        Vec3 pos;
        s32 facing;
    };
    // Scene 0 sets every field before the first use; zeroed here only so the host never reads garbage.
    ModelPlace place0 = {};  // sp+116 (model 0)
    ModelPlace place1 = {};  // sp+132 (model 1)
    u32 frame = 0;           // s0: frames into the scene (compared unsigned)
    s32 ending = 0;          // s7: the fade to white has started
    s16 fade_from_white = 1; // sp+160: the opening fade-out still runs
    s16 fade_from_black = 0; // sp+158: the fade out of black (scene 4) still runs
    s16 black = 0;           // sp+156: the screen is (fading) black: no skip
    s16 skip = 0;            // sp+150: a pad has held a button
    s16 done = 0;            // sp+152: the fade to white is over
    s16 scene = 0;           // s1
    s16 frame0 = 0;          // sp+112: model 0's animation frame
    s16 frame1 = 0;          // sp+114: model 1's animation frame
    // s2 / s3: the animations of models 0 and 1 in scenes 4-8. The original loads them from stack slots never
    // written before (sp+110 / sp+108); every scene that reads them sets them on its first frame.
    s16 anim1 = 0;
    s16 anim0 = 0;
    pads_read_mask_set(15);
    mem_w32(A_ROSTER_SLOTS + 0, 259);  // slot 0: group 1, roster index 2
    mem_w32(A_SLOT_BANK_IN, 0);            // slot 0's costume (s32 per slot after g_roster_slots)
    mem_w32(A_ROSTER_SLOTS + 4, 1);    // slot 1: group 0, roster index 0
    mem_w32(0x8006183C, 1);            // slot 1's costume
    mem_w32(A_ROSTER_SLOTS + 8, (u32)-1);   // slot 2 empty
    mem_w32(A_ROSTER_SLOTS + 12, (u32)-1);  // slot 3 empty
    match_setup();
    mem_w16(A_CAM_REQUEST, 19);  // camera request (s16; camera_update): preset 19
    mem_w16(0x8004B89C, 0);   // ? s16, set to 1 when scene 2 ends
    mem_w16(0x80032B60, 0);   // ? s16, set to 1 when the cut-scene is over
    host_sfx(187);  // crowd_sfx_play
    host_sfx(189);  // crowd_sfx_play
    do {
        pads_read(1);
        // ? The original ORs the four pads' held words (g_pads[n] +4) as booleans and masks the 0/1 result with
        // 0xF03F (the buttons other than the d-pad), so any held button, d-pad included, counts.
        s32 any_held = (mem_u16(A_PADS + 0x04) != 0 || mem_u16(A_PADS + 0x10) != 0 ||
                        mem_u16(A_PADS + 0x1C) != 0 || mem_u16(A_PADS + 0x28) != 0);
        if (any_held & 0xF03F)
            skip = 1;
        if (skip != 0 && black == 0 && ending == 0) {
            ending = 1;
            crowd_sound_stop_last(0);
            crowd_sound_stop_last(0);
            if (scene < 4) {
                host_sfx(188);  // crowd_sfx_play
                host_sfx(190);  // crowd_sfx_play
            }
        }
        if (fade_from_white != 0 && ending == 0)
            fade_from_white = (s16)fade_out_step(255, 255, 255);
        if (fade_from_black != 0) {
            s32 fading = fade_out_step(0, 0, 0);
            fade_from_black = (s16)fading;
            black = (s16)fading;
        }
        if (ending != 0 && fade_in_step(255, 255, 255) == 0)
            done = 1;
        switch ((u32)(s32)scene) {
        case 0:
            mem_w16(A_CAM_REQUEST, 5);  // camera preset 5
            place0.pos.x = 0.0f;
            place0.pos.y = 90.0f;
            place0.pos.z = 0.0f;
            place0.facing = 512;
            place1.facing = 2560;
            place1.pos.y = 0.0f;
            place1.pos.x = 340.0f;
            place1.pos.z = 200.0f;
            model_animate(0, 5495, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(5495)))
                frame0 = 0;
            model_animate(1, 5438, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(5438)))
                frame1 = 0;
            if (!(frame < 150)) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 1:
            if (frame == 1)
                mem_w16(A_CAM_REQUEST, 6);  // camera preset 6
            model_animate(0, 2901, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(2901)))
                frame0 = 0;
            model_animate(1, 5438, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(5438)))
                frame1 = 0;
            if (!(frame < 120)) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 2:
            if (frame == 1) {
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 138);  // camera preset 138
                model_reload(1, 258, 0, 0, 0, 0, 0);  // slot 1 becomes roster 258
                model_reload_textures(1, 0);  // model_load_textures(1, 0)
                model_reload_textures(1, 1);  // model_load_textures(1, 1)
                weapon_model_set(0, 1, 0, 0);  // weapon object 0: ? type 0, held by slot 1
                place0.pos.y = 90.0f;
                place0.facing = 0;
                place1.pos.x = 0.0f;
                place1.pos.z = 0.0f;
                place1.facing = 2048;
                frame1 = 0;
                place0.pos.x = -150.0f;
                place0.pos.z = -200.0f;
                place1.pos.y = 590.0f;  // f32 at 0x800E6804
            }
            model_animate(0, 2901, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(2901)))
                frame0 = 0;
            // Model 1 drops 7 a frame onto the mat (y 90), and its animation runs only once it is there.
            place1.pos.y = place1.pos.y - 7.0f;
            if ((f64)place1.pos.y < 90.0)  // f64 at 0x800E6808
                place1.pos.y = 90.0f;
            model_animate(1, 5496, frame1, &place1.pos, 0, 0);
            if (90.0 == (f64)place1.pos.y)  // f64 at 0x800E6810
                frame1 = (s16)(frame1 + 1);
            if (!(frame < 105) && ending == 0) {
                black = 1;
                if (fade_in_step(0, 0, 0) == 0) {  // the fade to black is over
                    scene = 4;
                    frame = 0;
                    weapon_model_set(0, -1, -1, 0);  // weapon object 0 put away
                    mem_w16(0x8004B89C, 1);  // ? s16
                }
            }
            break;
        case 4:
            if (frame == 1) {
                anim0 = 5162;
                anim1 = 3182;
                fade_from_black = 1;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 147);  // camera preset 147
                if (ending == 0) {
                    host_sfx(188);  // crowd_sfx_play
                    host_sfx(190);  // crowd_sfx_play
                }
                model_reload(0, 1, 1, 0, 0, 0, 0);  // slot 0 becomes roster 1, costume 1
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 257, 0, 0, 0, 0, 0);  // slot 1 becomes roster 257
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.x = 0.0f;
                place0.pos.y = 90.0f;
                place0.facing = 2048;
                place1.pos.x = 0.0f;
                place1.facing = 2348;
                frame0 = 0;
                frame1 = 0;
                place1.pos.y = 90.0f;
                place0.pos.z = 40.0f;
                place1.pos.z = -40.0f;
            }
            if (frame0 == 27) {  // model 1 switches to its second animation
                anim1 = 3184;
                frame1 = 0;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(anim1)) && anim1 == 3182)  // only the first animation loops
                frame1 = 0;
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 5:
            if (frame == 1) {
                anim0 = 3976;
                anim1 = 3977;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 136);  // camera preset 136
                model_reload(0, 269, 0, 0, 0, 0, 0);  // slot 0 becomes roster 269
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 3, 0, 0, 0, 0, 0);  // slot 1 becomes roster 3
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.facing = 2048;
                place1.facing = 0;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = 100.0f;
                place1.pos.x = 100.0f;
                place0.pos.z = 40.0f;
                place1.pos.z = -40.0f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 6:
            if (frame == 1) {
                anim0 = 3922;
                anim1 = 3923;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 135);  // camera preset 135
                model_reload(0, 6, 0, 0, 0, 0, 0);  // slot 0 becomes roster 6
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 267, 0, 0, 0, 0, 0);  // slot 1 becomes roster 267
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.x = 0.0f;
                place1.pos.x = 0.0f;
                frame0 = 0;
                frame1 = 0;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 7:
            if (frame == 1) {
                anim0 = 4120;
                anim1 = 4121;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 137);  // camera preset 137
                model_reload(0, 258, 0, 0, 0, 0, 0);  // slot 0 becomes roster 258
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 4, 0, 0, 0, 0, 0);  // slot 1 becomes roster 4
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.z = 0.0f;
                place0.facing = 2048;
                place1.facing = 2048;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = -100.0f;
                place1.pos.x = -100.0f;
                place1.pos.z = -53.5f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 8:
            if (frame == 1) {
                anim0 = 5497;
                anim1 = 5498;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 142);  // camera preset 142
                model_reload(0, 259, 0, 0, 0, 0, 0);  // slot 0 becomes roster 259
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 7, 0, 0, 0, 0, 0);  // slot 1 becomes roster 7
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.facing = 2048;
                place1.facing = 0;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = 100.0f;
                place0.pos.z = 40.0f;
                place1.pos.x = 100.0f;
                place1.pos.z = -40.0f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0) - 32))  // the fade to white starts 32 frames before the end
                ending = 1;
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        default:  // 3 (never reached: scene 2 jumps to 4) and 9 and above
            ending = 1;
            break;
        }
        frame++;
        music_update(0, 1);
        match_draw(0);
    } while (done == 0);
    mem_w16(0x80032B60, 1);  // ? s16: the cut-scene is over
    match_free();
}
}  // namespace wt
