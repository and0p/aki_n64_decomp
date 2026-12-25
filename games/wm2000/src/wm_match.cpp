// wm_match.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_match.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E1B90: the match. Runs match_run (start, frame loop, end) again for as long as the restart flag
// 0x80153F10 is set at the end; the flag is cleared before each run.
// No Mercy: match_main (0x800D9960). No difference found (the restart flag is 0x80153F10, the callee is
// match_run, No Mercy's match_run).
void match_main() {
    do {
        mem_w32(A_MATCH_RESTART, 0);  // the restart flag (No Mercy's A_MATCH_RESTART)
        match_run();         // No Mercy's match_run
    } while (mem_u32(A_MATCH_RESTART) != 0);
}

// N64 0x800EA9B0: sets up the match's scene.
// No Mercy: match_setup (0x800E1980).
// - Takes no arena argument; no A_TLUT_GREYSCALE clear at the start.
// - ropes_build() and ring_build(count, byte 0x800B1014) where No Mercy has arena_build(arena); no weapon models.
// - The fade quad is always white (no area-reload black); no results-screen / camera-mode block at the end.
// Steps:
// - The graphics thread, the cameras (A_CAMS / A_CAMS + 8) from the default view (eye 0, 400, 500 to target
//   0, 150, 0 in the block at 0x801588B8), the light (0, 400, 0), the view angle 0, the camera floats.
// - The ropes, the ring (wrestler count and the byte 0x800B1014), the props, the barrier.
// - For all four slots: a model (wrestler_model_load with the roster name when > 0, else 1 with bank 0; the bank
//   from 0x8009DF78, 0 when negative), the slot's camera points cleared, the floor snap and node tree, the model
//   pose; slots with name < 0 are then hidden.
// - Then the white fade quad (alpha A_FADE_ALPHA + 1), the rumble patterns cleared, the HUD and the text layer.
void match_setup() {
    gfx_thread_init();  // the original passes a0 = 480; gfx_thread_init (0x80001410) never reads it
    gfx_frame_clear(A_CAMS, A_CAMS + 8);
    anim_system_init();
    mem_w16(A_WRESTLER_COUNT, 0);
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_u16(A_WRESTLER_COUNT) + 1));
    }
    // The default camera block (No Mercy's A_CAM_OUT): eye (0, 400, 500), target (0, 150, 0).
    mem_w32(A_CAM_OUT, 0);
    mem_w32(0x801588C4, 0);
    mem_w32(0x801588CC, 0);
    mem_wf32(0x801588BC, 400.0f);
    mem_wf32(0x801588C0, 500.0f);
    mem_wf32(0x801588C8, 150.0f);
    camera_set(A_CAM_OUT);
    camera_set_view(A_CAMS, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8),
                    mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    camera_set_view(A_CAMS + 8, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8),
                    mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    vec3_set(A_MATCH_LIGHT_POS, 0.0f, 400.0f, 0.0f);  // the match light position (No Mercy's A_MATCH_LIGHT_POS)
    lights_init();
    mem_wf32(A_CAM_ROLL, 0.0f);
    mem_w16(A_CAM_REQUEST, 0);
    mem_w16(A_MUSIC_SELECTED, 0xFFFF);
    static const f32 kCamFloats[12] = {0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f};
    for (u32 k = 0; k < 12; k++)
        mem_wf32(A_CAM_CUR + 4 * k, kCamFloats[k]);  // A_CAM_CUR[6], then A_CAM_GOAL[6]
    mem_wf32(A_CAM_PULL, 16.0f);
    ropes_build();
    ring_build(mem_s16(A_WRESTLER_COUNT), mem_u8(A_MATCH_ARENA));  // the match's arena number
    arena_props_build();
    barrier_update();
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(A_SLOT_ROSTER + 2 * i) > 0) {
            name = mem_u16(A_SLOT_ROSTER + 2 * i);
            u32 bank = mem_u32(A_SLOT_BANK_IN + 4 * i);  // the slot's model bank (s32, stored as its low half)
            mem_w16(A_MODEL_BANK + 2 * i, (u16)bank);   // the model bank used (No Mercy's A_MODEL_BANK)
            if ((s16)bank < 0)
                mem_w16(A_MODEL_BANK + 2 * i, 0);
        } else {
            name = 1;
            mem_w16(A_MODEL_BANK + 2 * i, 0);
        }
        s32 slot = (s16)i;
        for (u32 k = 0; k < 5; k++)
            mem_w32(A_SLOT_POINTS + 20 * i + 4 * k, 0);  // the slot's camera points (No Mercy's A_SLOT_POINTS)
        wrestler_model_load(slot, (s16)name, mem_s16(A_MODEL_BANK + 2 * i));
        u32 nodes = A_MODEL_NODES + 5500 * i;
        node_floor_place(nodes, A_SLOT_POINTS + 20 * i);
        node_tree_update(nodes);
        wrestler_model_update(slot, 90.0f, 0.0f);  // No Mercy's wrestler_model_update
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);         // No Mercy's A_SLOT_LOW_HEALTH
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(A_FADE_ALPHA, 255);
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);
    fade_quad_build(A_FADE_NODE, 255, 255, 255, mem_u8(A_FADE_ALPHA + 1));
    node_tree_update(A_FADE_NODE);
    rumble_patterns_clear();
    hud_init(mem_u8(A_WRESTLER_COUNT + 1));  // No Mercy's hud_init, with the wrestler count's low byte
    text_layer_build();
}

