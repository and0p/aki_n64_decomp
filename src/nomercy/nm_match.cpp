// The match's outer layer: the loop around match_tick (start, the per-frame fades, pause, music, the area-change
// reload, the end), loading and freeing a match, its set-up and its per-frame draw. Static port from the asm, not yet
// run against a recording. Drawing, sound and file calls are main-segment functions declared in nm_match.h.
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
    A_OPEN_FADE = 0x80151ED0,     // s8: the opening white fade runs (fade_out_step's result)
    A_OPEN_DELAY = 0x80151ED1,    // s8: frames before the opening fade starts
    A_MUSIC_ON = 0x80151ED2,      // s8: the match music has started
    A_MUSIC_FADE = 0x80151ED3,    // s8: fade frames passed to music_update (30 or 8)
    A_THEME_DELAY = 0x80151ED4,   // s8: frames after the match is over before the winner's theme (90)
    A_QUIT = 0x80151ED5,          // s8: pause option 5 (quit)
    A_LOOP_DONE = 0x80151ED6,     // s8: leave the frame loop
    A_PLAYERS = 0x80151ED7,       // s8: pads that can pause (1, 2 under 0x1000, 3 under 0x28000, 4 under 0x6000, +1 under 0x80000)
    A_TRACK_START = 0x80151ED8,   // u16: the match's track (0x800A10F0)
    A_TRACK = 0x80151EDA,         // s16: the track music_update plays
    A_PAUSED = 0x80151EDC,        // s16: pause_menu_update's result (0 playing)
    A_PAUSE_PAD = 0x80151EDE,     // s16: the pad (1-4) that paused, 0 none
    A_PAUSE_MASK = 0x80151EE0,    // u16: bit per pad that may pause
    A_END_TIMER = 0x80151EE2,     // s16: frames until the loop ends (60 after quit / restart, 5 on a button)
    A_EE4 = 0x80151EE4,           // u16: cleared at start; not read here
    A_AREA_FADE = 0x80151EE6,     // s16: the black fade back in after an area change runs
    A_PICKED_TRACK = 0x80151EE8,  // u16: the last track music_selected gave
    A_PICKED_HOLD = 0x80151EEA,   // s16: frames to keep A_PICKED_TRACK once music_selected gives -1 (300)
    A_ENTRANCE_WAIT = 0x80151EEC, // u16: frames of an entrance (area walk-in) before the screen fades in (18)
    A_RESTART = 0x80151EF0,       // s32: match_main runs the match again (pause option 3)
    A_NEXT_AREA = 0x80151EF4,     // s32: the area to load (match_request)
    A_AREA_REQUEST = 0x80151EF8,  // s16: an area change was asked for (match_request)

    A_MATCH_TRACK = 0x800A10F0,   // u8: the match's music track (set outside the match)
    A_MATCH_ARENA = 0x800A10F1,   // u8: the match's arena (set outside the match)
    A_RESULT_CAUSE = 0x800A10EC,  // u32: the last fall's cause word; bits 0-3 the winning slots
    A_SLOT_SHOWN = 0x800A10CC,    // u8[4]: cleared per slot when its model is (re)built or freed
    A_SOUND_ON = 0x8009EDD4,      // s16: animation sound events play (nm_model.cpp)
    A_SLOT_PADS_IN = 0x800A6028,  // s32[4]: the pad (1-4) driving each slot, 0 none (set outside the match); A_SLOT_PAD the copy
    A_RESULT_SHOWN = 0x801594D0,  // s16: the match is over (hud_result_message)
    A_RESULT_SHOWN_B = 0x801594D4, // s16: set with it
    A_END_ARENA_WORD = 0x801594D2, // u16
    A_RELOADING = 0x801594D8,     // s32: 1 while an area change reloads the match
    A_HUD_HIDDEN = 0x800A98C0,    // s8: match_hud_hidden this frame

    // Names per slot.
    A_SLOT_NAME_IN = 0x800A4038,  // s32[4]: each slot's name id, -1 empty (set outside the match)
    A_SLOT_BANK_IN = 0x800A8958,  // s32[4]: each slot's name bank
    A_SLOT_NAME0 = 0x8016B570,    // s16[4]: the name ids as loaded (-1 empty)
    A_SLOT_NAME = 0x8016B920,     // s16[4]: the name ids (-1 empty)
    A_SLOT_BANK = 0x8015961C,     // s16[4]: the name banks
    A_MODEL_BANK = 0x800A9946,    // s16[4]: the bank each model was built with (0 when negative)
    A_ATTRS = 0x8009FE78,         // 64-byte attribute records per slot
    A_ROSTER_MOVES = 0x80097FE4,  // 276-byte roster records: the move set
    A_ROSTER_DATA = 0x8009809C,   // the same records + 0xB8: the attribute data
    A_LINEUP = 0x8009ED24,        // u8[4]: members in each pad's line-up (survival / elimination)

    // Buffers and tables match_load sets.
    A_BUF_A = 0x8016B57C,         // the 180000-byte buffer
    A_MOVE_RECORDS = 0x8016B344,  // the move records: 36 x the count at 0x80150A60
    A_MOVE_COUNT = 0x80150A60,
    A_B340 = 0x8016B340,          // s32: from 0x800BD5A0 (u8)
    A_ARENA_COPY = 0x80159670,    // s32: the arena a reload puts back
    A_ARENA_COPY_B = 0x8016B348,  // s32: the arena (area_change reads it)
    A_TABLES_INTACT = 0x8016B928, // u8: g_tables_intact
    A_B9CC = 0x8016B9CC,          // u16
    A_ED16 = 0x8009ED16,          // the last of s16[4] at 0x8009ED10: 3 each in a 0x2000000 match
    A_FALL_TIMES = 0x8009FE58,    // s32[4]: each loser's fall time
    A_FALLS_WON = 0x80159218,     // s32[4]: falls each slot has won
    A_END_WORDS = 0x80159228,     // u32[4]: the elimination masks
    A_RESULT_FLAGS = 0x8009FE68,  // u32
    A_TALLIES = 0x800A3DC0,       // 28 bytes a slot; +0x18 the slot
    A_NO_RESULTS = 0x8015920C,    // s32: the results copy at the end is skipped

    // Camera, lights, nodes.
    A_CAMS = 0x80158EB0,          // two 8-byte camera records, double-buffered by A_CAM_INDEX
    A_CAM_INDEX = 0x80144CA8,     // s32: 0 / 1
    A_FRAME_COUNT = 0x80144CAC,   // u32: drawn frames
    A_EYE = 0x80158FF4,           // f32[3] eye, then f32[3] target at 0x80159000 (camera_set)
    A_TARGET = 0x80159000,
    A_LIGHT_DIR = 0x8015900C,     // f32[3]
    A_VIEW_ANGLE = 0x8015901C,    // f32: degrees
    A_CAM_PARAMS = 0x80159058,    // f32[6]: eye, target (z negated by camera_set)
    A_JOINT_MIRROR = 0x80158EC0,  // 20 bytes a slot (camera_floor_snap / camera_update)
    A_WRESTLER_COUNT = 0x80158F10,    // s16: slots with a wrestler
    A_FADE_ALPHA = 0x80158F12,    // u16: 255; its low byte (0x80158F13) is the fade quad's alpha
    A_FADE_NODE = 0x80158F18,     // the full-screen fade quad node
    A_HUD_ARG = 0x80158F11,       // u8: hud_init's argument (the low byte of A_WRESTLER_COUNT: the slot count)
    A_CAM_MODE = 0x80159074,      // u16
    A_CAM_MODE_SAVED = 0x80159076, // u16
    A_CAM_OPTION = 0x800A946A,    // u8
    A_PICKED = 0x80159070,        // s16: music_selected's track
    A_MODEL_NODES = 0x80091CC0,   // g_model_nodes: 28 nodes x 220 bytes = 6160 a slot
    A_GFX_BUSY = 0x80047EB0,      // u16

    // Collision segment lists.
    A_SEG_LISTS = 0x8014D06C,     // u32[]: lists of quad pointers, each 0-terminated; the table is 0-terminated
    A_LADDER_WORD = 0x80147120,   // s16: 4385 in a ladder match, else 512

    // A stand-in for the caller's stack: the 256-byte file buffers live on the N64 stack, which has no address here,
    // and the unpackers read them from RAM.
    A_STACK = 0x807FF000,
};

}  // namespace

