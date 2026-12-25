// The match's outer layer: the loop around match_tick (start, the per-frame fades, pause, music, the area-change
// reload, the end), loading and freeing a match, its set-up and its per-frame draw. Drawing, sound and file calls are
// main-segment functions declared in nm_match.h.
#include "nm_match.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_arena.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_nodes.h"
#include "nm_main_model_tex.h"
#include "nm_main_models.h"
#include "nm_main_music.h"
#include "nm_main_object_models.h"
#include "nm_main_objects_draw.h"
#include "nm_main_pads.h"
#include "nm_main_ropes.h"
#include "nm_main_scene.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    // The match loop's own globals (0x80151ED0 ..). Names are from what this file does with them.
    A_PAUSE_MASK = 0x80151EE0,    // u16: bit per pad that may pause
    A_EE4 = 0x80151EE4,           // u16: cleared at start; not read here
    A_AREA_FADE = 0x80151EE6,     // s16: the black fade back in after an area change runs
    A_AREA_EXIT_WAIT = 0x80151EEC, // u16: frames of match_area_exit_running before the screen fades to black (18)

    A_MATCH_TRACK = 0x800A10F0,   // u8: the match's music track (set outside the match)

    // Names per slot.
    A_MODEL_BANK = 0x800A9946,    // s16[4]: the bank each model was built with (0 when negative)

    // Buffers and tables match_load sets.
    A_MOVE_COUNT = 0x80150A60,
    A_ED16 = 0x8009ED16,          // the last of s16[4] at 0x8009ED10: 3 each in a 0x2000000 match

    // Camera, lights, nodes.
    A_CAM_INDEX = 0x80144CA8,     // s32: 0 / 1
    A_FRAME_COUNT = 0x80144CAC,   // u32: drawn frames
    A_HUD_ARG = 0x80158F11,       // u8: hud_init's argument (the low byte of A_WRESTLER_COUNT: the slot count)
    A_OPT_REPLAY_OFF_SAVED = 0x80159076, // u16

    // Collision segment lists.
    A_SEG_LISTS = 0x8014D06C,     // u32[]: lists of quad pointers, each 0-terminated; the table is 0-terminated
    A_LADDER_WORD = 0x80147120,   // s16: 4385 in a ladder match, else 512

    // A stand-in for the caller's stack: the 256-byte file buffers live on the N64 stack, which has no address here,
    // and the unpackers read them from RAM.
};

}  // namespace

// N64 0x800D9960: the match. Runs match_run (start, frame loop, end) again for as long as the restart
// flag 0x80151EF0 is set at the end; the flag is cleared before each run.
void match_main() {
    do {
        mem_w32(A_MATCH_RESTART, 0);
        match_run();
    } while (mem_u32(A_MATCH_RESTART) != 0);
}

// N64 0x800D9990: the start of a match.
// - Sets the loop's globals (opening fade on after 2 frames, music fade 30, theme delay 90, no track picked).
// - music_update(0, 2, 0), four rounds of audio_voices_stop(3, 2) / gfx_sync_reset, the pads (rumble_reset(0),
//   read mask 15: all four ports), match_load(0), hand_meshes_load(0), match_setup with the match's arena, the pause menu.
// - Then clears pause / quit / end and runs on into match_frame.
// The two are one function in the original (match_frame has no prologue: it uses this one's frame, and returns for
// it); IDA split it at 0x800D9AB0.
void match_run() {
    u8 track = mem_u8(A_MATCH_TRACK);
    mem_w8(A_OPEN_FADE, 1);
    mem_w8(A_OPEN_DELAY, 1);
    mem_w8(A_MUSIC_FADE, 30);
    mem_w8(A_THEME_DELAY, 90);
    mem_w16(A_MUSIC_TRACK, 0);
    mem_w8(A_MUSIC_ON, 0);
    mem_w16(A_MUSIC_PICKED_TRACK, 0xFFFF);
    mem_w16(A_MUSIC_PICKED_HOLD, 0xFFFF);
    mem_w16(A_MUSIC_TRACK_START, track);
    music_update(0, 2, 0);
    for (u32 i = 0; i < 4; i++) {
        audio_voices_stop(3, 2);
        gfx_sync_reset();
    }
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load(0);
    hand_meshes_load(0);
    match_setup(mem_u8(A_MATCH_ARENA));
    pause_menu_init();
    mem_w8(A_PAUSE_PAD_COUNT, 1);
    mem_w16(A_PAUSE_STATE, pause_result::Running);
    mem_w16(A_PAUSE_PAD, 0);
    mem_w8(A_MATCH_QUIT, 0);
    mem_w8(A_MATCH_LOOP_DONE, 0);
    mem_w16(A_MATCH_END_TIMER, 0);
    // Falls into 0x800D9AB0 with v0 = 18 and v1 = g_match_type (read just above; no call in between).
    match_frame();
}