// N64 0x800EADBC: draws a frame. `paused` is the pause state.
// No Mercy: match_draw (0x800E1E60).
// - The limb shadows' second height is the model's own translation.y when |translation.z| > 400 (No Mercy:
//   arena_ramp_height when translation.z > 800).
// - The arena tick passes -1.0f; ropes_tick and glare_update run with objects_draw.
// Steps:
// - The HUD-hidden byte, the camera, the draw call for this frame's camera record (the view angle in radians, eye
//   and target), the barrier; the arena ticks (ring_tick(-1.0)) unless paused.
// - Per slot with a name: its node modes, its limb shadows (height 90 over the ring; elsewhere the model's
//   translation.y when |translation.z| > 400, else 0), and the light on one of them, rotating with the frame count
//   (frame % slots == the slot's place among the present ones).
// - Unless paused (and, with the HUD hidden, only on a new replay frame): ropes, objects, glare. Then the rumble
//   patterns and crowd loop, scene depth, scene nodes, the HUD, the text layer, the hand meshes (hand_meshes_update)
//   and one step of wrestler model loading.
// - gfx_sync, then flips the camera record and counts the frame.
void match_draw(s32 paused) {
    mem_w8(A_HUD_HIDDEN, (u8)match_hud_hidden());
    s32 pause_state = (s16)paused;
    camera_update(pause_state);
    s32 cam_index = mem_s32(0x8014CCB8);  // the camera record index (No Mercy's A_CAM_INDEX)
    f32 angle = (f32)((f64)mem_f32(A_CAM_ROLL) * mem_f64(0x8014F3B0));  // pi / 180 (double)
    camera_view_build_no_horizon(A_CAMS + ((u32)cam_index << 3), angle, mem_f32(A_CAM_VIEW_BLOCK),
                                 mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8), mem_f32(A_CAM_VIEW_TARGET),
                                 mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    barrier_update();
    if (pause_state == pause_result::Running)
        ring_tick(-1.0f);  // No Mercy's arena_tick (no argument there)
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        s32 slot = (s16)i;
        wrestler_node_modes_pick(slot);  // No Mercy's wrestler_node_modes_pick
        u32 model = A_MODELS + 2480 * i;
        f32 lift = 0.0f;
        if (400.0 < (f64)absf_b(mem_f32(model + 0x14)))  // |translation.z|
            lift = mem_f32(model + 0x10);                // translation.y
        wrestler_model_update(slot, 90.0f, lift);  // No Mercy's wrestler_model_update
        // divu: the frame count and the slot count (sign-extended s16) divide unsigned; the original traps
        // (break) on a zero count, which cannot happen with a slot present.
        u32 n = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (WM_REMU(mem_u32(0x8014CCBC), n) == present)  // the frame count (No Mercy's A_FRAME_COUNT)
            light_set(A_MODEL_NODES + 5500 * i, A_MATCH_LIGHT_POS, mem_u8(0x8014CCB6), mem_u8(0x8014CCB7));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if (mem_s8(A_HUD_HIDDEN) == 0 || (u8)replay_new_frame() != 0) {
            ropes_tick();
            objects_draw();
            glare_update();
        }
    }
    rumble_patterns_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));
    scene_depth_update();
    scene_nodes_sort(1);
    hud_draw_all(pause_state);
    text_layer_draw();
    hand_meshes_update();
    wrestler_models_load_tick();
    gfx_sync(A_CAMS + ((u32)mem_s32(0x8014CCB8) << 3));
    mem_w32(0x8014CCB8, mem_u32(0x8014CCB8) ^ 1);
    mem_w32(0x8014CCBC, mem_u32(0x8014CCBC) + 1);
}