// N64 0x800D9960: the match. Runs match_globals_init (start, frame loop, end) again for as long as the restart flag
// 0x80151EF0 is set at the end; the flag is cleared before each run.
void match_main() {
    do {
        mem_w32(A_RESTART, 0);
        match_globals_init();
    } while (mem_u32(A_RESTART) != 0);
}

// N64 0x800D9990: the start of a match. Sets the loop's globals (opening fade on after 1 frame, music fade 30, theme
// delay 90, no track picked), music_update(0, 2, 0), four rounds of audio_voices_set(3, 2) / gfx_sync_reset, the pads
// (rumble_reset(0), mode 15), match_load(0), scene_setup(0), match_setup with the match's arena, the pause menu; then
// clears pause / quit / end and runs on into match_frame. The two are one function in the original (match_frame has
// no prologue: it uses this one's frame, and returns for it); IDA split it at 0x800D9AB0.
void match_globals_init() {
    u8 track = mem_u8(A_MATCH_TRACK);
    mem_w8(A_OPEN_FADE, 1);
    mem_w8(A_OPEN_DELAY, 1);
    mem_w8(A_MUSIC_FADE, 30);
    mem_w8(A_THEME_DELAY, 90);
    mem_w16(A_TRACK, 0);
    mem_w8(A_MUSIC_ON, 0);
    mem_w16(A_PICKED_TRACK, 0xFFFF);
    mem_w16(A_PICKED_HOLD, 0xFFFF);
    mem_w16(A_TRACK_START, track);
    music_update(0, 2, 0);
    for (u32 i = 0; i < 4; i++) {
        audio_voices_set(3, 2);
        gfx_sync_reset();
    }
    rumble_reset(0);
    pads_mode_set(15);
    match_load(0);
    scene_setup(0);
    match_setup(mem_u8(A_MATCH_ARENA));
    pause_menu();
    mem_w8(A_PLAYERS, 1);
    mem_w16(A_PAUSED, 0);
    mem_w16(A_PAUSE_PAD, 0);
    mem_w8(A_QUIT, 0);
    mem_w8(A_LOOP_DONE, 0);
    mem_w16(A_END_TIMER, 0);
    // Falls into 0x800D9AB0 with v0 = 18 and v1 = g_match_type (read just above; no call in between).
    match_frame();
}