// N64 0x800D9AB0: the rest of match_run (not a function of its own): the frame loop and the end of the match.
// - Who may pause: A_PAUSE_PAD_COUNT by match type (0x6000: 4, 0x1000: 2, 0x28000: 3, else 1; one more under
//   0x80000 unless 0x6000), the mask of their pads from 0x800A6028 (15 when none); under 0x80000 the mask is
//   shifted up with bit 0 set.
// - Each frame until A_MATCH_LOOP_DONE: pads_read; then, while not paused (match type 0x8000000 skips the
//   first two: there match flag 0x80 ends the loop without a fade):
//   - the opening white fade (after A_OPEN_DELAY + 1 frames);
//   - the fade to white at the end (match flag 0x80; done when fade_in_step returns 0);
//   - while a wrestler drags another out or leaves for another area (match_area_exit_running), after 18 frames a
//     fade to black (32);
//   - an area change (0x80151EF8) fades to black (48), frees and reloads the match in the new area (match_load(1),
//     match_setup(0x80151EF4)) and fades back in (A_AREA_FADE);
//   - then match_tick.
// - Then the pause menu (3 restart, 5 quit: 60 frames to the end; 2 resume) and the end timer.
// - The pause button (Start, 0x1000, on an allowed pad, not at the end or with a wrestler leaving: misc_flags 0x8000;
//   any of 0xF03F ends a 0x2000000 match in 5 frames) and unpause (B or Start, 0x5000, on the pausing pad).
// - match_draw, then the music: the picked track (held 300 frames after music_selected drops to -1) while the match
//   runs, the winner's theme (match_winner_theme_track) 90 frames after it is over.
// - The end: unless 0x8000000, an end timer still set without A_MATCH_QUIT (a restart or other pause option) clears
//   the result cause; sounds stop, music off below track 22. Then voices, rumble, three pad reads, match_unload,
//   pause_menu_free, match_free, hand_meshes_free.
void match_frame() {
    mem_w16(A_EE4, 0);
    mem_w16(A_AREA_REQUEST, 0);
    mem_w16(A_AREA_FADE, 0);
    mem_w32(A_AREA_RELOADING, 0);
    mem_w16(A_AREA_EXIT_WAIT, 18);
    u32 type = g_match_type;
    if (type & (match_type::Tag | match_type::Elimination)) {
        mem_w8(A_PAUSE_PAD_COUNT, 4);
    } else {
        if (type & match_type::Singles)
            mem_w8(A_PAUSE_PAD_COUNT, 2);
        else if (type & (match_type::TripleThreat | match_type::Handicap))
            mem_w8(A_PAUSE_PAD_COUNT, 3);
        if (g_match_type & match_type::GuestReferee)
            mem_w8(A_PAUSE_PAD_COUNT, (u8)(mem_u8(A_PAUSE_PAD_COUNT) + 1));
    }
    s32 players = mem_s8(A_PAUSE_PAD_COUNT);
    mem_w16(A_PAUSE_MASK, 0);
    if (players != 0) {
        // sltu: the count compares unsigned.
        for (u32 i = 0; i < (u32)players; i++) {
            s32 pad = mem_s32(A_SLOT_PAD_IN + 4 * i);
            if (pad != slot_control::Cpu)
                mem_w16(A_PAUSE_MASK, (u16)(mem_u16(A_PAUSE_MASK) | (1u << ((u32)(pad - 1) & 31))));
        }
    }
    if (mem_s16(A_PAUSE_MASK) == 0)
        mem_w16(A_PAUSE_MASK, 15);
    if (g_match_type & match_type::GuestReferee)
        mem_w16(A_PAUSE_MASK, (u16)((u32)mem_u16(A_PAUSE_MASK) << 1 | 1));
    gfx_sync_reset();

    if (mem_s8(A_MATCH_LOOP_DONE) == 0) {
        do {
            pads_read(0);
            if (mem_s16(A_PAUSE_STATE) == pause_result::Running) {
                if (!(g_match_type & match_type::Headless)) {
                    if (mem_s8(A_OPEN_FADE) != 0) {
                        s32 open_delay = mem_s8(A_OPEN_DELAY);
                        if (open_delay < 0)
                            mem_w8(A_OPEN_FADE, (u8)fade_out_step(255, 255, 255, 8));
                        else
                            mem_w8(A_OPEN_DELAY, (u8)(open_delay - 1));
                    }
                    // The match is over (flag 0x80): fade to white; done when the fade has finished.
                    if ((g_match_flags[1] & match_flags1::Ended) && fade_in_step(255, 255, 255, 8) == 0)
                        mem_w8(A_MATCH_LOOP_DONE, 1);
                } else if (g_match_flags[1] & match_flags1::Ended) {
                    mem_w8(A_MATCH_LOOP_DONE, 1);
                }
                bool area = false;
                if (match_area_exit_running()) {
                    if (mem_s16(A_AREA_REQUEST) != 0) {
                        area = true;
                    } else {
                        u16 entrance_wait = mem_u16(A_AREA_EXIT_WAIT);
                        if (entrance_wait == 0) {
                            rumble_reset(1);
                            fade_in_step(0, 0, 0, 32);
                        } else {
                            mem_w16(A_AREA_EXIT_WAIT, (u16)(entrance_wait - 1));
                        }
                    }
                }
                if (area || mem_s16(A_AREA_REQUEST) != 0) {
                    // An area change: fade to black, then reload the match in the new area.
                    if (fade_in_step(0, 0, 0, 48) == 0) {
                        mem_w16(A_AREA_FADE, 1);
                        mem_w16(A_AREA_REQUEST, 0);
                        pause_menu_free();  // a0 = the restart flag 0x80151EF0 (loaded first), which it does not read
                        match_free();
                        hand_meshes_free();
                        mem_w32(A_AREA_RELOADING, 1);
                        match_load(1);
                        hand_meshes_load(0);
                        match_setup(mem_s32(A_AREA_REQUEST_ARENA));
                        pause_menu_init();
                        mem_w32(A_AREA_RELOADING, 0);
                        mem_w16(A_AREA_EXIT_WAIT, 18);
                        rumble_reset(1);
                    }
                } else if (mem_s16(A_AREA_FADE) != 0) {
                    mem_w16(A_AREA_FADE, (u16)fade_out_step(0, 0, 0, 32));
                }
                if (mem_s8(A_MATCH_LOOP_DONE) == 0)
                    match_tick();
            }

            if (!(g_match_type & match_type::Headless)) {
                s32 menu_ret = pause_menu_update(mem_s16(A_PAUSE_PAD));
                mem_w16(A_PAUSE_STATE, (u16)menu_ret);
                s32 choice = (s16)menu_ret;
                if (choice >= pause_result::Resume) {
                    if (choice != pause_result::Resume) {
                        // 3: restart (match_main runs the match again); 5: quit; any other result >= 3 too (no flag).
                        // All start the 60-frame end timer.
                        if (choice == pause_result::Restart)
                            mem_w32(A_MATCH_RESTART, 1);
                        else if (choice == pause_result::Quit)
                            mem_w8(A_MATCH_QUIT, 1);
                        mem_w16(A_MATCH_END_TIMER, 60);
                    }
                    mem_w16(A_PAUSE_PAD, 0);
                }
            }

            bool stop_sfx = false;
            s32 end_timer = mem_s16(A_MATCH_END_TIMER);
            if (end_timer != 0) {
                if (end_timer >= 2) {
                    mem_w16(A_MATCH_END_TIMER, (u16)(end_timer - 1));
                } else {
                    // The timer stops at 1 (never decremented to 0): every frame from here until the white fade ends
                    // the loop: music off, match flag 0x80, audio_voices_stop(1, 60).
                    mem_w16(A_MUSIC_TRACK_START, 0);
                    mem_w16(A_MUSIC_TRACK, 0);
                    g_match_flags[1] |= match_flags1::Ended;
                    audio_voices_stop(1, 60);
                }
            } else if (g_match_type & match_type::Headless) {
                stop_sfx = true;
            } else {
                s32 pause_pad = mem_s16(A_PAUSE_PAD);
                if (pause_pad == 0) {
                    if (mem_s8(A_OPEN_FADE) == 0 && !(g_match_flags[1] & match_flags1::Ended) && mem_s16(A_PLAY_LOCK) == 0 &&
                        !any_wrestler_leaving_area()) {
                        if (!(g_match_type & match_type::Demo)) {
                            s32 n = mem_s8(A_PAUSE_PAD_COUNT);
                            if (n != 0) {
                                s32 mask = mem_s16(A_PAUSE_MASK);
                                for (u32 i = 0; i < (u32)n; i++) {
                                    // srav: an arithmetic shift of the sign-extended mask.
                                    if (((mask >> (i & 31)) & 1) && (g_pads[i].pressed & btn::Start))
                                        mem_w16(A_PAUSE_PAD, (u16)(i + 1));
                                }
                            }
                        } else {
                            // Type 0x2000000: any button ends the match in 5 frames.
                            for (u32 i = 0; i < 4; i++) {
                                if (g_pads[i].pressed & (btn::A | btn::B | btn::Z | btn::Start | btn::L | btn::R | btn::CButtons))
                                    mem_w16(A_MATCH_END_TIMER, 5);
                            }
                        }
                    }
                } else if (g_pads[pause_pad - 1].pressed & (btn::B | btn::Start)) {
                    // Start or B on the pausing pad: unpause.
                    mem_w16(A_PAUSE_PAD, 0);
                }
            }

            if (!stop_sfx && (g_match_type & match_type::Headless))
                stop_sfx = true;
            if (stop_sfx) {
                sfx_stop_all(0);
            } else {
                match_draw(mem_s16(A_PAUSE_STATE));
                if (mem_s8(A_MUSIC_ON) != 0) {
                    u8 fade;
                    if (mem_s16(A_RESULT_SHOWN) != 0) {
                        // The match is over.
                        if (mem_s16(A_ANIM_SOUND_ON) != 0 && match_hud_hidden())
                            mem_w16(A_ANIM_SOUND_ON, 0);
                        if (mem_s8(A_MATCH_QUIT) != 0 || mem_s16(A_MATCH_END_TIMER) != 0) {
                            mem_w16(A_MUSIC_TRACK, 0);
                        } else {
                            s32 theme_delay = mem_s8(A_THEME_DELAY);
                            if (theme_delay > 0)
                                mem_w8(A_THEME_DELAY, (u8)(theme_delay - 1));
                            else
                                mem_w16(A_MUSIC_TRACK, (u16)match_winner_theme_track());
                        }
                        fade = 8;
                    } else {
                        s32 track = music_selected();
                        mem_w16(A_MUSIC_TRACK, (u16)track);
                        if ((s16)track < 0) {
                            s32 hold = mem_s16(A_MUSIC_PICKED_HOLD);
                            if (hold < 0) {
                                mem_w16(A_MUSIC_TRACK, mem_u16(A_MUSIC_TRACK_START));
                            } else {
                                mem_w16(A_MUSIC_PICKED_HOLD, (u16)(hold - 1));
                                mem_w16(A_MUSIC_TRACK, mem_u16(A_MUSIC_PICKED_TRACK));
                            }
                            fade = 30;
                        } else {
                            mem_w16(A_MUSIC_PICKED_HOLD, 300);
                            fade = 8;
                            mem_w16(A_MUSIC_PICKED_TRACK, (u16)track);
                        }
                    }
                    mem_w8(A_MUSIC_FADE, fade);
                    music_update(mem_s16(A_MUSIC_TRACK), mem_s8(A_MUSIC_FADE), -128);
                } else if (mem_s16(A_PLAY_LOCK) == 0) {
                    mem_w8(A_MUSIC_ON, 1);
                    mem_w16(A_MUSIC_TRACK, mem_u16(A_MUSIC_TRACK_START));
                }
            }
        } while (mem_s8(A_MATCH_LOOP_DONE) == 0);
    }

    // The end of the match.
    if (!(g_match_type & match_type::Headless)) {
        // The end timer was started (it stays at 1) without a quit: a restart, another pause option, or a
        // 0x2000000 button exit: no result.
        if (mem_s8(A_MATCH_QUIT) == 0 && mem_s16(A_MATCH_END_TIMER) != 0)
            mem_w32(A_RESULT_CAUSE, 0);
        sfx_stop_all(0);
        if (mem_s16(A_MUSIC_TRACK) < 22) {
            music_update(0, 0, 0);
            audio_voices_stop(3, 2);
        }
    }
    if (g_match_type & match_type::Demo) {
        audio_voices_stop(3, 4);
        gfx_sync_reset();
    }
    rumble_reset(1);
    for (u32 i = 0; i < 3; i++) {
        pads_read(0);
        gfx_sync_reset();
    }
    match_unload();
    pause_menu_free();  // a0 = the restart flag 0x80151EF0, which it does not read
    match_free();
    hand_meshes_free();
}