// N64 0x800EB098: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x80097490 bytes), the
// props, the fade node's buffers, the rumble patterns, the ring, the ropes, the animation system, the HUD and the
// match texts.
// No Mercy: match_free (0x800E2110). The same order, but no ladder_models_free, and ring_free and rope_side_free are
// called here (after rumble_patterns_stop) where No Mercy calls arena_free.
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        // (the asm also steps a pointer through A_SLOT_ROSTER here that it never reads)
        wrestler_model_free((s16)i);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);  // No Mercy's A_SLOT_LOW_HEALTH
    }
    arena_props_free();
    node_free_buffers(A_FADE_NODE);
    rumble_patterns_stop();
    ring_free();
    rope_side_free();
    anim_system_free();
    hud_free_nodes();
    match_texts_free();
    mem_w16(A_TLUT_GREYSCALE, 0);
}

// N64 0x80122EBC: records an abandoned match: a fall with no winners or losers (four -1 bytes, one buffer passed as
// both), cause 0x100800, with the stats; and no results copy (the halfword 0x801589E2 = 1).
// No Mercy: match_abort_draw (0x80116328). The cause word is 0x100800 (No Mercy 0x1400); the lists are s8 bytes and
// one buffer is passed for both; the no-results flag is a halfword store at 0x801589E2 (No Mercy a word).
void match_abort_draw() {
    s8 none[4];
    for (s16 i = 0; i < 4; i++)
        none[i] = -1;
    match_record_fall(none, none, (result_cause::Draw | result_cause::MatchOver), 1);  // ? the cause bits: Draw | MatchOver in No Mercy's terms
    mem_w16(A_NO_RESULTS, 1);  // No Mercy's A_NO_RESULTS
}

// N64 0x8013B3C8: seeds the match RNG from rng_main: the state (A_RNG_MATCH_STATE), `skip` (s8) more rng_main
// draws thrown away, the increment (A_RNG_MATCH_INC, odd), then the 32-entry pool (0x80158B28) from rng_match.
// No Mercy: rng_seed_match (0x8012DF70). `skip` is read as an s8 and counted with an s16 (No Mercy s32).
void rng_seed_match(s32 skip) {
    mem_w32(A_RNG_MATCH_STATE, rng_main());
    for (s16 i = 0; i < (s8)skip; i++)
        rng_main();
    mem_w32(A_RNG_MATCH_INC, rng_main() | 1);
    for (s16 i = 0; i < 32; i++)
        mem_w16(A_RAND_POOL + 2 * (u32)i, (u16)rng_match());  // the random pool (No Mercy's g_rand_pool)
}

// N64 0x80147E10: reads wrestler data file `file` (u16) into a 256-byte stack buffer and unpacks it into the slot's
// 60-byte attribute record (A_ATTRS + 60 x slot).
// No Mercy: slot_load_a (0x8013CAF0). The attribute records are 60 bytes (No Mercy 64); the slot is taken as s16.
void slot_load_a(s32 slot, s32 file) {
    // ? The 256-byte buffer is on the N64 stack (sp+16), which has no address here; 0x807FF000 + 16 stands in for
    // it (A_STACK, as in No Mercy).
    const u32 stack_buffer = A_STACK + 16;
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, stack_buffer);
    wrestler_data_unpack(A_ATTRS + (u32)(s32)(s16)slot * 60, stack_buffer);
}