// N64 0x800D9AB0: the rest of match_globals_init (not a function of its own): the frame loop and the end of the match.
// - Who may pause: A_PLAYERS by match type (0x6000: 4, 0x1000: 2, 0x28000: 3, else 1; one more under 0x80000 unless
//   0x6000), the mask of their pads from 0x800A6028 (15 when none); under 0x80000 the mask is shifted up with bit 0 set.
// - Each frame until A_LOOP_DONE: pads_read; while not paused (and not under match type 0x8000000) the opening white
//   fade (after A_OPEN_DELAY frames), the fade to white at the end (match flag 0x80; done when fade_in_step returns
//   0); entrances fade in from black after 18 frames; an area change (0x80151EF8) fades to black (48), frees and
//   reloads the match in the new area (match_load(1), match_setup(0x80151EF4)) and fades back in (A_AREA_FADE);
//   then match_tick. Then the pause menu (3 restart, 5 quit: 60 frames to the end; 2 resume), the end timer, the
//   pause button (Start, 0x1000, on an allowed pad, not at the end or with a wrestler leaving: flags8c 0x8000; any of
//   0xF03F ends a 0x2000000 match in 5 frames) and unpause (B or Start, 0x5000, on the pausing pad), match_draw, the music:
//   the picked track (held 300 frames after music_selected drops to -1) while the match runs, the winner's theme
//   (match_rule_slot) 90 frames after it is over.
// - The end: unless 0x8000000, an end timer still set without A_QUIT (a restart or other pause option) clears the
//   result cause; sounds stop, music off below track 22; voices, rumble, three pad reads, match_unload, pause_menu_free,
//   match_free, models_reset.
void match_frame() {
    mem_w16(A_EE4, 0);
    mem_w16(A_AREA_REQUEST, 0);
    mem_w16(A_AREA_FADE, 0);
    mem_w32(A_RELOADING, 0);
    mem_w16(A_ENTRANCE_WAIT, 18);
    u32 type = g_match_type;
    if (type & 0x6000) {
        mem_w8(A_PLAYERS, 4);
    } else {
        if (type & 0x1000)
            mem_w8(A_PLAYERS, 2);
        else if (type & 0x28000)
            mem_w8(A_PLAYERS, 3);
        if (g_match_type & 0x80000)
            mem_w8(A_PLAYERS, (u8)(mem_u8(A_PLAYERS) + 1));
    }
    s32 players = mem_s8(A_PLAYERS);
    mem_w16(A_PAUSE_MASK, 0);
    if (players != 0) {
        // sltu: the count compares unsigned.
        for (u32 i = 0; i < (u32)players; i++) {
            s32 pad = mem_s32(A_SLOT_PADS_IN + 4 * i);
            if (pad != 0)
                mem_w16(A_PAUSE_MASK, (u16)(mem_u16(A_PAUSE_MASK) | (1u << ((u32)(pad - 1) & 31))));
        }
    }
    if (mem_s16(A_PAUSE_MASK) == 0)
        mem_w16(A_PAUSE_MASK, 15);
    if (g_match_type & 0x80000)
        mem_w16(A_PAUSE_MASK, (u16)((u32)mem_u16(A_PAUSE_MASK) << 1 | 1));
    gfx_sync_reset();

    if (mem_s8(A_LOOP_DONE) == 0) {
        do {
            pads_read(0);
            if (mem_s16(A_PAUSED) == 0) {
                if (!(g_match_type & 0x8000000)) {
                    if (mem_s8(A_OPEN_FADE) != 0) {
                        s32 d = mem_s8(A_OPEN_DELAY);
                        if (d < 0)
                            mem_w8(A_OPEN_FADE, (u8)fade_out_step(255, 255, 255, 8));
                        else
                            mem_w8(A_OPEN_DELAY, (u8)(d - 1));
                    }
                    // The match is over (flag 0x80): fade to white; done when the fade has finished.
                    if ((g_match_flags[1] & 0x80) && fade_in_step(255, 255, 255, 8) == 0)
                        mem_w8(A_LOOP_DONE, 1);
                } else if (g_match_flags[1] & 0x80) {
                    mem_w8(A_LOOP_DONE, 1);
                }
                bool area = false;
                if (match_entrance_running()) {
                    if (mem_s16(A_AREA_REQUEST) != 0) {
                        area = true;
                    } else {
                        u16 t = mem_u16(A_ENTRANCE_WAIT);
                        if (t == 0) {
                            rumble_reset(1);
                            fade_in_step(0, 0, 0, 32);
                        } else {
                            mem_w16(A_ENTRANCE_WAIT, (u16)(t - 1));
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
                        models_reset();
                        mem_w32(A_RELOADING, 1);
                        match_load(1);
                        scene_setup(0);
                        match_setup(mem_s32(A_NEXT_AREA));
                        pause_menu();
                        mem_w32(A_RELOADING, 0);
                        mem_w16(A_ENTRANCE_WAIT, 18);
                        rumble_reset(1);
                    }
                } else if (mem_s16(A_AREA_FADE) != 0) {
                    mem_w16(A_AREA_FADE, (u16)fade_out_step(0, 0, 0, 32));
                }
                if (mem_s8(A_LOOP_DONE) == 0)
                    match_tick();
            }

            if (!(g_match_type & 0x8000000)) {
                s32 r = pause_menu_update(mem_s16(A_PAUSE_PAD));
                mem_w16(A_PAUSED, (u16)r);
                s32 p = (s16)r;
                if (p >= 2) {
                    if (p != 2) {
                        // 3: restart (match_main runs the match again); 5: quit; any other result >= 3 too (no flag).
                        // All start the 60-frame end timer.
                        if (p == 3)
                            mem_w32(A_RESTART, 1);
                        else if (p == 5)
                            mem_w8(A_QUIT, 1);
                        mem_w16(A_END_TIMER, 60);
                    }
                    mem_w16(A_PAUSE_PAD, 0);
                }
            }

            bool stop_sfx = false;
            s32 e = mem_s16(A_END_TIMER);
            if (e != 0) {
                if (e >= 2) {
                    mem_w16(A_END_TIMER, (u16)(e - 1));
                } else {
                    // The timer stops at 1 (never decremented to 0): every frame from here until the white fade ends
                    // the loop: music off, match flag 0x80, audio_voices_set(1, 60).
                    mem_w16(A_TRACK_START, 0);
                    mem_w16(A_TRACK, 0);
                    g_match_flags[1] |= 0x80;
                    audio_voices_set(1, 60);
                }
            } else if (g_match_type & 0x8000000) {
                stop_sfx = true;
            } else {
                s32 pp = mem_s16(A_PAUSE_PAD);
                if (pp == 0) {
                    if (mem_s8(A_OPEN_FADE) == 0 && !(g_match_flags[1] & 0x80) && mem_s16(A_RESULT_SHOWN_B) == 0 &&
                        !any_wrestler_flag8c_8000()) {
                        if (!(g_match_type & 0x2000000)) {
                            s32 n = mem_s8(A_PLAYERS);
                            if (n != 0) {
                                s32 mask = mem_s16(A_PAUSE_MASK);
                                for (u32 i = 0; i < (u32)n; i++) {
                                    // srav: an arithmetic shift of the sign-extended mask.
                                    if (((mask >> (i & 31)) & 1) && (g_pads[i].pressed & 0x1000))
                                        mem_w16(A_PAUSE_PAD, (u16)(i + 1));
                                }
                            }
                        } else {
                            // Type 0x2000000: any button ends the match in 5 frames.
                            for (u32 i = 0; i < 4; i++) {
                                if (g_pads[i].pressed & 0xF03F)
                                    mem_w16(A_END_TIMER, 5);
                            }
                        }
                    }
                } else if (g_pads[pp - 1].pressed & 0x5000) {
                    // Start or B on the pausing pad: unpause.
                    mem_w16(A_PAUSE_PAD, 0);
                }
            }

            if (!stop_sfx && (g_match_type & 0x8000000))
                stop_sfx = true;
            if (stop_sfx) {
                sfx_stop_all(0);
            } else {
                match_draw(mem_s16(A_PAUSED));
                if (mem_s8(A_MUSIC_ON) != 0) {
                    u8 fade;
                    if (mem_s16(A_RESULT_SHOWN) != 0) {
                        // The match is over.
                        if (mem_s16(A_SOUND_ON) != 0 && match_hud_hidden())
                            mem_w16(A_SOUND_ON, 0);
                        if (mem_s8(A_QUIT) != 0 || mem_s16(A_END_TIMER) != 0) {
                            mem_w16(A_TRACK, 0);
                        } else {
                            s32 d = mem_s8(A_THEME_DELAY);
                            if (d > 0)
                                mem_w8(A_THEME_DELAY, (u8)(d - 1));
                            else
                                mem_w16(A_TRACK, (u16)match_rule_slot());
                        }
                        fade = 8;
                    } else {
                        s32 t = music_selected();
                        mem_w16(A_TRACK, (u16)t);
                        if ((s16)t < 0) {
                            s32 h = mem_s16(A_PICKED_HOLD);
                            if (h < 0) {
                                mem_w16(A_TRACK, mem_u16(A_TRACK_START));
                            } else {
                                mem_w16(A_PICKED_HOLD, (u16)(h - 1));
                                mem_w16(A_TRACK, mem_u16(A_PICKED_TRACK));
                            }
                            fade = 30;
                        } else {
                            mem_w16(A_PICKED_HOLD, 300);
                            fade = 8;
                            mem_w16(A_PICKED_TRACK, (u16)t);
                        }
                    }
                    mem_w8(A_MUSIC_FADE, fade);
                    music_update(mem_s16(A_TRACK), mem_s8(A_MUSIC_FADE), -128);
                } else if (mem_s16(A_RESULT_SHOWN_B) == 0) {
                    mem_w8(A_MUSIC_ON, 1);
                    mem_w16(A_TRACK, mem_u16(A_TRACK_START));
                }
            }
        } while (mem_s8(A_LOOP_DONE) == 0);
    }

    // The end of the match.
    if (!(g_match_type & 0x8000000)) {
        // The end timer was started (it stays at 1) without a quit: a restart, another pause option, or a
        // 0x2000000 button exit: no result.
        if (mem_s8(A_QUIT) == 0 && mem_s16(A_END_TIMER) != 0)
            mem_w32(A_RESULT_CAUSE, 0);
        sfx_stop_all(0);
        if (mem_s16(A_TRACK) < 22) {
            music_update(0, 0, 0);
            audio_voices_set(3, 2);
        }
    }
    if (g_match_type & 0x2000000) {
        audio_voices_set(3, 4);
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
    models_reset();
}

// N64 0x800DBA88: the winner's theme for the end of the match. The last winning slot in the result cause's bits 0-3
// (0x800A10EC); under rule 0x100000 without bit 0 (slot 0 did not win) track 10. The slot's name (roster_name_id /
// roster_name_bank) gives its track (string_get_b); a name id of 0 or less, no winner, or a track outside 23-79 gives
// track 22.
s32 match_rule_slot() {
    s32 slot = -1;
    if ((g_match_rules & 0x100000) && !(mem_u32(A_RESULT_CAUSE) & 1))
        return 10;
    u32 bits = mem_u32(A_RESULT_CAUSE);
    for (u32 i = 0; i < 4; i++) {
        if (bits & (1u << i))
            slot = (s32)i;
    }
    s32 s = (s16)slot;
    s32 name = 0, bank;
    if (s >= 0) {
        name = roster_name_id(s);
        bank = roster_name_bank(s);
    } else {
        bank = 0;
    }
    if ((s16)name <= 0)
        return 22;
    s32 t = string_get_b((s16)name, (s16)bank);
    if ((u16)(t - 23) < 57)
        return (s16)t;
    return 22;
}

// N64 0x800DBB80: empty (match_tick calls it at phase timer 90 of the end).
void match_tick_stub() {}

// N64 0x800E1980: sets up the match's scene for `arena`: the graphics thread (480), the cameras (0x80158EB0 /
// 0x80158EB8) from the default view (eye 0, 400, -500 to target 0, 150, 0: camera_set negates z), the light (0, 400, 0), the view angle
// 0 and the camera floats at 0x80159020-0x80159050; the arena and its props; for all four slots a model (models_init
// with the name 0x8016B920 when > 0, else 1 with bank 0; the bank from 0x8015961C, 0 when negative), the camera's
// joint mirror cleared, the floor snap and node tree, the model pose; slots with name < 0 are then hidden. Then the fade quad (black during an area-change reload,
// else white; alpha 0x80158F13), voices, the HUD, the results screen, and the camera mode: 1 (byte 0x800A946A = 1)
// unless a ring arena (< 10) in a 0x1000 match without 0x10000 / 0x80000, which keeps the saved mode.
void match_setup(s32 arena) {
    mem_w16(A_GFX_BUSY, 0);
    gfx_thread_init();  // the original passes a0 = 480; gfx_thread_init (0x80001340) never reads it
    gfx_flag_clear(A_CAMS, A_CAMS + 8);
    anim_system_init();
    mem_w16(A_WRESTLER_COUNT, 0);
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_NAME + 2 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_u16(A_WRESTLER_COUNT) + 1));
    }
    mem_w32(A_CAM_PARAMS, 0);
    mem_w32(A_CAM_PARAMS + 0xC, 0);
    mem_w32(A_CAM_PARAMS + 0x14, 0);
    mem_wf32(A_CAM_PARAMS + 4, 400.0f);
    mem_wf32(A_CAM_PARAMS + 8, 500.0f);
    mem_wf32(A_CAM_PARAMS + 0x10, 150.0f);
    camera_set(A_CAM_PARAMS);
    camera_set_view(A_CAMS, mem_f32(A_EYE), mem_f32(A_EYE + 4), mem_f32(A_EYE + 8), mem_f32(A_TARGET),
                    mem_f32(A_TARGET + 4), mem_f32(A_TARGET + 8));
    camera_set_view(A_CAMS + 8, mem_f32(A_EYE), mem_f32(A_EYE + 4), mem_f32(A_EYE + 8), mem_f32(A_TARGET),
                    mem_f32(A_TARGET + 4), mem_f32(A_TARGET + 8));
    vec3_set(A_LIGHT_DIR, 0.0f, 400.0f, 0.0f);
    lights_init();
    mem_wf32(A_VIEW_ANGLE, 0.0f);
    mem_w16(A_END_ARENA_WORD, 0);
    mem_w16(A_PICKED, 0xFFFF);
    static const f32 kCamFloats[12] = {0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f};
    for (u32 k = 0; k < 12; k++)
        mem_wf32(0x80159024 + 4 * k, kCamFloats[k]);
    mem_wf32(0x80159020, 16.0f);
    arena_build((s16)arena);
    arena_props_build();
    weapon_models_build();  // 0x8002585C (the old stub called it sub_8002585C)
    barrier_update();
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(A_SLOT_NAME + 2 * i) > 0) {
            name = mem_u16(A_SLOT_NAME + 2 * i);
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
            mem_w32(A_JOINT_MIRROR + 20 * i + 4 * k, 0);
        models_init(slot, (s16)name, mem_s16(A_MODEL_BANK + 2 * i));
        u32 nodes = A_MODEL_NODES + 6160 * i;
        camera_floor_snap(nodes, A_JOINT_MIRROR + 20 * i);
        node_tree_update(nodes);
        wrestler_model_update(slot, 90.0f, 0.0f);
        mem_w8(A_SLOT_SHOWN + i, 0);
        if (mem_s16(A_SLOT_NAME + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(A_FADE_ALPHA, 255);
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);
    if (mem_u32(A_RELOADING) != 0)
        fade_quad_build(A_FADE_NODE, 0, 0, 0, mem_u8(A_FADE_ALPHA + 1));
    else
        fade_quad_build(A_FADE_NODE, 255, 255, 255, mem_u8(A_FADE_ALPHA + 1));
    node_tree_update(A_FADE_NODE);
    voices_reset();
    hud_init(mem_u8(A_HUD_ARG));
    results_screen_build();
    if (mem_u32(A_RELOADING) == 0)
        mem_w16(A_CAM_MODE_SAVED, mem_u8(A_CAM_OPTION));
    u8 option;
    if (arena >= 10 || (g_match_type & 0x10000) || (g_match_type & 0x81000) != 0x1000) {
        camera_mode_set(1);
        option = 1;
    } else {
        option = (u8)mem_u16(A_CAM_MODE_SAVED);
        mem_w16(A_CAM_MODE, 0);
    }
    mem_w8(A_CAM_OPTION, option);
}

// N64 0x800E1E60: draws a frame. `paused` is the pause state (0x80151EDC). The HUD-hidden byte, the camera, the draw
// call for this frame's camera record (the view angle in radians, eye and target), the barrier; the arena ticks
// unless paused. Per slot with a name: its shadow, its model (lifted by arena_ramp_height when its model z is past
// 800), and the light on one of them, rotating with the frame count (frame % slots == the slot's place among the
// present ones). Objects unless paused (and, with the HUD hidden, only under match flag 0x100), voices, shadows,
// scene nodes, the HUD, the results page, the scene and the wrestlers; gfx_sync, then flips the camera record and
// counts the frame.
void match_draw(s32 paused) {
    mem_w8(A_HUD_HIDDEN, (u8)match_hud_hidden());
    s32 p = (s16)paused;
    camera_update(p);
    s32 idx = mem_s32(A_CAM_INDEX);
    f32 angle = (f32)((f64)mem_f32(A_VIEW_ANGLE) * mem_f64(0x8014E250));  // pi / 180 (double)
    draw_call(A_CAMS + ((u32)idx << 3), angle, mem_f32(A_EYE), mem_f32(A_EYE + 4), mem_f32(A_EYE + 8),
              mem_f32(A_TARGET), mem_f32(A_TARGET + 4), mem_f32(A_TARGET + 8));
    barrier_update();
    if (p == 0)
        arena_tick();
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_NAME + 2 * i) < 0)
            continue;
        s32 slot = (s16)i;
        wrestler_shadow_place(slot);
        f32 lift = 0.0f;
        if (800.0f < g_models[i].translation.z)
            lift = arena_ramp_height((s32)i);
        wrestler_model_update(slot, 90.0f, lift);
        // divu: the frame count and the slot count (sign-extended s16) divide unsigned; the slot count is not 0 here.
        u32 n = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (mem_u32(A_FRAME_COUNT) % n == present)
            light_set(A_MODEL_NODES + 6160 * i, A_LIGHT_DIR, mem_u8(0x80144CA6), mem_u8(0x80144CA7));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if (mem_s8(A_HUD_HIDDEN) == 0 || match_flag_100())
            objects_draw();
    }
    voices_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));
    shadows_update();
    scene_nodes_select(1);
    hud_draw_all(p);
    results_page_draw();
    scene_draw();
    wrestler_models_draw();
    gfx_sync(A_CAMS + ((u32)mem_s32(A_CAM_INDEX) << 3));
    mem_w32(A_CAM_INDEX, mem_u32(A_CAM_INDEX) ^ 1);
    mem_w32(A_FRAME_COUNT, mem_u32(A_FRAME_COUNT) + 1);
}