// N64 0x800DBA88: the winner's theme for the end of the match.
// - Under rule 0x100000 without bit 0 (slot 0 did not win): track 10.
// - Else the last winning slot in the result cause's bits 0-3 (0x800A10EC); the slot's name (roster_name_id /
//   roster_name_bank) gives its track (roster_theme_track).
// - A name id of 0 or less, no winner, or a track outside 23-79 gives track 22.
s32 match_winner_theme_track() {
    s32 slot = -1;
    if ((g_match_rules & match_rules::Survival) && !(mem_u32(A_RESULT_CAUSE) & result_cause::Slot0Won))
        return 10;
    u32 bits = mem_u32(A_RESULT_CAUSE);
    for (u32 i = 0; i < 4; i++) {
        if (bits & (1u << i))
            slot = (s32)i;
    }
    s32 winner = (s16)slot;
    s32 name = 0, bank;
    if (winner >= 0) {
        name = roster_name_id(winner);
        bank = roster_name_bank(winner);
    } else {
        bank = 0;
    }
    if ((s16)name <= 0)
        return 22;
    s32 track = roster_theme_track((s16)name, (s16)bank);
    if ((u16)(track - 23) < 57)
        return (s16)track;
    return 22;
}

// N64 0x800DBB80: empty (match_tick calls it at phase timer 90 of the end).
void match_tick_stub() {}