// N64 0x80147EA0: reads move-set file `file` (u16) into a 256-byte stack buffer (sp+16) and unpacks it for the
// slot (moveset_unpack with `attrs`).
// No Mercy: moveset_load (0x8013CB60). No difference found.
void moveset_load(s32 slot, s32 file, u32 attrs) {
    // ? The buffer lives on the N64 stack; 0x807FF000 + 16 stands in for it as No Mercy's A_STACK does.
    const u32 stack_buffer = A_STACK + 16;
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, stack_buffer);
    moveset_unpack((s16)slot, stack_buffer, attrs);
}

// N64 0x80122458: per slot with a roster entry (A_SLOT_ROSTER != -1): its attribute data (slot_load_b into the
// slot's 60-byte attribute record) and move set (moveset_unpack, which also sets that record's has-move bits) from
// the roster records (244 bytes each).
// No Mercy: match_load_wrestlers (0x80114348). Records are 244 bytes (No Mercy 276), attribute records 60 (64); the
// match type bits are 0x400 (elimination) and 0x40000 (line-ups); team_member / team_end are bytes +0x63 / +0x64.
// - In an elimination match the record is team_member's: with line-ups team_member is the sum of the line-up counts
//   (0x8009029C) of the pads before this one and team_end that plus this pad's; else team_member is the slot.
// - Otherwise the record is the slot's.
void match_load_wrestlers() {
    for (s16 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * (s32)i) == -1)
            continue;
        Wrestler *w = &g_wrestlers[i];
        if (g_match_type & match_type::Elimination) {
            if (g_match_type & match_type::LineUps) {
                u32 lineup_start = 0;
                for (s16 j = 0; j < i; j++)
                    lineup_start += mem_u8(A_LINEUP_SIZE + j);  // the line-up sizes (No Mercy A_LINEUP_SIZE)
                w->team_member = (u8)lineup_start;  // team_member
                w->team_end = (u8)(lineup_start + mem_u8(A_LINEUP_SIZE + i));  // team_end
            } else {
                w->team_member = (u8)i;
            }
            slot_load_b(i, A_ROSTER_RECORD_DATA + 244u * w->team_member);
            moveset_unpack(i, A_ROSTER_RECORDS + 244u * w->team_member, A_ATTRS + 60u * (u32)i);  // the roster records
        } else {
            slot_load_b(i, A_ROSTER_RECORD_DATA + 244u * (u32)i);
            moveset_unpack(i, A_ROSTER_RECORDS + 244u * (u32)i, A_ATTRS + 60u * (u32)i);
        }
    }
}