// N64 0x800E2110: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x800A10CC bytes), the
// props, the weapon models, the fade node's buffers, the voices, the arena, the HUD and the match texts.
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        wrestler_model_free((s16)i);
        mem_w8(A_SLOT_SHOWN + i, 0);
    }
    arena_props_free();
    weapon_models_free();
    node_free_buffers(A_FADE_NODE);
    voices_stop();
    arena_free();
    hud_free_all();
    hud_free_nodes();
    match_texts_free();
    mem_w16(A_GFX_BUSY, 0);
}

// N64 0x80113E30: loads the match's logic side. Phase 0, g_tables_intact = 127, the collision segments. On an area
// change (`reload` != 0) only match flag 0x02, the arena put back from 0x80159670 and one match_tick. Otherwise: the
// buffers (180000 bytes; the move records, 36 bytes each), the arena (0x800A10F1) in g_arena and two copies, the
// match RNG seeded from rng_main, skipping (sum of the four name ids & 31) draws; the match flags cleared; type 0x2000000: time-limit option
// 7 and 3 in 0x8009ED10-16. Type bit 0x4000000 is recomputed: set for an elimination (0x4000) with a line-up count at
// 0x8009ED24. Per slot the name ids and banks, the record cleared; the files 494-503, 495 (the move records) and 497;
// match_load_wrestlers. Per slot: flags_e9 / flags_f1 cleared, attrs, the size from the name; in a tag match (0x1000,
// not 0x10000 / 0x80000) slots 2-3 get flags_e9 1 when the partner record (slot & 1) has the same name and bank and
// rule 0x400000 is off, else e9 = f1 = 2; slot 3 of a 0x20000 match gets e9 = f1 = 2 unless 0x80000. Then the
// pads, falls, fall times, tallies, elimination masks and result flags.
void match_load(s32 reload) {
    g_match_phase = 0;
    mem_w8(A_TABLES_INTACT, 127);
    collision_segments_init();
    if (reload != 0) {
        g_match_flags[0] |= 2;
        mem_w32(A_ARENA, mem_u32(A_ARENA_COPY));
        match_tick();
        return;
    }
    mem_w32(A_BUF_A, heap_alloc(180000));
    mem_w32(A_MOVE_RECORDS, heap_alloc(mem_u32(A_MOVE_COUNT) * 36));
    u32 arena = mem_u8(A_MATCH_ARENA);
    u32 sum = mem_u32(A_SLOT_NAME_IN) + mem_u32(A_SLOT_NAME_IN + 4) + mem_u32(A_SLOT_NAME_IN + 8) +
              mem_u32(A_SLOT_NAME_IN + 12);
    mem_w32(A_B340, mem_u8(0x800BD5A0));
    mem_w32(A_ARENA, arena);
    mem_w32(A_ARENA_COPY, arena);
    mem_w32(A_ARENA_COPY_B, arena);
    rng_seed_match((s32)(sum & 0x1F));
    u32 type = g_match_type;
    mem_w16(A_B9CC, 0);
    g_match_flags[1] = 0;
    g_match_flags[0] = 0;
    if (type & 0x2000000) {
        mem_w8(A_TIME_LIMIT, 7);
        u32 p = A_ED16;  // written from the top down, as the asm walks it
        for (s32 k = 3; k >= 0; k--, p -= 2)
            mem_w16(p, 3);
    }
    u32 t = g_match_type;
    g_match_type = t & 0xFBFFFFFF;
    if ((t & 0x4000) && mem_u8(A_LINEUP) != 0)
        g_match_type = (t & 0xFBFFFFFF) | 0x4000000;
    for (u32 i = 0; i < 4; i++) {
        u32 name = mem_u32(A_SLOT_NAME_IN + 4 * i);
        mem_w16(A_SLOT_NAME0 + 2 * i, (u16)name);
        mem_w16(A_SLOT_NAME + 2 * i, (u16)name);
        mem_w16(A_SLOT_BANK + 2 * i, (u16)mem_u32(A_SLOT_BANK_IN + 4 * i));
        std::memset(&g_wrestlers[i], 0, sizeof(Wrestler));  // mem_zero (0x80036A30), 856 bytes
    }
    u32 info[10][4];  // file_read's info records (sp+16, +32, ... +160)
    file_read(info[0], 494, 0x800A6040);
    file_read(info[1], 496, 0x8015A700);
    file_read(info[2], 498, 0x80090BA0);
    file_read(info[3], 499, 0x80090E70);
    file_read(info[4], 500, 0x80091140);
    file_read(info[5], 501, 0x80091410);
    file_read(info[6], 502, 0x800916E0);
    file_read(info[7], 503, 0x800919B0);
    file_read(info[8], 495, mem_u32(A_MOVE_RECORDS));
    file_read(info[9], 497, 0x80162A90);
    match_load_wrestlers();
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->flags_e9 = 0;
        w->flags_f1 = 0;
        w->attrs = A_ATTRS + ((u32)i << 6);
        s32 name = mem_s16(A_SLOT_NAME + 2 * (u32)i);
        if (name != -1)
            wrestler_set_size(w, name, mem_s16(A_SLOT_BANK + 2 * (u32)i));
        u32 mt = g_match_type;
        if ((mt & 0x11000) == 0x1000 && !(mt & 0x80000) && i >= 2) {
            u32 k = (u32)(i & 1) << 6;
            if (!(mt & 0x400000) && mem_s16(0x8009FEA6 + k) == mem_s16(A_SLOT_NAME0 + 2 * (u32)i) &&
                (u32)mem_u8(0x8009FEAB + k) == mem_u32(A_SLOT_BANK_IN + 4 * (u32)i)) {
                w->flags_e9 = 1;
            } else {
                w->flags_e9 = 2;
                w->flags_f1 = 2;
            }
            mt = g_match_type;
        }
        if (((mt >> 17) & 1) && i == 3 && !(mt & 0x80000)) {
            w->flags_e9 = 2;
            w->flags_f1 = 2;
        }
    }
    for (u32 i = 0; i < 4; i++) {
        mem_w32(A_SLOT_PAD + 4 * i, mem_u32(A_SLOT_PADS_IN + 4 * i));
        mem_w32(A_FALLS_WON + 4 * i, 0);
        mem_w32(A_FALL_TIMES + 4 * i, 0xFFFFFFFF);
        mem_w32(A_TALLIES + 0x18 + 28 * i, i);
    }
    mem_w32(A_END_WORDS, 0);
    mem_w32(A_END_WORDS + 4, 0);
    mem_w32(A_END_WORDS + 8, 0);
    mem_w32(A_END_WORDS + 12, 0);
    mem_w32(A_RESULT_FLAGS, 0);
}