// N64 0x800E1980: sets up the match's scene for `arena`.
// - The graphics thread (480), the cameras (0x80158EB0 / 0x80158EB8) from the default view (eye 0, 400, -500 to
//   target 0, 150, 0: camera_set negates z), the light (0, 400, 0), the view angle 0 and the camera floats at
//   0x80159020-0x80159050.
// - The arena and its props.
// - For all four slots: a model (wrestler_model_load with the name 0x8016B920 when > 0, else 1 with bank 0; the bank
//   from 0x8015961C, 0 when negative), the slot's placement point (A_SLOT_POINTS) cleared, the
//   floor snap and node tree, the model pose; slots with name < 0 are then hidden.
// - Then the fade quad (black during an area-change reload, else white; alpha 0x80158F13), the rumble patterns
//   cleared, the HUD, the text layer.
// - The camera mode and the replay option (0x800A946A, 1 = instant replays off): both 1, except in a ring arena (< 10)
//   in a 0x1000 match without 0x10000 / 0x80000: there mode 0 and the option as saved (0x80159076) before any reload.
void match_setup(s32 arena) {
    mem_w16(A_TLUT_GREYSCALE, 0);
    gfx_thread_init();  // the original passes a0 = 480; gfx_thread_init (0x80001340) never reads it
    gfx_frame_clear(A_CAMS, A_CAMS + 8);
    anim_system_init();
    mem_w16(A_WRESTLER_COUNT, 0);
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_u16(A_WRESTLER_COUNT) + 1));
    }
    mem_w32(A_CAM_OUT, 0);
    mem_w32(A_CAM_OUT + 0xC, 0);
    mem_w32(A_CAM_OUT + 0x14, 0);
    mem_wf32(A_CAM_OUT + 4, 400.0f);
    mem_wf32(A_CAM_OUT + 8, 500.0f);
    mem_wf32(A_CAM_OUT + 0x10, 150.0f);
    camera_set(A_CAM_OUT);
    camera_set_view(A_CAMS, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    camera_set_view(A_CAMS + 8, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8), mem_f32(A_CAM_VIEW_TARGET),
                    mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    vec3_set(A_MATCH_LIGHT_POS, 0.0f, 400.0f, 0.0f);
    lights_init();
    mem_wf32(A_CAM_ROLL, 0.0f);
    mem_w16(A_CAM_REQUEST, 0);
    mem_w16(A_MUSIC_SELECTED, 0xFFFF);
    static const f32 kCamFloats[12] = {0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f};
    for (u32 k = 0; k < 12; k++)
        mem_wf32(A_CAM_CUR + 4 * k, kCamFloats[k]);
    mem_wf32(A_CAM_PULL, 16.0f);
    arena_build((s16)arena);
    arena_props_build();
    ladder_models_build();  // 0x8002585C (the old stub called it sub_8002585C)
    barrier_update();
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(A_SLOT_ROSTER + 2 * i) > 0) {
            name = mem_u16(A_SLOT_ROSTER + 2 * i);
            u16 bank = mem_u16(A_SLOT_BANK + 2 * i);
            mem_w16(A_MODEL_BANK + 2 * i, bank);
            if ((s16)bank < 0)
                mem_w16(A_MODEL_BANK + 2 * i, 0);
        } else {
            name = 1;
            mem_w16(A_MODEL_BANK + 2 * i, 0);
        }
        s32 slot = (s16)i;
        for (u32 k = 0; k < 5; k++)
            mem_w32(A_SLOT_POINTS + 20 * i + 4 * k, 0);
        wrestler_model_load(slot, (s16)name, mem_s16(A_MODEL_BANK + 2 * i));
        u32 nodes = A_MODEL_NODES + 6160 * i;
        node_floor_place(nodes, A_SLOT_POINTS + 20 * i);
        node_tree_update(nodes);
        wrestler_model_update(slot, 90.0f, 0.0f);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(A_FADE_ALPHA, 255);
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);
    if (mem_u32(A_AREA_RELOADING) != 0)
        fade_quad_build(A_FADE_NODE, 0, 0, 0, mem_u8(A_FADE_ALPHA + 1));
    else
        fade_quad_build(A_FADE_NODE, 255, 255, 255, mem_u8(A_FADE_ALPHA + 1));
    node_tree_update(A_FADE_NODE);
    rumble_patterns_clear();
    hud_init(mem_u8(A_HUD_ARG));
    text_layer_build();
    if (mem_u32(A_AREA_RELOADING) == 0)
        mem_w16(A_OPT_REPLAY_OFF_SAVED, mem_u8(A_OPT_REPLAY_OFF));
    u8 replay_off;
    if (arena >= arena_id::FirstBackstage || (g_match_type & match_type::Cage) || (g_match_type & (match_type::Singles | match_type::GuestReferee)) != match_type::Singles) {
        camera_mode_set(1);
        replay_off = 1;
    } else {
        replay_off = (u8)mem_u16(A_OPT_REPLAY_OFF_SAVED);
        mem_w16(A_CAM_MODE, 0);
    }
    mem_w8(A_OPT_REPLAY_OFF, replay_off);
}