// N64 0x800E1BC0: one run of the match: set-up, the frame loop and the tear-down (match_main calls it again while
// the restart flag 0x80153F10 is set). The job of No Mercy's match_run + match_frame, laid out as Revenge's
// match_run: each frame reads the pads, runs the opening white fade-out, the closing white fade-in (match flags
// 0x8016ED2A & 0x80) and match_tick while not paused, then the pause menu, the end timer, the pause button,
// match_draw and the music.
// - Set-up: rumble_reset(0), pads_read_mask_set(15) (the pad-read mask), match_load (Revenge's match_load),
//   hand_meshes_load(0), match_setup, pause_menu_init, audio_voices_set(3, 2), music_update(0, 0, 0) (music off),
//   nullsub_1(byte 0x80097495), gfx_sync_reset. The match's track is the byte 0x800974C0.
// - Not paused: the opening fade (fade_out_step) until it returns 0; once flag 0x80 is set, the fade to white
//   (fade_in_step) ends the loop when it returns 0; match_tick unless the loop is ending.
// - pause_menu_update(pause pad): 2 resumes; any result above 2 starts the 60-frame end timer (3 also sets the
//   restart flag, 5 sets the quit flag); 2 and above clear the pause pad.
// - The end timer counts down to 1 and then, every frame, clears the track, sets flag 0x80 and calls
//   audio_voices_set(1, 60).
// - With no end timer and no pause pad, once the opening fade is over, the match not ending and 0x80166E64 clear:
//   under g_match_type 0x8000 any of 0xF03F pressed on pads 0-3 starts the end timer; otherwise the last of pads
//   0-3 pressing Start (0x1000) pauses. A pause pad pressing B or Start (0x5000) unpauses.
// - match_draw(pause result); then the music: the first frame with 0x80166E64 clear takes the match's track; from
//   then on music_update(track, 8, -128) each frame, the track being the selected music (music_selected; the
//   match's track when negative) until the result is shown, then after 90 frames the winner's theme
//   (winner_theme_track). While the result is shown, A_ANIM_SOUND_ON is cleared once the HUD is hidden.
// - Tear-down: the quit flag calls match_simulate_result; else an end timer still set clears the result cause. Then
//   rumble_reset(1), pads_read(0), crowd_loop_stop(0), audio_voices_set(3, 2), music_update(0, 0, 0), gfx_sync_reset
//   twice, pause_menu_free, match_free, hand_meshes_free.
// No Mercy: match_run (0x800D9990).
void match_run() {
    s16 track = (s16)mem_u8(0x800974C0);  // u8: the match's music track
    s16 opening_fade = 1;   // s5: the opening fade-out still runs
    s16 music_track = 0;    // s2
    s32 music_on = 0;       // fp: the track has been picked
    s16 music_delay = 90;   // s6: frames before the winner's theme
    s16 pause = 0;          // s3: pause_menu_update's result (0: running)
    s16 pause_pad = 0;      // s0: 1-4, the pad that paused
    s32 done = 0;           // s4: the closing fade is over: leave the loop
    s16 end_timer = 0;      // s1
    u16 quit = 0;           // sp+22: pause result 5
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load();
    hand_meshes_load(0);
    match_setup();
    pause_menu_init();
    audio_voices_set(3, 2);
    music_update(0, 0, 0);
    nullsub_1(mem_s8(0x80097495));
    gfx_sync_reset();
    do {
        pads_read(0);
        if (pause == pause_result::Running) {
            if (opening_fade != 0)
                opening_fade = (s16)fade_out_step(255, 255, 255);
            // 0x8016ED2A: the match flags byte (0x80: the match has ended)
            if ((mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::Ended) && fade_in_step(255, 255, 255) == 0)
                done = 1;
            if (done == 0)
                match_tick();
        }
        pause = pause_menu_update(pause_pad);
        if (pause >= pause_result::Resume) {
            if (pause != pause_result::Resume) {
                if (pause == pause_result::Restart) {
                    mem_w32(A_MATCH_RESTART, 1);  // the restart flag (match_main runs the match again)
                    end_timer = 60;
                } else {
                    end_timer = 60;  // set in a delay slot, before the 5 test
                    if (pause == pause_result::Quit)
                        quit = 1;
                }
            }
            pause_pad = 0;
        }
        if (end_timer != 0) {
            if (end_timer < 2) {
                // The timer stops at 1: every frame from here no music, flag 0x80 and the voices.
                track = 0;
                music_track = 0;
                mem_w8((A_MATCH_FLAGS + 0x1), (u8)(mem_u8((A_MATCH_FLAGS + 0x1)) | match_flags1::Ended));
                audio_voices_set(1, 60);
            } else {
                end_timer = (s16)(end_timer - 1);
            }
        } else if (pause_pad == 0) {
            // 0x80166E64: s16, set: no pausing (No Mercy's A_PLAY_LOCK)
            if (opening_fade == 0 && !(mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::Ended) && mem_s16(A_PLAY_LOCK) == 0) {
                if (g_match_type & match_type::Demo) {
                    for (u32 i = 0; i < 4; i++) {
                        // 0x80095186: pad i's newly pressed buttons (12-byte pad records)
                        if (mem_u16(A_PADS_PRESSED + 12 * i) &
                            (btn::A | btn::B | btn::Z | btn::Start | btn::L | btn::R | btn::CButtons))
                            end_timer = 60;
                    }
                } else {
                    for (u32 i = 0; i < 4; i++) {
                        if (mem_u16(A_PADS_PRESSED + 12 * i) & btn::Start)  // Start
                            pause_pad = (s16)(i + 1);
                    }
                }
            }
        } else if (mem_u16(A_PADS_PRESSED + (u32)(12 * ((s32)pause_pad - 1))) & (btn::B | btn::Start)) {  // B or Start: unpause
            pause_pad = 0;
        }
        match_draw(pause);
        if (music_on != 0) {
            if (mem_s16(A_RESULT_SHOWN) != 0) {
                if (mem_s16(A_ANIM_SOUND_ON) != 0 && (u8)match_hud_hidden() != 0)
                    mem_w16(A_ANIM_SOUND_ON, 0);
                if (music_delay > 0)
                    music_delay = (s16)(music_delay - 1);
                else
                    music_track = winner_theme_track();  // the winner's theme
            } else {
                music_track = music_selected();  // the selected music (A_MUSIC_SELECTED)
                if (music_track < 0)
                    music_track = track;
            }
            music_update(music_track, 8, -128);
        } else if (mem_s16(A_PLAY_LOCK) == 0) {
            music_on = 1;
            music_track = track;
        }
    } while (done == 0);
    if (quit != 0)
        match_simulate_result();
    else if (end_timer != 0)
        mem_w32(A_RESULT_CAUSE, 0);
    rumble_reset(1);
    pads_read(0);
    crowd_loop_stop(0);
    audio_voices_set(3, 2);
    music_update(0, 0, 0);
    gfx_sync_reset();
    gfx_sync_reset();
    pause_menu_free();
    match_free();
    hand_meshes_free();
}