// N64 0x80114348: per slot with a name (0x8016B570 != -1): its attribute data (slot_load_b) and move set
// (moveset_unpack into the slot's 64-byte attribute record) from the roster records (276 bytes each). In an
// elimination match (0x4000) the record is team_member's: with line-ups (0x4000000) team_member is the sum of the
// line-up counts of the pads before this one and team_size that plus this pad's; else team_member is the slot.
void match_load_wrestlers() {
    for (s32 i = 0; i < 4; i++) {
        u32 attrs = A_ATTRS + 64 * (u32)i;
        if (mem_s16(A_SLOT_NAME0 + 2 * (u32)i) == -1)
            continue;
        Wrestler *w = &g_wrestlers[i];
        if (g_match_type & 0x4000) {
            if (g_match_type & 0x4000000) {
                s32 sum = 0;
                for (s32 j = 0; j < i; j++)
                    sum += mem_u8(A_LINEUP + (u32)j);
                w->team_member = (u8)sum;
                w->team_size = (u8)(mem_u8(A_LINEUP + (u32)i) + sum);
            } else {
                w->team_member = (u8)i;
            }
            slot_load_b(i, A_ROSTER_DATA + 276u * w->team_member);
            moveset_unpack(i, A_ROSTER_MOVES + 276u * w->team_member, attrs);
        } else {
            slot_load_b(i, A_ROSTER_DATA + 276u * (u32)i);
            moveset_unpack(i, A_ROSTER_MOVES + 276u * (u32)i, attrs);
        }
    }
}