// N64 0x800E1E60: draws a frame. `paused` is the pause state (0x80151EDC).
// - The HUD-hidden byte, the camera, the view and projection matrices of this frame's camera record (the
//   roll in radians, eye and target), the barrier; the arena ticks unless paused.
// - Per slot with a name: its nodes' draw modes, its limb shadows (at 90 over the ring or a raised floor, else at 0 or,
//   when its model z is past 800, arena_ramp_height), and the light on one of them, rotating with the frame
//   count (frame % slots == the slot's place among the present ones).
// - Objects unless paused (and, with the HUD hidden, only on frames that show a new recorded frame:
//   g_frame_bits 0x40000), the rumble patterns and crowd sound, the draw records' depth keys and their sort, the
//   HUD, the results page, the hand meshes (hand_meshes_update) and the wrestlers' model loading step.
// - gfx_sync, then flips the camera record and counts the frame.
void match_draw(s32 paused) {
    mem_w8(A_HUD_HIDDEN, (u8)match_hud_hidden());
    s32 pause_state = (s16)paused;
    camera_update(pause_state);
    s32 cam_index = mem_s32(A_CAM_INDEX);
    f32 angle = (f32)((f64)mem_f32(A_CAM_ROLL) * mem_f64(0x8014E250));  // pi / 180 (double)
    camera_view_build_no_horizon(A_CAMS + ((u32)cam_index << 3), angle, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8),
              mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    barrier_update();
    if (pause_state == pause_result::Running)
        arena_tick();
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        s32 slot = (s16)i;
        wrestler_node_modes_pick(slot);
        f32 lift = 0.0f;
        if (800.0f < g_models[i].translation.z)
            lift = arena_ramp_height((s32)i);
        wrestler_model_update(slot, 90.0f, lift);
        // divu: the frame count and the slot count (sign-extended s16) divide unsigned; the slot count is not 0 here.
        u32 n = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (NM_REMU(mem_u32(A_FRAME_COUNT), n) == present)
            light_set(A_MODEL_NODES + 6160 * i, A_MATCH_LIGHT_POS, mem_u8(0x80144CA6), mem_u8(0x80144CA7));
        present++;
    }
    if ((paused & 0xFFFF) == pause_result::Running) {
        if (mem_s8(A_HUD_HIDDEN) == 0 || replay_new_frame())
            objects_draw();
    }
    rumble_patterns_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));
    scene_depth_update();
    scene_nodes_sort(1);
    hud_draw_all(pause_state);
    text_layer_draw();
    hand_meshes_update();
    wrestler_models_load_tick();
    gfx_sync(A_CAMS + ((u32)mem_s32(A_CAM_INDEX) << 3));
    mem_w32(A_CAM_INDEX, mem_u32(A_CAM_INDEX) ^ 1);
    mem_w32(A_FRAME_COUNT, mem_u32(A_FRAME_COUNT) + 1);
}