// Pause menu sprite helpers: inline at every use in pause_menu_sprites (no address of their own; No Mercy has them as
// pause_menu_item / pause_menu_item_b). static: used only here. The pause files 1320-1360 are A_PAUSE_FILES;
// 0x80152B78 + 4 x id is that array indexed by the file id itself. Per-id places: x u16 at 0x8014BBF0 + 2 x id, y
// u16 at 0x8014BC3C + 2 x id (each converted lhu -> cvt.s.w).
void pause_item_800E2320(u32 *dl, s16 image, s16 palette) {
    f32 x = (f32)(s32)mem_u16(0x8014BBF0 + 2u * (u32)(s32)image);
    f32 y = (f32)(s32)mem_u16(0x8014BC3C + 2u * (u32)(s32)image);
    dl_sprite(dl, mem_u32(0x80152B78 + 4u * (u32)(s32)image), mem_u32(0x80152B78 + 4u * (u32)(s32)palette), x, y);
}
// The cursor (file 1331, palette 1320) 16 pixels left of item `at`'s place (the subtraction in integers).
void pause_cursor_800E2320(u32 *dl, s16 at) {
    s32 x = (s32)mem_u16(0x8014BBF0 + 2u * (u32)(s32)at) - 16;
    f32 y = (f32)(s32)mem_u16(0x8014BC3C + 2u * (u32)(s32)at);
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 4 * 11), mem_u32(A_PAUSE_FILES), (f32)x, y);
}