// N64 0x801144E4: frees match_load's two buffers.
void match_unload() {
    heap_free(mem_u32(A_BUF_A));
    heap_free(mem_u32(A_MOVE_RECORDS));
}

// N64 0x80116328: records an abandoned match: a fall with no winners or losers (four -1s for both), cause 0x1400,
// with the stats; and no results copy (0x8015920C = 1).
void match_abort_draw() {
    s32 none[4] = {-1, -1, -1, -1};
    match_record_fall(none, none, 0x1400, 1);
    mem_w32(A_NO_RESULTS, 1);
}

// N64 0x8012DAF0: links the collision quads and computes their planes. For each list in the table 0x8014D06C (each
// list's first entry is taken without a 0 check): each quad's normal (+0x18) through its first three s16 points (+0,
// +6, +12), and the previous quad's next pointer (+0x2C) set to it. Then the list heads (0x80147C40 and the others)
// and 0x80147120 = 4385 in a ladder match (0x100000), else 512.
void collision_segments_init() {
    if (mem_u32(A_SEG_LISTS) != 0) {
        u32 i = 0;
        do {
            u32 list = mem_u32(A_SEG_LISTS + i);
            u32 prev = 0;
            u32 q = mem_u32(list);
            do {
                if (prev != 0)
                    mem_w32(prev + 44, q);
                Vec3 a, b, c, n;
                vec_from_s16_mem(q, &a);
                vec_from_s16_mem(q + 6, &b);
                vec_from_s16_mem(q + 12, &c);
                plane_normal(&a, &b, &c, &n);
                mem_wf32(q + 24, n.x);
                mem_wf32(q + 28, n.y);
                mem_wf32(q + 32, n.z);
                prev = q;
                list += 4;
                q = mem_u32(list);
            } while (q != 0);
            i += 4;
        } while (mem_u32(A_SEG_LISTS + i) != 0);
    }
    u32 type = g_match_type;
    mem_w32(0x80147C40, 0x80147A50);
    mem_w32(0x8014CACC, 0x80147E74);
    mem_w32(0x8014CB94, 0x8014B88C);
    mem_w32(0x8014B5D8, 0x8014B470);
    mem_w32(0x8014B5DC, 0x8014B500);
    mem_w32(0x8014C39C, 0x8014C1F8);
    mem_w32(0x8014C3A0, 0x8014C288);
    mem_w32(0x8014C3A4, 0x8014C078);
    mem_w32(0x8014C3A8, 0x8014C108);
    mem_w32(0x8014C3AC, 0x8014C138);
    mem_w32(0x8014C3B0, 0x8014C1C8);
    mem_w32(0x8014CBD0, 0x8014C588);
    mem_w32(0x8014B61C, 0x8014B5D8);
    mem_w16(A_LADDER_WORD, (type & 0x100000) ? 4385 : 512);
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