// N64 0x800E2110: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x800A10CC bytes), the
// props, the weapon models, the fade node's buffers, the rumble patterns, the arena, the HUD and the match texts.
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        wrestler_model_free((s16)i);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);
    }
    arena_props_free();
    ladder_models_free();
    node_free_buffers(A_FADE_NODE);
    rumble_patterns_stop();
    arena_free();
    anim_system_free();
    hud_free_nodes();
    match_texts_free();
    mem_w16(A_TLUT_GREYSCALE, 0);
}

// N64 0x80113E30: loads the match's logic side.
// - Always: phase 0, g_tables_intact = 127, the collision segments.
// - On an area change (`reload` != 0): only match flag 0x02, the arena put back from 0x80159670 and one match_tick.
// - Otherwise:
//   - the buffers (180000 bytes; the move records, 36 bytes each), the arena (0x800A10F1) in g_arena and two
//     copies, the match RNG seeded from rng_main, skipping (sum of the four name ids & 31) draws;
//   - the match flags cleared; type 0x2000000: time-limit option 7 and 3 in 0x8009ED10-16;
//   - type bit 0x4000000 is recomputed: set for an elimination (0x4000) with a line-up count at 0x8009ED24;
//   - per slot the name ids and banks, the record cleared; the files 494, 496, 498-503, 495 (the move records) and
//     497; match_load_wrestlers;
//   - per slot: role_flags / entrant_flags cleared, attrs, the size from the name; in a singles match (0x1000, not
//     0x10000 / 0x80000) slots 2-3 get role_flags 1 (ringside ally) when the regular partner in slot & 1's attrs
//     (+0x2E, bank +0x33) is this slot's name and bank and type 0x400000 is off, else e9 = f1 = 2 (run-in);
//     slot 3 of a 0x20000 match gets e9 = f1 = 2 unless 0x80000;
//   - then the pads, falls, fall times, tallies, elimination masks and result flags.
void match_load(s32 reload) {
    g_match_phase = 0;
    mem_w8(A_TABLES_INTACT, 127);
    collision_segments_init();
    if (reload != 0) {
        g_match_flags[0] |= match_flags0::AreaChange;
        mem_w32(A_ARENA, mem_u32(A_NEXT_ARENA));
        match_tick();
        return;
    }
    mem_w32(A_REPLAY_BUF, heap_alloc(180000));
    mem_w32(A_MOVE_RECORDS, heap_alloc(mem_u32(A_MOVE_COUNT) * 36));
    u32 arena = mem_u8(A_MATCH_ARENA);
    u32 sum = mem_u32(A_SLOT_ROSTER_IN) + mem_u32(A_SLOT_ROSTER_IN + 4) + mem_u32(A_SLOT_ROSTER_IN + 8) +
              mem_u32(A_SLOT_ROSTER_IN + 12);
    mem_w32(A_ARENA_BD5A0_COPY, mem_u8(0x800BD5A0));
    mem_w32(A_ARENA, arena);
    mem_w32(A_NEXT_ARENA, arena);
    mem_w32(A_PREV_ARENA, arena);
    rng_seed_match((s32)(sum & 0x1F));
    u32 type = g_match_type;
    mem_w16(A_CPU_TOGGLE_UNLOCK, 0);
    g_match_flags[1] = 0;
    g_match_flags[0] = 0;
    if (type & match_type::Demo) {
        mem_w8(A_TIME_LIMIT, time_limit::Min1);
        u32 level_addr = A_ED16;  // written from the top down, as the asm walks it
        for (s32 k = 3; k >= 0; k--, level_addr -= 2)
            mem_w16(level_addr, cpu_level::Hard);
    }
    u32 old_type = g_match_type;
    g_match_type = old_type & ~match_type::LineUps;
    if ((old_type & match_type::Elimination) && mem_u8(A_LINEUP_SIZE) != 0)
        g_match_type = (old_type & ~match_type::LineUps) | match_type::LineUps;
    for (u32 i = 0; i < 4; i++) {
        u32 name = mem_u32(A_SLOT_ROSTER_IN + 4 * i);
        mem_w16(A_SLOT_ROSTER_LOADED + 2 * i, (u16)name);
        mem_w16(A_SLOT_ROSTER + 2 * i, (u16)name);
        mem_w16(A_SLOT_BANK + 2 * i, (u16)mem_u32(A_SLOT_BANK_IN + 4 * i));
        std::memset(&g_wrestlers[i], 0, sizeof(Wrestler));  // mem_zero (0x80036A30), 856 bytes
    }
    u32 info[10][4];  // file_read's info records (sp+16, +32, ... +160)
    file_read(info[0], 494, A_GENERIC_MOVES);
    file_read(info[1], 496, A_MOVE_ANIM_BASES);
    file_read(info[2], 498, A_BUILD_MOVE_VARIANTS);
    file_read(info[3], 499, 0x80090E70);
    file_read(info[4], 500, 0x80091140);
    file_read(info[5], 501, 0x80091410);
    file_read(info[6], 502, 0x800916E0);
    file_read(info[7], 503, 0x800919B0);
    file_read(info[8], 495, mem_u32(A_MOVE_RECORDS));
    file_read(info[9], 497, A_ANIM_MOVE_RECORD_IDS);
    match_load_wrestlers();
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->role_flags = 0;
        w->entrant_flags = 0;
        w->attrs = A_ATTRS + ((u32)i << 6);
        s32 name = mem_s16(A_SLOT_ROSTER + 2 * (u32)i);
        if (name != -1)
            wrestler_set_size(w, name, mem_s16(A_SLOT_BANK + 2 * (u32)i));
        u32 type_bits = g_match_type;
        if ((type_bits & (match_type::Singles | match_type::Cage)) == match_type::Singles && !(type_bits & match_type::GuestReferee) && i >= 2) {
            u32 partner_offset = (u32)(i & 1) << 6;
            if (!(type_bits & match_type::Championship) && mem_s16(A_ATTRS + offsetof(WrestlerAttrs, partner_id) + partner_offset) == mem_s16(A_SLOT_ROSTER_LOADED + 2 * (u32)i) &&
                (u32)mem_u8(A_ATTRS + offsetof(WrestlerAttrs, partner_attire) + partner_offset) == mem_u32(A_SLOT_BANK_IN + 4 * (u32)i)) {
                w->role_flags = role_flags::RingsideAlly;
            } else {
                w->role_flags = role_flags::RunIn;
                w->entrant_flags = entrant_flags::FreshRunIn;
            }
            type_bits = g_match_type;
        }
        if (((type_bits >> 17) & 1) && i == 3 && !(type_bits & match_type::GuestReferee)) {
            w->role_flags = role_flags::RunIn;
            w->entrant_flags = entrant_flags::FreshRunIn;
        }
    }
    for (u32 i = 0; i < 4; i++) {
        mem_w32(A_SLOT_PAD + 4 * i, mem_u32(A_SLOT_PAD_IN + 4 * i));
        mem_w32(A_FALLS_WON + 4 * i, 0);
        mem_w32(A_FALL_TIMES + 4 * i, 0xFFFFFFFF);
        mem_w32(A_FALL_TALLIES + 0x18 + 28 * i, i);
    }
    mem_w32(A_ENTRANTS_OUT, 0);
    mem_w32(A_ENTRANTS_OUT + 4, 0);
    mem_w32(A_ENTRANTS_OUT + 8, 0);
    mem_w32(A_ENTRANTS_OUT + 12, 0);
    mem_w32(A_RESULT_FLAGS, 0);
}