// N64 0x80122180: sets up a match.
// - Seeds the match random numbers and clears some match globals.
// - Settles the match type's 0x40000 bit (set only for type 0x400 with 0x8009029C non-zero).
// - Type 0x20000: clears entrants 3 / 4 and the count-out option.
// - Copies the four entrants (0x8009B0C0 words) to A_SLOT_ROSTER.
// - Loads files 940, 942 and 944-949, then the wrestlers.
// - Sets each slot's role_flags / entrant_flags: for type 0x100 without 0x20000, slots 2 and 3 get 1 when the
//   roster id matches the s16 at A_ATTRS + 0x2E + 60 x (slot & 1), else 2 / 2.
// - Copies A_SLOT_PAD_IN to 0x8016F160 as halfwords.
// No Mercy: match_load (0x80113E30).
void match_load() {
    u32 info[8][4];  // sp+16 .. sp+128: file_read's records
    rng_seed_match(10);
    u32 type = g_match_type;
    mem_w16(0x8016F148, 0);
    mem_w8((A_MATCH_FLAGS + 0x1), 0);
    mem_w8(A_MATCH_FLAGS, 0);
    mem_w8(A_MATCH_PHASE, 0);
    u32 cleared = type & (u32)~match_type::LineUps;
    g_match_type = cleared;
    if ((type & match_type::Elimination) && mem_u8(A_LINEUP_SIZE) != 0)
        g_match_type = cleared | match_type::LineUps;
    if (g_match_type & match_type::Cage) {
        u32 rules = g_match_rules;
        mem_w32(0x8009B0C8, (u32)-1);      // entrant 3: none
        mem_w32(0x8009B0CC, (u32)-1);      // entrant 4: none
        mem_w8(A_COUNTOUT_OPTION, countout::Off);
        g_match_rules = rules & (u32)~(match_rules::Tko | match_rules::RopeBreak | match_rules::Knockout | match_rules::Submission |
                                       match_rules::Pin | match_rules::FallsCountAnywhere | match_rules::RunIns |
                                       match_rules::OverTheTop);  // and -1852 (0xFFFFF8C4)
    }
    // The four entrants (s32 at 0x8009B0C0) into the roster (s16 each).
    u32 entrant0 = mem_u32(A_SLOT_ROSTER_IN);
    u32 entrant1 = mem_u32(0x8009B0C4);
    u32 entrant2 = mem_u32(0x8009B0C8);
    u32 entrant3 = mem_u32(0x8009B0CC);
    mem_w16(A_SLOT_ROSTER, (u16)entrant0);
    mem_w16(A_SLOT_ROSTER + 2, (u16)entrant1);
    mem_w16(A_SLOT_ROSTER + 4, (u16)entrant2);
    mem_w16(A_SLOT_ROSTER + 6, (u16)entrant3);
    file_read(info[0], 940, A_GENERIC_MOVES);
    file_read(info[1], 942, A_STYLE_ANIMS);
    file_read(info[2], 944, A_BUILD_MOVE_VARIANTS);
    file_read(info[3], 945, 0x80087600);
    file_read(info[4], 946, 0x800878D0);
    file_read(info[5], 947, 0x80087BA0);
    file_read(info[6], 948, 0x80087E70);
    file_read(info[7], 949, 0x80088140);
    match_load_wrestlers();
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->role_flags = 0;
        w->entrant_flags = 0;
        if ((g_match_type & (match_type::Singles | match_type::Cage)) != match_type::Singles)
            continue;
        if (i < 2)
            continue;
        // ? A_ATTRS + 0x2E with a 60-byte stride by (slot & 1): taken as the asm reads it.
        if (mem_s16(A_ATTRS + 0x2E + 60 * (i & 1)) == mem_s16(A_SLOT_ROSTER + 2 * i)) {
            w->role_flags = role_flags::RingsideAlly;
        } else {
            w->role_flags = role_flags::RunIn;
            w->entrant_flags = entrant_flags::FreshRunIn;
        }
    }
    u32 pad0 = mem_u32(A_SLOT_PAD_IN);
    u32 pad1 = mem_u32(A_SLOT_PAD_IN + 4);
    u32 pad2 = mem_u32(A_SLOT_PAD_IN + 8);
    u32 pad3 = mem_u32(A_SLOT_PAD_IN + 12);
    mem_w16(A_SLOT_PAD, (u16)pad0);
    mem_w16(0x8016F162, (u16)pad1);
    mem_w16(0x8016F164, (u16)pad2);
    mem_w16(0x8016F166, (u16)pad3);
}

// N64 0x800E3988: the music track for the match's winner. As VPW2's winner_theme_track.
// - The winner: the highest slot whose bit is set in the result cause (bits 0-3).
// - Its character (roster_name_id; 0 with no bit set); the track is 0 for a character id <= 0.
// - Otherwise that character's value from roster_theme_track, kept plus 22 when it is below 69 (as u16) and 21
//   otherwise.
// No Mercy: match_winner_theme_track (0x800DBA88).
s16 winner_theme_track() {
    s16 slot = -1;
    u32 cause = mem_u32(A_RESULT_CAUSE);
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i))
            slot = (s16)i;
    }
    s16 character;
    if (slot < 0)
        character = 0;
    else
        character = roster_name_id(slot);
    if (character <= 0)
        return 0;
    s32 value = roster_theme_track(character);
    s32 track;
    if ((u16)value < 69)
        track = value + 22;
    else
        track = 21;
    return (s16)track;
}

// N64 0x800EB278: returns the selected music track (A_MUSIC_SELECTED, s16).
// No Mercy: music_selected (0x800E2338).
s16 music_selected() {
    return mem_s16(A_MUSIC_SELECTED);
}

}  // namespace wm2000