// N64 0x80114348: per slot with a name (0x8016B570 != -1): its attribute data (slot_load_b into the slot's
// 64-byte attribute record) and move set (moveset_unpack, which also sets that record's has-move bits)
// from the roster records (276 bytes each).
// - In an elimination match (0x4000) the record is team_member's: with line-ups (0x4000000) team_member is the sum
//   of the line-up counts of the pads before this one and team_end that plus this pad's; else team_member is the
//   slot.
// - Otherwise the record is the slot's.
void match_load_wrestlers() {
    for (s32 i = 0; i < 4; i++) {
        u32 attrs = A_ATTRS + 64 * (u32)i;
        if (mem_s16(A_SLOT_ROSTER_LOADED + 2 * (u32)i) == -1)
            continue;
        Wrestler *w = &g_wrestlers[i];
        if (g_match_type & match_type::Elimination) {
            if (g_match_type & match_type::LineUps) {
                s32 sum = 0;
                for (s32 j = 0; j < i; j++)
                    sum += mem_u8(A_LINEUP_SIZE + (u32)j);
                w->team_member = (u8)sum;
                w->team_end = (u8)(mem_u8(A_LINEUP_SIZE + (u32)i) + sum);
            } else {
                w->team_member = (u8)i;
            }
            slot_load_b(i, A_ROSTER_RECORD_DATA + 276u * w->team_member);
            moveset_unpack(i, A_ROSTER_RECORDS + 276u * w->team_member, attrs);
        } else {
            slot_load_b(i, A_ROSTER_RECORD_DATA + 276u * (u32)i);
            moveset_unpack(i, A_ROSTER_RECORDS + 276u * (u32)i, attrs);
        }
    }
}

// N64 0x801144E4: frees match_load's two buffers.
void match_unload() {
    heap_free(mem_u32(A_REPLAY_BUF));
    heap_free(mem_u32(A_MOVE_RECORDS));
}

// N64 0x80116328: records an abandoned match: a fall with no winners or losers (four -1s for both), cause 0x1400,
// with the stats; and no results copy (0x8015920C = 1).
void match_abort_draw() {
    s32 none[4] = {-1, -1, -1, -1};
    match_record_fall(none, none, result_cause::Draw | result_cause::MatchOver, 1);
    mem_w32(A_NO_RESULTS, 1);
}

// N64 0x8012DAF0: links the collision quads and computes their planes.
// - For each list in the table 0x8014D06C (each list's first entry is taken without a 0 check): each quad's normal
//   (+0x18) through its first three s16 points (+0, +6, +12), and the previous quad's next pointer (+0x2C) set to it.
// - Then puts back the wall-group ends, floor-table groups and AI wall-set slot that arena_zones_swap changes
//   (0x80147C40 and others), and sets 0x80147120 = 4385 in a ladder match (0x100000), else 512.
void collision_segments_init() {
    if (mem_u32(A_SEG_LISTS) != 0) {
        u32 i = 0;
        do {
            u32 list = mem_u32(A_SEG_LISTS + i);
            u32 prev = 0;
            u32 quad = mem_u32(list);
            do {
                if (prev != 0)
                    mem_w32(prev + 44, quad);
                Vec3 a, b, c, normal;
                vec_from_s16_mem(quad, &a);
                vec_from_s16_mem(quad + 6, &b);
                vec_from_s16_mem(quad + 12, &c);
                plane_normal(&a, &b, &c, &normal);
                mem_wf32(quad + 24, normal.x);
                mem_wf32(quad + 28, normal.y);
                mem_wf32(quad + 32, normal.z);
                prev = quad;
                list += 4;
                quad = mem_u32(list);
            } while (quad != 0);
            i += 4;
        } while (mem_u32(A_SEG_LISTS + i) != 0);
    }
    u32 type = g_match_type;
    mem_w32(A_WALLGROUP_APRON_LAST, 0x80147A50);
    mem_w32(A_FLOOR_AREA0_PLACE40_GROUP, 0x80147E74);
    mem_w32(A_FLOOR_AREA12, 0x8014B88C);
    mem_w32(A_WALLGROUP_PLACE100, 0x8014B470);
    mem_w32(A_WALLGROUP_PLACE100_LAST, 0x8014B500);
    mem_w32(A_WALLGROUP_PLACE200, 0x8014C1F8);
    mem_w32(A_WALLGROUP_PLACE200_LAST, 0x8014C288);
    mem_w32(A_WALLGROUP_OBJ5, 0x8014C078);
    mem_w32(A_WALLGROUP_OBJ5_LAST, 0x8014C108);
    mem_w32(A_WALLGROUP_OBJ6, 0x8014C138);
    mem_w32(A_WALLGROUP_OBJ6_LAST, 0x8014C1C8);
    mem_w32(A_FLOOR_AREA15, 0x8014C588);
    mem_w32(A_AI_WALLSET_AREA12_PLACE100, A_WALLGROUP_PLACE100);
    mem_w16(A_LADDER_WORD, (type & match_type::Ladder) ? 4385 : 512);
}

// N64 0x8012DF70: seeds the match RNG from rng_main: the state, `skip` more rng_main draws thrown away, the increment
// (odd), then the 32-entry pool from rng_match.
void rng_seed_match(s32 skip) {
    g_rng_match_state = rng_main();
    for (s32 i = 0; i < skip; i++)
        rng_main();
    g_rng_match_inc = rng_main() | 1;
    for (u32 i = 0; i < 32; i++)
        g_rand_pool[i] = (s16)rng_match();
}

// N64 0x8013CAF0: reads wrestler data file `file` (u16) into a 256-byte stack buffer and unpacks it into the slot's
// 64-byte attribute record (0x8009FE78 + 64 x slot). No caller.
void slot_load_a(s32 slot, s32 file) {
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, A_STACK + 16);
    wrestler_data_unpack(A_ATTRS + ((u32)slot << 6), A_STACK + 16);
}

// N64 0x8013CB60: reads move-set file `file` (u16) into a 256-byte stack buffer and unpacks it for the slot
// (moveset_unpack with `attrs`). No caller.
void moveset_load(s32 slot, s32 file, u32 attrs) {
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, A_STACK + 16);
    moveset_unpack(slot, A_STACK + 16, attrs);
}

}  // namespace nm
