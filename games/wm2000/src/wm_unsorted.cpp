// wm_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_unsorted.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E1BC0: one run of the match: set-up, the frame loop and the tear-down (match_main calls it again while
// the restart flag 0x80153F10 is set). The job of No Mercy's match_run + match_frame, laid out as Revenge's
// match_run: each frame reads the pads, runs the opening white fade-out, the closing white fade-in (match flags
// 0x8016ED2A & 0x80) and match_tick while not paused, then the pause menu, the end timer, the pause button,
// match_draw and the music.
// - Set-up: rumble_reset(0), pads_read_mask_set(15) (the pad-read mask), match_load (Revenge's match_load),
//   scene_setup(0), match_setup, pause_menu_init, audio_voices_set(3, 2), music_update(0, 0, 0) (music off),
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
    scene_setup(0);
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
static void pause_item_800E2320(u32 *dl, s16 image, s16 palette) {
    f32 x = (f32)(s32)mem_u16(0x8014BBF0 + 2u * (u32)(s32)image);
    f32 y = (f32)(s32)mem_u16(0x8014BC3C + 2u * (u32)(s32)image);
    dl_sprite(dl, mem_u32(0x80152B78 + 4u * (u32)(s32)image), mem_u32(0x80152B78 + 4u * (u32)(s32)palette), x, y);
}
// The cursor (file 1331, palette 1320) 16 pixels left of item `at`'s place (the subtraction in integers).
static void pause_cursor_800E2320(u32 *dl, s16 at) {
    s32 x = (s32)mem_u16(0x8014BBF0 + 2u * (u32)(s32)at) - 16;
    f32 y = (f32)(s32)mem_u16(0x8014BC3C + 2u * (u32)(s32)at);
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 4 * 11), mem_u32(A_PAUSE_FILES), (f32)x, y);
}

// N64 0x800E2320: appends the pause menu's sprites at *dl when `draw` is 1 (returns 1 either way); the job of No
// Mercy's pause_menu_sprites (0x800DA720), as VPW2's. Palette 1320 is normal, 1321 grey.
// - First the render mode / combiner (1-cycle, point filter, no perspective).
// - Main menu (A_PAUSE_CONFIRM 0): 1332; row 1 1334 under g_match_type 0x1000 (palette 1321 when cpu_slot_mask
//   gives a nonzero mask, else row 1 is reopened, 0x8015400D = 0) or 1335; 1333; 1339 / 1338 by A_OPT_HUD_OFF;
//   1337 / 1336 by 0x80166E66; 1341 / 1340 by A_OPT_REPLAY_OFF under g_match_type 0x100, else 1340 grey; the
//   row's footer (s16 table 0x8014C6D8 by the cursor) and the cursor by the row's item (s16 table 0x8014C6E4).
// - Confirm box: 1349, 1350, 1347 for row 1 (1346 under g_match_type 0x1000) or 1348 otherwise, the cursor by
//   1349 (A_PAUSE_CONFIRM 1) or 1350, footer 1344.
// - Then always 1354 / 1356 / 1352 (palettes 1353 / 1355 / 1351), 1342, 1343, and the pausing player's label 1326
//   and 1327 + n in palette 1322 + n (n: the s16 0x80154016).
// - Ends with perspective on and bilinear filtering.
s32 pause_menu_sprites(u32 *dl, s16 draw) {
    if (draw != 1)
        return 1;
    u32 command = *dl;
    mem_w32(command + 0, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(command + 4, 0x0F0A7008);
    mem_w32(command + 8, 0xFCFFFFFF);  // G_SETCOMBINE (texture)
    mem_w32(command + 12, 0xFFFCF279);
    mem_w32(command + 16, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(command + 20, 0);
    mem_w32(command + 24, 0xE3001201);  // G_SETOTHERMODE_H texture filter: point
    mem_w32(command + 28, 0);
    mem_w32(command + 32, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: off
    mem_w32(command + 36, 0);
    *dl = command + 40;
    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Menu) {  // the main menu
        pause_item_800E2320(dl, 1332, 1320);
        s16 row1;
        s16 row1_palette = 1320;
        if (g_match_type & match_type::Championship) {
            row1 = 1334;
            if ((u8)cpu_slot_mask() != 0)
                row1_palette = 1321;  // grey
            else
                mem_w8(A_PAUSE_ROW1_OFF, 0);  // row 1 opened again (the rows' closed flags 0x8015400C, entry 1)
        } else {
            row1 = 1335;
        }
        pause_item_800E2320(dl, row1, row1_palette);
        pause_item_800E2320(dl, 1333, 1320);
        pause_item_800E2320(dl, mem_u8(A_OPT_HUD_OFF) == 0 ? 1339 : 1338, 1320);  // row 3 by its option byte
        // ? The asm computes g_match_type & 0x20100 and then branches on the constant 256 (li v0, 256; blezl v0),
        // so row 4 always takes this path; the grey 1336 (palette 1321) is never drawn. The mask is dead in the
        // original too (as in pause_menu_init).
        pause_item_800E2320(dl, mem_s16(A_HUD_CAPTIONS_ON) != 0 ? 1337 : 1336, 1320);  // row 4 by the s16 0x80166E66
        if (g_match_type & match_type::Singles)
            pause_item_800E2320(dl, mem_u8(A_OPT_REPLAY_OFF) == 0 ? 1341 : 1340, 1320);  // row 5 by its option byte
        else
            pause_item_800E2320(dl, 1340, 1321);
        // The cursor row picks the footer (s16 table 0x8014C6D8) and the item the cursor sits by (0x8014C6E4).
        pause_item_800E2320(dl, mem_s16(0x8014C6D8 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)), 1320);
        pause_cursor_800E2320(dl, mem_s16(0x8014C6E4 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR)));
    } else {  // the confirm box
        pause_item_800E2320(dl, 1349, 1320);
        pause_item_800E2320(dl, 1350, 1320);
        s16 confirm_item;
        // The original compares the row with the `draw` register, which is 1 here.
        if (mem_s16(A_PAUSE_CURSOR) != draw)
            confirm_item = 1348;
        else
            confirm_item = (g_match_type & match_type::Championship) ? 1346 : 1347;
        pause_item_800E2320(dl, confirm_item, 1320);
        pause_cursor_800E2320(dl, mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept ? 1349 : 1350);
        pause_item_800E2320(dl, 1344, 1320);
    }
    pause_item_800E2320(dl, 1354, 1353);
    pause_item_800E2320(dl, 1356, 1355);
    pause_item_800E2320(dl, 1352, 1351);
    pause_item_800E2320(dl, 1342, 1320);
    pause_item_800E2320(dl, 1343, 1320);
    // The pausing pad (s16 0x80154016, No Mercy's A_PAUSE_PLAYER) picks the label and its palette.
    pause_item_800E2320(dl, 1326, (s16)(mem_u16(A_PAUSE_PLAYER) + 1322));
    u16 player = mem_u16(A_PAUSE_PLAYER);
    pause_item_800E2320(dl, (s16)(player + 1327), (s16)(player + 1322));
    command = *dl;
    mem_w32(command + 0, 0xE3000C00);  // G_SETOTHERMODE_H texture perspective: on
    mem_w32(command + 4, 0x00080000);
    mem_w32(command + 8, 0xE3001201);  // G_SETOTHERMODE_H texture filter: bilinear
    mem_w32(command + 12, 0x00002000);
    *dl = command + 16;
    return 1;
}

// N64 0x800E38C8: sets the name banner to wrestler slot `index`'s name (called from the camera code). As VPW2's
// hud_slot_name_text / Revenge's banner_text_set.
// - The same slot as the one up (s16 A_BANNER_NAME) again: the age (A_BANNER_AGE) is set to 1 when that slot is not
//   negative.
// - A different slot: A_BANNER_REC = -1 and the age 0; then
//   - when a text is still made (A_BANNER_REC + 8) it is released (text_release) and the name set to 4, so the name
//     is made on a later call;
//   - otherwise the slot is kept and the text made: text_create(string_get_a(roster_name_id(slot), slot), 0x8030).
// - `value` (a1) is moved to s0 and never read.
void banner_text_set(s32 index, s32 value) {
    (void)value;  // saved in s0, never used
    s16 slot = (s16)index;
    s16 shown = mem_s16(A_BANNER_NAME);  // the slot whose name is up
    if (shown == slot) {
        if (shown >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    u32 text = mem_u32(A_BANNER_REC + 8);  // the banner's text handle
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (text != 0) {
        mem_w16(A_BANNER_NAME, banner_name::Released);  // released: no slot
        text_release(text);
        mem_w32(A_BANNER_REC + 8, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)index);
        s16 character = roster_name_id(slot);
        // ? The second argument is a1 after roster_name_id returns, sign-extended: a1 still holds the slot because
        // roster_name_id (a leaf) does not write it. The compiler cannot normally rely on that; translated as the
        // slot. VPW2 passes the second argument (`id`) here.
        u32 name = string_get_a(character, slot);
        mem_w32(A_BANNER_REC + 8, text_create(name, 0x8030));
    }
}

// N64 0x800E3988: the music track for the match's winner. As VPW2's winner_theme_track.
// - The winner: the highest slot whose bit is set in the result cause (bits 0-3).
// - Its character (roster_name_id; 0 with no bit set); the track is 0 for a character id <= 0.
// - Otherwise that character's value from string_get_b, kept plus 22 when it is below 69 (as u16) and 21 otherwise.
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
    s32 value = string_get_b(character);
    s32 track;
    if ((u16)value < 69)
        track = value + 22;
    else
        track = 21;
    return (s16)track;
}

// N64 0x800E3A24: builds the result message once (the winner's name(s) and the result line) in the buffer
// 0x801551C0 and makes it a text object. Runs only while 0x801552C2 is negative; stores the argument there first.
// As Revenge's results_screen, without the decision prefix / suffix.
// - Stores the argument in 0x801552C2 and clears 0x80166E68 (the panels-on word).
// - Scans the four slots of the cause word (A_RESULT_CAUSE): bit 1 << i marks the winner (last one kept); bit
//   0x10 << i with a pad in (A_SLOT_PAD_IN) a human loser (last one kept, counted).
// - Team matches (g_match_type 0x200): the winning pair's names (slots winner & ~1 and winner | 1, joined by
//   0x8014F2A0), or slot 2's name alone when the winner is slot 2 and the match kind 0x8009D990 is 2; the line
//   0x8014F2A8 for slot 2 alone, 0x8014F2B0 for a pair, 0x8014F2B8 with no winner.
// - Otherwise: the winner's name, or the human loser's when the winner has no pad in, g_match_type lacks 0x10000
//   and exactly one loser has a pad in; the line 0x8014F2A8 (the winner's name), 0x8014F2C0 (the loser's) or
//   0x8014F2CC (no winner).
// - Names are string_get(roster_name_id(slot), the slot's bank word 0x8009DF78 + 4 x slot).
// - text_create(0x801551C0, 0x8030) into 0x801551BC, and 0x801551B4 = 0.
void result_message_build(s16 health_gap) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // s16: the result message is made (negative: not yet; No Mercy's A_TEXT_B_SHOW)
        return;
    s32 winner = -1;       // s2
    s32 loser = -1;        // t0
    s32 human_losers = 0;  // a3
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_TEXT_B_SHOW, (u16)health_gap);
    mem_w16(A_PANELS_ON, 0);  // s16: the panels on (No Mercy's A_PANELS_ON)
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i)) {
            winner = (s32)i;
        } else if ((cause & (16u << i)) && mem_u32(A_SLOT_PAD_IN + 4 * i) != 0) {
            loser = (s32)i;
            human_losers++;
        }
    }
    u32 cursor = A_TEXT_B_BUF;  // the message buffer
    u32 line;                 // the result line's string
    if (g_match_type & match_type::Tag) {  // teams
        if ((s16)winner < 0) {
            line = 0x8014F2B8;
        } else {
            if ((s16)winner == 2 && mem_s32(A_MATCH_KIND) == match_kind::Handicap) {  // the match kind (Revenge's A_MATCH_KIND)
                // Slot 2 wins alone: its name only.
                s16 character = roster_name_id(2);
                u32 name = string_get(character, mem_u32(0x8009DF80));  // slot 2's bank word
                cursor = str_copy(cursor, name);
            } else {
                s16 first = (s16)(winner & -2);
                s16 character = roster_name_id(first);
                // 0x8009DF78: u32[4], each slot's bank (attire) word
                u32 name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)first));
                cursor = str_copy(str_copy(cursor, name), 0x8014F2A0);
                s16 second = (s16)(winner | 1);
                character = roster_name_id(second);
                name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)second));
                cursor = str_copy(cursor, name);
            }
            // The winner test again (cannot be negative here).
            if ((s16)winner < 0)
                line = 0x8014F2B8;
            else if ((s16)winner == 2 && mem_s32(A_MATCH_KIND) == (s16)winner)
                line = 0x8014F2A8;
            else
                line = 0x8014F2B0;
        }
    } else {
        if ((s16)winner < 0) {
            line = 0x8014F2CC;
        } else {
            s32 shown = winner;
            // The loser's name when the winner has no pad in, g_match_type's 0x10000 bit is clear (lw, srl 16, & 1)
            // and exactly one loser has a pad in.
            if (mem_s32(A_SLOT_PAD_IN + 4u * (u32)(s32)(s16)winner) == 0 && !((g_match_type >> 16) & 1) &&
                (s16)human_losers == 1)
                shown = loser;
            s16 shown_slot = (s16)shown;
            s16 character = roster_name_id(shown_slot);
            u32 name = string_get(character, mem_u32(A_SLOT_BANK_IN + 4u * (u32)(s32)shown_slot));
            cursor = str_copy(cursor, name);
            // The winner test again (cannot be negative here).
            if ((s16)winner < 0)
                line = 0x8014F2CC;
            else if (shown_slot == (s16)winner)
                line = 0x8014F2A8;
            else
                line = 0x8014F2C0;
        }
    }
    str_copy(cursor, line);
    mem_w32(A_TEXT_B_TEXT, text_create(A_TEXT_B_BUF, 0x8030));  // the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // s16: the message's record (age?)
}

// N64 0x800E4A38: sets up the four HUD message quads (the 36-byte records at 0x80158628 that hud_messages_play
// plays), as VPW2's hud_layout_init / No Mercy's hud_layout_init (with the node built inline), then allocates the
// shared fifth sprite 0x801586B8.
// - Each quad: no frames left, targets x 240 / y 120 / alpha 0, at x 240.0 / y 120.0 / alpha 0, scales 2.4 / 1.8,
//   tint white.
// - Its sprite: A_MSG_SPRITES + 52 n, hud_sprite_alloc mode 2.
// - Its screen node: 0x801581E8 + 220 n, kind 5, layer 0, on the draw list, with view x ortho: guLookAtF eye
//   (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10; node +0x19 = 1.
// - The node's entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
void hud_layout_init() {
    for (u32 i = 0; i < 4; i++) {
        u32 quad = A_MSG_SLOTS + 36u * i;  // the quad record (No Mercy's A_MSG_SLOTS)
        mem_w16(quad + 8, 240);       // target x
        mem_w8(quad + 6, 0);          // frames left
        mem_w16(quad + 4, 0);         // ? +4
        mem_w32(quad + 12, 0);        // alpha 0.0f
        mem_wf32(quad + 16, 240.0f);  // x
        mem_w8(quad + 7, 0);          // target alpha
        mem_w16(quad + 10, 120);      // target y
        mem_w8(quad + 32, 255);       // tint r, g, b
        mem_w8(quad + 33, 255);
        mem_w8(quad + 34, 255);
        mem_wf32(quad + 20, 120.0f);  // y
        mem_wf32(quad + 24, 2.4f);    // x scale (0x4019999A)
        mem_wf32(quad + 28, 1.8f);    // y scale (0x3FE66666)
        hud_sprite_alloc(A_MSG_SPRITES + 52u * i, 2);
        u32 node = A_MSG_NODES + 220u * i;  // the quad's node (No Mercy's A_MSG_NODES)
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        f32 ortho[16], view[16], product[16];
        mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
        mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
        mtx_mul(view, ortho, product);  // the original writes the product straight into the node's matrix (node + 156)
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 156 + 4u * k, product[k]);
        u32 entry = mem_u32(node + 0x14);  // its draw-list entry; word +0 bit 0x80 hides it
        mem_w8(node + 0x19, 1);
        mem_w32(entry, mem_u32(entry) | 0x80);
        mem_wf32(mem_u32(node + 0x14) + 0x24, -5000.0f);  // 0xC59C4000
        mem_wf32(mem_u32(node + 0x14) + 0x20, 100.0f);
    }
    hud_sprite_alloc(A_MSG_SHARED_SPRITE, 2);  // the shared fifth sprite (hud_messages_play's red quads)
}

// N64 0x800E5AFC: draws one step of a timed HUD event: two text sprites, nodes[0] with sprite nodes[1] and nodes[2]
// (its shadow / second layer) with sprite nodes[3], at (240, 194), anchors 0.5, scale 1.2, white. As Revenge's
// hud_timed_popup_animate / VPW2's 0x800EA7F4.
// - Returns 1 at once if the first node is hidden (its display word bit 0x80).
// - By `step`:
//   - 0-5: both fade in (alpha 95 + 32 x step);
//   - 6-8: both full;
//   - 9-17: the second's green and blue drop by 30 a step from 255;
//   - 18-77: the second is red (green, blue 0);
//   - 78-80: both white again;
//   - 81-89: the second fades to red again;
//   - 90-119: red;
//   - 120-122: both fade out (alpha 255 - 90 x (step - 120)), the second red;
//   - 123 on: both at alpha 0 (the second red), both hidden, returns 1.
// - Returns 0 while it runs.
s32 hud_timed_popup_animate(const u32 *nodes, s32 step) {
    u32 node = nodes[0], sprite = nodes[1];
    u32 shadow = nodes[2], shadow_sprite = nodes[3];
    if (mem_u32(mem_u32(node + 20)) & 0x80)
        return 1;
    HudTextStyle style = {240, 194, 0.5f, 0.5f, 1.2f, 1.2f, 255, 255, 255, 255};  // 1.2f: 0x3F99999A
    s32 frame = (s16)step;
    if (frame < 6) {
        style.a = (u8)(frame * 32 + 95);
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 9) {
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 18) {
        hud_text(node, sprite, &style);
        u8 tint = (u8)~(30 * (frame - 9));
        style.g = tint;
        style.b = tint;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 78) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 81) {
        hud_text(node, sprite, &style);
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 90) {
        hud_text(node, sprite, &style);
        u8 tint = (u8)~(30 * (frame - 81));
        style.g = tint;
        style.b = tint;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 120) {
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else if (frame < 123) {
        style.a = (u8)~(90 * (frame - 120));
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
    } else {
        style.a = 0;
        hud_text(node, sprite, &style);
        style.g = 0;
        style.b = 0;
        hud_text(shadow, shadow_sprite, &style);
        u32 entry = mem_u32(node + 20);
        mem_w32(entry, mem_u32(entry) | 0x80);
        entry = mem_u32(shadow + 20);
        mem_w32(entry, mem_u32(entry) | 0x80);
        return 1;
    }
    return 0;
}

// N64 0x800E5D30: builds the match HUD (the job of No Mercy's hud_init, 0x800DDB10; the group gives no pairing). The
// argument the caller passes is never read: the panel count comes from a table instead.
// - Panel count 0x801586F2 = u8 table 0x8014CC28 by the s32 at 0x8009D990; result-shown, 0x80166E68, the pin count
//   and the count-out cleared, 0x80166E64 = 1.
// - The clock: five glyph nodes 0x80155470 (+220) built with an empty image at x 32 and hidden at -3000; eleven
//   glyph textures 0x801558C0 (files 1095-1105, palette 1094). 0x80166E66 = 1 when the panel count is under 5 and
//   the byte 0x8009E996 is 0, else 0.
// - The caption: bytes / halfwords 0x80155464-0x8015546B reset (0x80155468 = 111); node 0x801552E0 built at x 192
//   and hidden at -3000; its buffer at +0x10 freed; 0x80155462 = 128; three 2560-byte buffers 0x801553BC[3];
//   0x80155460 = 0; nineteen caption textures 0x801553C8 (files 1283 + 2k, palette 1282 + 2k), their palettes
//   greyed (0x8000BA34) when A_TLUT_GREYSCALE is 1.
// - Pin count 1-3: sprites 0x80155AD8 (files 1111-1113 / 1110) and shadows 0x80155B78 (1107-1109 / 1106), each
//   tinted to its palette's brightest channel with an inline display list; screen nodes A_HUD_PIN_SHADOW_NODE and
//   A_HUD_PIN_NODE.
// - Count-out digits 0-9, twice (tens, ones; 520 bytes apart): sprites A_CO_SPRITES (files 1135 + 2k / 1134 + 2k)
//   and shadows A_CO_SHADOW_SPRITES (1115 + 2k / 1114 + 2k), tinted the same way; nodes A_CO_SHADOW_NODES and
//   A_CO_NODES (+220).
// - Counters: count-out count / step -1, 0x801567BC 0, result message none (-1), delay 0.
// - Two sprites each at 0x80156988 / 0x801569F0 (+52), textured from the s16 tables 0x8014CA00 / 0x8014CA04 when
//   the first is not negative; nodes 0x801568A8 and 0x801567C8; 0x80156A58 / 0x80156A5C = -1.
// - Run-in titles: twelve textures 0x80157F58 (files 1383 + 2k, palette 1382 + 2k); sprites 0x801581B0 / 0x80158098
//   with nodes 0x801580D0 / 0x80157FB8; title -1, slide 110; the title sprite shows entry 0, the fixed one entry 11.
// - Panel textures: 0x80156E00[4] cleared, 0x80156E20 / 28 (files 1180 / 1181, palette 1170), 20 palettes
//   0x80156E30 (file 0, palettes from the s16 table 0x8014CA9C), 0x80157318 / 20 / 28 (1183 / 1182, 1185 / 1184,
//   1187 / 1186), four at 0x801575A0 from the u16 table 0x8014CA8C (file v + 1, palette v).
// - Sprite 0x80157AE0 on node 0x80157A00 with entry 0x801575A8, drawn once at (64, 24), scale 2 x 1.
// - Per slot i: sprite 0x80156ED0 + 52i on texture 0x80156E00 + 8i: files 1180 / 1171 unless the slot's s32 at
//   0x8009B0C0 is above 0 (No Mercy's A_SLOT_ROSTER_IN), then file 1174 + the s8 tables 0x8014CAC4 / 0x8014CACC at
//   the slot's A_SLOT_PAD_IN, its palette by g_match_type: 0x100 slot 0 1154, others 1158; 0x400 the s16 table
//   0x8014CA9C at pad * 4; otherwise 1155 (slots 0-1) / 1159 (2-3). Nodes 0x80156A90, 0x80157B18 (sprite
//   A_BAR_SPRITES), A_BADGE_NODES (+220i); badge sprites 0x80157330 / 0x80157400 / A_BADGE_EMPTY_SPRITES (+52i) on
//   0x80157318 / 20 / 28; sprite 0x80157930 + 52i with node 0x801575C0 + 220i: with g_match_type 0x20000 on entry
//   0x801575B0 + 8 (i / 2), else on 0x801575A0 when the slot's 0x8009B0C0 word is above 0.
// - hud_slots_layout, then 0x800E4A38 (No Mercy's hud_layout_init by its pseudocode).
void hud_init(s32 panels) {
    (void)panels;  // ? the original never reads a0

    // The screen node set-up the original repeats inline for every HUD node (No Mercy's hud_node_build): kind 5 at
    // the origin, layer 0, the draw list, a 480 x 240 screen matrix (guOrthoF 0..480, 0..240, -1..10, scale 1, under
    // a view from (0, 240, -1) toward (0, 240, 0), up (0, -1, 0)) written straight into node +156, node +0x19 = 1,
    // its display record hidden (0x80) at +0x24 -5000 (0xC59C4000) and +0x20 100.
    auto build_screen_node = [](u32 node) {
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        f32 ortho[16], view[16], view_ortho[16];  // the original's sp+64 / sp+128
        mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
        mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
        mtx_mul(view, ortho, view_ortho);  // the original writes the product straight into node +156
        for (u32 m = 0; m < 16; m++)
            mem_wf32(node + 156 + 4u * m, view_ortho[m]);
        mem_w8(node + 25, 1);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -5000.0f);
        mem_wf32(mem_u32(node + 20) + 32, 100.0f);
    };

    // The sprite tint the original repeats inline after each pin / count-out texture_load (No Mercy's
    // hud_sprite_set_texture tail): the palette entry (16 u16 at sprite +36, 0xFFFF skipped) with the highest 5-bit
    // channel (shifts from the s8 table 0x8014CC24) picks the channel tlut_channel_to_ia16 converts with; then three
    // display-list commands at sprite +24.
    auto tint_sprite = [](u32 sprite) {
        s32 best = 0;
        s32 best_channel = 0;
        u32 tlut = mem_u32(sprite + 36);
        for (u32 k = 0; k < 16; k++) {
            u16 colour = mem_u16(tlut);
            tlut += 2;
            if (colour == 0xFFFF)
                continue;
            for (s32 channel = 0; channel < 3; channel++) {
                s32 value = ((s32)colour >> mem_s8(A_RGB_SHIFTS + (u32)channel)) & 0x1F;
                if (best < value) {
                    best = value;
                    best_channel = channel;
                }
            }
        }
        tlut_channel_to_ia16(mem_u32(sprite + 36), (u8)best_channel);
        u32 dl = mem_u32(sprite + 24);
        mem_w32(dl + 0, 0xE200001C);  // G_SETOTHERMODE_L
        mem_w32(dl + 4, 0x00504240);
        mem_w32(dl + 8, 0xFC121824);  // G_SETCOMBINE
        mem_w32(dl + 12, 0xFF33FFFF);
        mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H
        mem_w32(dl + 20, 0);
    };

    // panel count from the u8 table 0x8014CC28 by the s32 at 0x8009D990 (No Mercy's match kind?)
    u8 panel_count = mem_u8(0x8014CC28 + (u32)mem_s32(A_MATCH_KIND));
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);  // ? No Mercy's hud_init sets its play-lock / panels-on words around here
    mem_w16(A_PANELS_ON, 0);
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);
    mem_w16(A_HUD_PANEL_COUNT, panel_count);

    // the clock's five glyph nodes (No Mercy's A_HUD_CLOCK_NODES)
    for (u32 k = 0; k < 5; k++) {
        u32 node = A_HUD_CLOCK_NODES + 220 * k;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        hud_image_build(node, 0, (f32)32.0, 0.0f);  // x: the f64 32.0 at 0x8014F308 (cvt.s.d)
        node_tree_update(node);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(node + 20) + 36, -3000.0f);  // 0xC53B8000
    }
    // the clock glyph textures (No Mercy's A_DIGIT_GLYPHS)
    for (u32 k = 0; k < 11; k++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * k, (s16)(1095 + k), 1094);

    if (mem_u16(A_HUD_PANEL_COUNT) < 5 && mem_u8(A_OPT_CAPTIONS_OFF) == 0)
        mem_w16(A_HUD_CAPTIONS_ON, 1);
    else
        mem_w16(A_HUD_CAPTIONS_ON, 0);

    // the caption (0x8015546A: the caption shown, as hud_count_hide reads it)
    mem_w8(A_HUD_CAPTION_TIMER, 0);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    mem_w16(A_HUD_CAPTION_SLIDE, 0);
    mem_w16(A_HUD_CAPTION_Y, 111);
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
    mem_w8(A_HUD_CAPTION_GLYPH, 0);
    node_init(A_HUD_CAPTION_NODE, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(A_HUD_CAPTION_NODE, 0, 192.0f, 0.0f);
    node_tree_update(A_HUD_CAPTION_NODE);
    {
        u32 display = mem_u32(A_HUD_CAPTION_NODE_DISP);  // node 0x801552E0 +20
        mem_w32(display, mem_u32(display) | 0x80);
        mem_wf32(mem_u32(A_HUD_CAPTION_NODE_DISP) + 36, -3000.0f);  // 0xC53B8000
    }
    {
        u32 buffer = mem_u32(A_HUD_CAPTION_NODE_DL);  // node 0x801552E0 +16
        mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
        heap_free(buffer);  // frees it (heap free, by its pseudocode)
        mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    }
    for (u32 k = 0; k < 3; k++)
        mem_w32(A_HUD_CAPTION_BUFS + 4 * k, heap_alloc(2560));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, 0);
    for (u32 k = 0; k < 19; k++) {
        tex_pair_load(A_HUD_CAPTION_GLYPHS + 8 * k, (s16)(1283 + 2 * k), (s16)(1282 + 2 * k));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(0x801553CC + 8 * k), 16);  // greys the pair's palette (16 colours)
    }

    // pin count 1-3: the number sprites and their shadows (No Mercy's A_HUD_PIN_SPRITES / A_HUD_PIN_SHADOW_SPRITES)
    for (u32 k = 0; k < 3; k++) {
        u32 sprite = A_HUD_PIN_SPRITES + 52 * k;
        hud_sprite_alloc(sprite, 2);
        texture_load_bind(sprite, (s16)(1111 + k), 1110);
        tint_sprite(sprite);
        u32 shadow = A_HUD_PIN_SHADOW_SPRITES + 52 * k;
        hud_sprite_alloc(shadow, 2);
        texture_load_bind(shadow, (s16)(1107 + k), 1106);
        tint_sprite(shadow);
    }
    build_screen_node(A_HUD_PIN_SHADOW_NODE);
    build_screen_node(A_HUD_PIN_NODE);

    // count-out digits 0-9, tens then ones
    for (u32 place = 0; place < 2; place++) {
        for (u32 k = 0; k < 10; k++) {
            u32 sprite = A_CO_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(sprite, 2);
            texture_load_bind(sprite, (s16)(1135 + 2 * k), (s16)(1134 + 2 * k));
            tint_sprite(sprite);
            u32 shadow = A_CO_SHADOW_SPRITES + 520 * place + 52 * k;
            hud_sprite_alloc(shadow, 2);
            texture_load_bind(shadow, (s16)(1115 + 2 * k), (s16)(1114 + 2 * k));
            tint_sprite(shadow);
        }
        build_screen_node(A_CO_SHADOW_NODES + 220 * place);
        build_screen_node(A_CO_NODES + 220 * place);
    }

    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);
    mem_w16(A_HUD_MSG_INDEX, hud_msg::RopeBreak);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // none
    mem_w16(A_RESULT_MSG_DELAY, 0);

    for (u32 k = 0; k < 2; k++) {
        u32 first = A_CLOCK_EVENT_SPRITES + 52 * k;
        u32 second = A_CLOCK_EVENT_LAYER_SPRITES + 52 * k;
        hud_sprite_alloc(first, 0);
        hud_sprite_alloc(second, 0);
        s16 file = mem_s16(0x8014CA00 + 2 * k);
        if (file >= 0) {
            texture_load_bind(first, (s16)(file + 1), file);
            u16 second_file = mem_u16(0x8014CA04 + 2 * k);
            texture_load_bind(second, (s16)(second_file + 1), (s16)second_file);
        }
    }
    build_screen_node(A_CLOCK_EVENT_LAYER_NODE);
    build_screen_node(A_CLOCK_EVENT_NODE);
    // (the original stores these two between node 0x801567C8's +0x24 and +0x20 writes)
    mem_w16(A_CLOCK_EVENT, 0xFFFF);
    mem_w16(A_MSG_REFRESH_TIMER, 0xFFFF);

    // run-in titles (No Mercy's A_ENTRANCE_TITLE_PAIRS)
    for (u32 k = 0; k < 12; k++)
        tex_pair_load(A_ENTRANCE_TITLE_PAIRS + 8 * k, (s16)(1383 + 2 * k), (s16)(1382 + 2 * k));
    hud_sprite_alloc(A_ENTRANCE_FIXED_SPRITE, 1);  // the fixed sprite
    build_screen_node(A_ENTRANCE_FIXED_NODE);    // its node (A_ENTRANCE_FIXED_NODE_DISP is +0x14)
    hud_sprite_alloc(A_ENTRANCE_TITLE_SPRITE, 1);  // the title sprite
    build_screen_node(A_ENTRANCE_TITLE_NODE);    // its node
    {
        u32 image = mem_u32(A_ENTRANCE_TITLE_PAIRS);  // title entry 0
        u32 palette = mem_u32(0x80157F5C);
        mem_w8(A_ENTRANCE_TITLE, entrance_title::None);  // none
        mem_w8(A_TITLE_SLIDE, 110);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, image);  // the title sprite +32 / +36
        mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, palette);
        texture_load_bind(A_ENTRANCE_TITLE_SPRITE, 0, 0);
    }
    {
        u32 image = mem_u32(0x80157FB0);  // title entry 11
        u32 palette = mem_u32(0x80157FB4);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_IMAGE, 0);
        mem_w32(A_ENTRANCE_TITLE_SPRITE_PALETTE, 0);
        mem_w32(0x801581D0, image);  // the fixed sprite +32 / +36
        mem_w32(0x801581D4, palette);
        texture_load_bind(A_ENTRANCE_FIXED_SPRITE, 0, 0);
        mem_w32(0x801581D0, 0);
        mem_w32(0x801581D4, 0);
    }

    // panel textures
    for (u32 k = 0; k < 32; k += 8) {
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(A_PANEL_PAIR_PALETTE + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 1180, 1170);
    tex_pair_load(0x80156E28, 1181, 1170);
    for (u32 k = 0; k < 20; k++) {
        mem_w32(A_PALETTES + 8 * k, 0);
        tex_pair_load(A_PALETTES + 8 * k, 0, mem_s16(0x8014CA9C + 2 * k));
    }
    tex_pair_load(A_BADGE_SPECIAL_SHORT_PAIR, 1183, 1182);
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 1185, 1184);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 1187, 1186);
    for (u32 k = 0; k < 4; k++) {
        u16 palette = mem_u16(0x8014CA8C + 2 * k);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * k, (s16)(palette + 1), (s16)palette);
    }

    // sprite 0x80157AE0 on node 0x80157A00 with entry 0x801575A8, drawn once
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    build_screen_node(0x80157A00);
    mem_w32(0x80157B00, mem_u32(0x801575A8));  // the sprite +32 / +36
    mem_w32(0x80157B04, mem_u32(0x801575AC));
    texture_load_bind(A_BLINK_SPRITE, 0, 0);
    mem_w32(0x80157B00, 0);
    mem_w32(0x80157B04, 0);
    {
        HudTextStyle style = {64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255};
        hud_text(0x80157A00, A_BLINK_SPRITE, &style);
    }

    for (u32 i = 0; i < 4; i++) {
        u32 pair = A_PANEL_PAIRS + 8 * i;
        hud_sprite_alloc(A_FRAME_SPRITES + 52 * i, 1);
        s32 file = 1180, palette = 1171;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {  // the slot's roster word (No Mercy's A_SLOT_ROSTER_IN)
            u32 type_bits = g_match_type;
            if (type_bits & match_type::Singles) {
                if (i == 0) {
                    file = (s16)((s8)mem_u8(0x8014CAC4 + (u32)mem_s32(A_SLOT_PAD_IN)) + 1174);
                    palette = 1154;
                } else {
                    file = (s16)((s8)mem_u8(0x8014CACC + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                    palette = 1158;
                }
            } else if (type_bits & match_type::Elimination) {
                s32 pad = mem_s32(A_SLOT_PAD_IN + 4 * i);
                u32 table = i < 2 ? 0x8014CAC4 : 0x8014CACC;
                file = (s16)((s8)mem_u8(table + (u32)pad) + 1174);
                palette = mem_s16(0x8014CA9C + (u32)(pad << 2));
            } else if (i < 2) {
                file = (s16)((s8)mem_u8(0x8014CAC4 + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                palette = 1155;
            } else {
                file = (s16)((s8)mem_u8(0x8014CACC + (u32)mem_s32(A_SLOT_PAD_IN + 4 * i)) + 1174);
                palette = 1159;
            }
        }
        tex_pair_load(pair, (s16)file, (s16)palette);
        u32 frame_sprite = A_FRAME_SPRITES + 52 * i;
        mem_w32(frame_sprite + 32, mem_u32(pair));
        mem_w32(frame_sprite + 36, mem_u32(pair + 4));
        texture_load_bind(frame_sprite, 0, 0);
        mem_w32(frame_sprite + 32, 0);
        mem_w32(frame_sprite + 36, 0);
        build_screen_node(A_FRAME_NODES + 220 * i);  // No Mercy's A_FRAME_NODES
        hud_sprite_alloc(A_BAR_SPRITES + 52 * i, 1);
        build_screen_node(A_BAR_NODES + 220 * i);  // No Mercy's bar nodes
        build_screen_node(A_BADGE_NODES + 220 * i);

        // the three badge sprites, each bound to its pair
        u32 badge = A_BADGE_SPECIAL_SHORT_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_SPECIAL_SHORT_PAIR));
        mem_w32(badge + 36, mem_u32(0x8015731C));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);
        badge = A_BADGE_SPECIAL_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_SPECIAL_PAIR));
        mem_w32(badge + 36, mem_u32(0x80157324));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);
        badge = A_BADGE_EMPTY_SPRITES + 52 * i;
        hud_sprite_alloc(badge, 0);
        mem_w32(badge + 32, mem_u32(A_BADGE_EMPTY_PAIR));
        mem_w32(badge + 36, mem_u32(0x8015732C));
        texture_load_bind(badge, 0, 0);
        mem_w32(badge + 32, 0);
        mem_w32(badge + 36, 0);

        // the marker sprite (No Mercy's A_MARK_SPRITES)
        u32 mark = A_MARK_SPRITES + 52 * i;
        if (!(g_match_type & match_type::Cage)) {
            hud_sprite_alloc(mark, 1);
            build_screen_node(A_MARK_NODES + 220 * i);
            if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
                mem_w32(mark + 32, mem_u32(A_HUD_ICON_PAIRS));
                mem_w32(mark + 36, mem_u32(0x801575A4));
                texture_load_bind(mark, 0, 0);
                mem_w32(mark + 32, 0);
                mem_w32(mark + 36, 0);
            }
        } else {
            hud_sprite_alloc(mark, 1);
            build_screen_node(A_MARK_NODES + 220 * i);
            u32 entry = 0x801575B0 + 8 * (i >> 1);
            mem_w32(mark + 32, mem_u32(entry));
            mem_w32(mark + 36, mem_u32(entry + 4));
            texture_load_bind(mark, 0, 0);
            mem_w32(mark + 32, 0);
            mem_w32(mark + 36, 0);
        }
    }
    hud_slots_layout();
    hud_layout_init();  // No Mercy's hud_layout_init, by its pseudocode
}

// N64 0x800EA2C0: does nothing (jr ra).
void nullsub_hud_a() {}

// N64 0x800EA5A8: shows caption `kind` (the s8 low byte of the argument). With the s16 at 0x80166E66 zero the
// caption is cleared instead (hud_caption_clear).
// - Otherwise: 0x8015546A = kind, 0x80155465 = 0; the kind's entry in the word table 0x8014CB94 gives a byte at
//   +1, (s8)(byte - 2) / 2 (rounded toward zero) goes to 0x8015546B; the first byte of the kind's entry in the
//   word table 0x8014CBF8 goes to 0x80155464; the s16 at 0x80155468 is 80 when the halved value is below 5, else
//   111; the s16 at 0x80155462 is cleared.
void hud_caption_show(s32 kind) {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {  // ? a caption-enable s16 (also moves the HUD digits in wm_hud_bars)
        hud_caption_clear();  // clears the caption
        return;
    }
    s32 index = (s8)kind;  // sll 24 / sra 22: the low byte, sign-extended, times 4
    u32 entry = mem_u32(A_HUD_CAPTION_SEQS + 4 * index);  // per-kind record pointer
    mem_w8(A_HUD_CAPTION_KIND, (u8)kind);  // the caption shown
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(A_HUD_CAPTION_FRAMES + 4 * index);  // per-kind byte sequence pointer
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;  // srl 31 / addu / sra 1: truncating halve
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA658: shows caption 8 (hud_caption_show's body inlined with kind 8), sets the message index 0x801567BC
// to 0, and, when no message is queued (A_MSG_PTR 0) and the HUD is not hidden, queues the message whose script
// pointer is the word at 0x8014C9E4 + 4 * index.
void hud_submission_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
    } else {
        u32 entry = mem_u32(0x8014CBB4);  // 0x8014CB94 + 4 * 8
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::RopeBreak);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 glyphs = mem_u32(0x8014CC18);  // 0x8014CBF8 + 4 * 8
        s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
        mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    mem_w16(A_HUD_MSG_INDEX, hud_msg::RopeBreak);  // the message index (stored in a delay slot: on both paths below)
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if ((s8)match_hud_hidden() != 0)  // the asm tests the low byte (sll 24)
        return;
    u32 script = mem_u32(A_HUD_MSG_SCRIPTS + 4 * mem_s16(A_HUD_MSG_INDEX));  // read before the second check
    if (mem_u32(A_MSG_PTR) == 0)
        mem_w32(A_MSG_PTR, script);
}

// N64 0x800EA74C: shows caption 2 (hud_caption_show's body inlined with kind 2), sets the message index 0x801567BC
// to 1, and, when no message is queued (A_MSG_PTR 0) and the HUD is not hidden, queues the message whose script
// pointer is the word at 0x8014C9E4 + 4 * index (the near-fall message).
void hud_near_fall_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
    } else {
        u32 entry = mem_u32(0x8014CB9C);  // 0x8014CB94 + 4 * 2
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::NearFall);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 glyphs = mem_u32(0x8014CC00);  // 0x8014CBF8 + 4 * 2
        s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
        mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    mem_w16(A_HUD_MSG_INDEX, hud_msg::NearFall);  // the message index (stored in a delay slot: on both paths below)
    if (mem_u32(A_MSG_PTR) != 0)
        return;
    if ((s8)match_hud_hidden() != 0)  // the asm tests the low byte (sll 24)
        return;
    u32 script = mem_u32(A_HUD_MSG_SCRIPTS + 4 * mem_s16(A_HUD_MSG_INDEX));  // read before the second check
    if (mem_u32(A_MSG_PTR) == 0)
        mem_w32(A_MSG_PTR, script);
}

// N64 0x800EA844: shows caption 1 (hud_caption_show's body inlined with kind 1).
void hud_caption_pin_count() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
        return;
    }
    u32 entry = mem_u32(0x8014CB98);  // 0x8014CB94 + 4 * 1
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::PinCount);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(0x8014CBFC);  // 0x8014CBF8 + 4 * 1
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA8E4: shows caption 6 (hud_caption_show's body inlined with kind 6).
void hud_caption_count_out() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_caption_clear();  // clears the caption
        return;
    }
    u32 entry = mem_u32(0x8014CBAC);  // 0x8014CB94 + 4 * 6
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::CountOut);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 glyphs = mem_u32(0x8014CC10);  // 0x8014CBF8 + 4 * 6
    s32 half = (s8)(mem_u8(entry + 1) - 2) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(glyphs));
    mem_w16(A_HUD_CAPTION_Y, (half < 5) ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x800EA984: clears the caption: when one is shown (s8 0x8015546A non-zero), sets it to 0 and the byte at
// 0x80155464 to 120.
void hud_caption_clear() {
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
        mem_w8(A_HUD_CAPTION_TIMER, 120);
    }
}

// N64 0x800EB278: returns the selected music track (A_MUSIC_SELECTED, s16).
s16 music_selected() {
    return mem_s16(A_MUSIC_SELECTED);
}

// N64 0x800ED454: an empty function (jr ra).
void nullsub_9() {
}

// N64 0x800ED45C: an empty function (jr ra).
void nullsub_10() {
}

// N64 0x800F4EC0: puts `w` in state `state` (low 16 bits): step, state_counter, state_flags and +0x0E cleared,
// input_apron_dpad(w, 0, 0, 0, 0), then flags88 bit 0 off and 0x10 on, flags8c 0x10 off, +0x4C bit 0 off,
// flags40 bit 0 on, flags8a 0x20 off. (The role of No Mercy's wrestler_set_state.)
void wrestler_set_state(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    input_apron_dpad(w, 0, 0, 0, 0);
    // Stored in the asm's order (all read before the first store but flags88's second read).
    w->flags88 = (u16)(w->flags88 & (u16)~flags88::RunAgain);
    w->flags8c = (u16)(w->flags8c & (u16)~flags8c::RunStrikeCamera);
    w->flags_f7 = (u16)(w->flags_f7 & (u16)~flags_f7::ShakingClimber);
    w->flags40 = (u16)(w->flags40 | flags40::Busy);
    w->flags8a = (u16)(w->flags8a & (u16)~flags8a::PushingDazed);
    w->flags88 = (u16)(w->flags88 | flags88::StateSet);
}

// N64 0x800F4F50: sets a new state and runs it again this frame: the state, step, counter, state_flags and
// the state timer (+0x0E) cleared, input_apron_dpad(w, 0, 0, 0, 0), then flags88 0x01 off and 0x11 on (state set,
// run again), flags8c 0x10, flags_f7 0x01 and flags8a 0x20 off, +0x40 0x01 on.
// No Mercy: wrestler_set_state_now (0x800EB6D4). Not paired by the group file; same job. The state change
// is inlined here (No Mercy calls wrestler_set_state): no prev_state / prev_step save, a call to
// input_apron_dpad, and no flags8e / per-state flags8c clears.
void wrestler_set_state_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer (No Mercy's state_timer)
    input_apron_dpad(w, 0, 0, 0, 0);
    w->flags88 &= (u16)~flags88::RunAgain;   // run again off
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;   // No Mercy's RunStrikeCamera (0x10)
    w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    w->flags40 |= flags40::Busy;  // ? No Mercy sets flags80 Busy (0x01) here; types.h calls +0x40 location
    w->flags8a &= (u16)~flags8a::PushingDazed;   // No Mercy's PushingDazed (0x20)
    w->flags88 |= (flags88::StateSet | flags88::RunAgain);     // state set + run again
}

// N64 0x800F4FE0: sets a new state and frees the wrestler from any paired move: the inlined state change
// (as wrestler_set_state_now, but flags88 gets only 0x10) followed by wrestler_unpair.
// No Mercy: wrestler_set_state_free (0x800EB704). Not paired by the group file; same job, with the state
// change inlined as in wrestler_set_state_now.
void wrestler_set_state_free(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->flags88 &= (u16)~flags88::RunAgain;   // run again off
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;
    w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    w->flags40 |= flags40::Busy;  // ? No Mercy's flags80 Busy
    w->flags8a &= (u16)~flags8a::PushingDazed;
    w->flags88 |= flags88::StateSet;     // state set
    wrestler_unpair(w);
}

// N64 0x800F5078: as wrestler_set_state_free (new state, unpaired), then runs the new state again this frame
// (flags88 0x01).
// No Mercy: wrestler_set_state_free_now (0x800EB730). Not paired by the group file; same job, with the
// state change inlined.
void wrestler_set_state_free_now(Wrestler *w, s32 state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->flags88 &= (u16)~flags88::RunAgain;
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;
    w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    w->flags40 |= flags40::Busy;  // ? No Mercy's flags80 Busy
    w->flags8a &= (u16)~flags8a::PushingDazed;
    w->flags88 |= flags88::StateSet;     // state set
    wrestler_unpair(w);
    w->flags88 |= flags88::RunAgain;     // run again
}

// N64 0x800F5138: puts two wrestlers into a paired move (wrestler_pair_set_state), then sets +0x40 bit 0x01 and
// flags88 0x02 on both.
// No Mercy: wrestler_pair_set_state_move (0x800EB77C). Not paired by the group file; same job (No Mercy
// sets flags80 Busy and flags88 Updated on both).
void wrestler_pair_set_state_move(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    wrestler_pair_set_state(w, (s16)state, o, (s16)o_state);
    w->flags40 |= flags40::Busy;  // ? No Mercy's flags80 Busy
    o->flags40 |= flags40::Busy;
    w->flags88 |= flags88::Updated;     // already updated this frame
    o->flags88 |= flags88::Updated;
}

// N64 0x800F51A8: puts two wrestlers into a paired move (wrestler_pair_set_state) and runs both again this frame
// (flags88 0x01).
// No Mercy: wrestler_pair_set_state_now (0x800EB7DC). Not paired by the group file; no difference found.
void wrestler_pair_set_state_now(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    wrestler_pair_set_state(w, (s16)state, o, (s16)o_state);
    w->flags88 |= flags88::RunAgain;
    o->flags88 |= flags88::RunAgain;
}

// N64 0x800F5200: puts two wrestlers into a paired move: w into `state`, o into `o_state`, both freed of
// their pairs, every other wrestler's links to either cleared, w the pair's leader, and the two linked.
// No Mercy: wrestler_pair_set_state (0x800EB824). Not paired by the group file. The two state changes are
// inlined (wrestler_set_state_free's body); w's pair_other (+0x419) is set to -1 where No Mercy sets it to o's slot.
// - w: the inlined state change with flags88 0x10, wrestler_unpair; the same for o.
// - pair_link_clear_others for w, then for o.
// - w: flags88 0x04 (pair leader), pair_other -1, pair_slot = o's slot, opponent = o's slot.
// - o: opponent = w's slot, pair_other = w's slot.
void wrestler_pair_set_state(Wrestler *w, s32 state, Wrestler *o, s32 o_state) {
    w->state = (s16)state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;  // the state timer
    input_apron_dpad(w, 0, 0, 0, 0);
    w->flags88 &= (u16)~flags88::RunAgain;
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;
    w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    w->flags40 |= flags40::Busy;  // ? No Mercy's flags80 Busy
    w->flags8a &= (u16)~flags8a::PushingDazed;
    w->flags88 |= flags88::StateSet;
    wrestler_unpair(w);

    o->state = (s16)o_state;
    o->state_step = 0;
    o->state_counter = 0;
    o->state_flags = 0;
    o->state_timer = 0;
    input_apron_dpad(o, 0, 0, 0, 0);
    o->flags88 &= (u16)~flags88::RunAgain;
    o->flags8c &= (u16)~flags8c::RunStrikeCamera;
    o->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    o->flags40 |= flags40::Busy;  // ? No Mercy's flags80 Busy
    o->flags8a &= (u16)~flags8a::PushingDazed;
    o->flags88 |= flags88::StateSet;
    wrestler_unpair(o);

    pair_link_clear_others(w);
    pair_link_clear_others(o);
    w->flags88 |= flags88::PairLeader;  // pair leader
    w->pair_other = -1;  // ? No Mercy sets pair_other to the other's slot; this stores -1 (sb -1 at +0x419)
    w->pair_slot = (s8)o->slot;
    w->opponent = o->slot;
    o->opponent = w->slot;
    o->pair_other = w->slot;
}

// N64 0x800F5370: clears every other loaded wrestler's pair links to w: a pair_slot or pair_slot2 equal to
// w's slot becomes -1, and flags88 0x04 (pair leader) goes off once both are -1.
// No Mercy: pair_link_clear_others (0x800EB8B0). Not paired by the group file; no difference found.
void pair_link_clear_others(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // the roster id: no wrestler in this slot
            continue;
        if (other->pair_slot == w->slot)  // lb: read signed
            other->pair_slot = -1;
        if (other->pair_slot2 == w->slot)
            other->pair_slot2 = -1;
        if (other->pair_slot == -1 && other->pair_slot2 == other->pair_slot)
            other->flags88 &= (u16)~flags88::PairLeader;  // pair leader off
    }
}

// N64 0x800F5494: the angle and the horizontal distance from w's centre (point_120) to o's: through
// vec_xz_offset's four-word record; either output may be null.
void wrestler_angle_dist_to(Wrestler *w, Wrestler *o, s32 *angle_out, f32 *dist_out) {
    f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
    vec_xz_offset(&w->point_120, &o->point_120, rel);  // the return value is dropped
    if (angle_out != nullptr) {
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        *angle_out = angle;
    }
    if (dist_out != nullptr)
        *dist_out = rel[1];  // lwc1 sp+20
}

// N64 0x800F56B4: sets w's per-frame step (step_vec, +0x3EC) to reach `target` from point_120 in `frames`
// frames (vec_xz_step).
void slide_vector_from_point(Wrestler *w, const Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, (s16)frames, &w->step_vec);
}

// N64 0x800F5854: lists the other loaded wrestlers by distance from `point`, nearest first: fills
// list[0..3] (slot -1 for unused entries) with each wrestler that is loaded, is not w, has a flags88 bit of
// `mask` (any wrestler when mask is 0) and is not airborne (flags8a 0x40), with its angle and distance;
// then sorts the filled entries by distance (an exchange sort, ascending; ties keep their order).
// - Every entry's slot set to -1.
// - The candidates, in slot order: vec_xz_offset(point, &other->point_120, rel); the slot, the angle (word 3)
//   and the distance (word 1).
// - For each i < count - 1, each j > i: entry j before entry i when its distance is smaller.
void wrestlers_by_distance(Wrestler *w, const Vec3 *point, NearbyEntry *list, u16 mask) {
    for (s16 i = 0; i < 4; i++)
        list[i].slot = -1;

    s16 count = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // the roster id: no wrestler in this slot
            continue;
        if (i == w->slot)
            continue;
        if (mask != 0 && !(mask & other->flags88))
            continue;
        if (other->flags8a & flags8a::Airborne)  // No Mercy's Airborne
            continue;
        f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
        vec_xz_offset(point, &other->point_120, rel);  // the return value is dropped
        NearbyEntry *entry = &list[count];
        entry->slot = (s8)i;
        entry->dist = rel[1];
        std::memcpy(&entry->angle, &rel[3], 4);  // lw sp+28
        count++;
    }

    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = i + 1; j < count; j++) {
            if (list[j].dist < list[i].dist) {  // c.lt.s
                NearbyEntry swap = list[i];
                list[i] = list[j];
                list[j] = swap;
            }
        }
    }
}

// N64 0x800F5AEC: the contact list for w: entry 3 holds w's own body, entries 0-2 every other loaded
// wrestler (+0x02 not -1) that shares a place with w (flags40 0xB8 in common, or either one at 0x100) and
// is not flagged out (flags8a 0x40), with its body, the angle and xz distance from w's body centre to its
// body centre; entries 0-2 are then sorted nearest first. A body is the lying body (0x8013AA20) for a
// wrestler down (flags40 0x200), lying (flags8a 0x2000) or at 0x80, else a 33 x 33 circle at point_120.
// No Mercy: move_step_collide does the same job with 11 entries and objects; not paired here.
// - All four slots to -1.
// - w's own body into entry 3 (the lying body gets w's ring_zone).
// - Each other wrestler appended; its lying body also gets w's ring_zone, not its own (lh +0x68 of w).
// - Sorted by distance (strictly nearer moves up).
void wrestler_contact_list(Wrestler *w, Contact *out) {
    for (s16 i = 0; i < 4; i++)
        out[i].slot = -1;
    s16 n = 0;  // s4
    if ((w->flags40 & flags40::Down) || (w->flags8a & flags8a::InMove) || (w->flags40 & flags40::CageWall)) {
        lying_body_axis(w, &out[3].body, w->ring_zone);
    } else {
        out[3].body.ry = 0.0f;
        out[3].body.angle = w->facing;
        out[3].body.rx = 33.0f;
        out[3].body.rz = 33.0f;
        out[3].body.center = w->point_120;
        std::memcpy(&out[3].body.center_w, &w->point_120_w, 4);  // lw / sw of point_120's fourth word
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded (No Mercy's roster_id)
            continue;
        if (other->slot == w->slot)
            continue;
        u16 other_place = other->flags40;
        if (!(w->flags40 & (other_place & flags40::AnyPlace)) &&
            !((w->flags40 | other_place) & flags40::BetweenPlaces))
            continue;
        u16 other_flags8a = other->flags8a;
        if (other_flags8a & flags8a::Airborne)
            continue;
        Contact *entry = &out[n];
        if ((other_place & flags40::Down) || (other_flags8a & flags8a::InMove) ||
            (other_place & flags40::CageWall)) {
            lying_body_axis(other, &entry->body, w->ring_zone);  // ? w's ring_zone, as the asm loads it (lh +0x68 of w)
        } else {
            entry->body.rx = 33.0f;
            entry->body.rz = 33.0f;
            entry->body.ry = 0.0f;
            entry->body.angle = other->facing;
            entry->body.center = other->point_120;
            std::memcpy(&entry->body.center_w, &other->point_120_w, 4);  // point_120's fourth word
        }
        f32 toward[4];  // sp+16: vec_xz_offset's record (the xz distance in word 1, the angle in word 3)
        vec_xz_offset(&out[3].body.center, &entry->body.center, toward);  // its return value is not used
        entry->slot = (s8)i;
        std::memcpy(&entry->angle, &toward[3], 4);
        entry->dist = toward[1];
        n++;
    }
    for (s16 i = 0; i < n - 1; i++) {
        for (s16 k = i + 1; k < n; k++) {
            if (out[k].dist < out[i].dist) {
                Contact swap = out[i];  // sp+32, copied word by word
                out[i] = out[k];
                out[k] = swap;
            }
        }
    }
}

// N64 0x800F5FF8: the ring side (0 far, 1 right, 2 near, 3 left) for a d-pad word `held`. A straight
// direction gives its side (up 0, right 1, down 2, left 3). A diagonal gives its first side clockwise
// (up-right 0, down-right 1, down-left 2, up-left 3) when w's facing is within -512 .. +1536 of that side's
// angle (A_SIDE_ANGLES, by angle_diff), else the next side.
// - The side is register s1, never set on entry: a word that is not exactly one of the eight directions
//   (another button held with it) returns the caller's s1. Not translated: WM_UNDECOMPILED.
s16 dpad_ring_side(Wrestler *w, u16 held) {
    s32 side = 0;  // s1
    bool known = false;
    if ((s16)dpad_diagonal_quadrant(held) != ring_corner::None) {
        if (held == (btn::DUp | btn::DRight)) { side = ring_side::Far; known = true; }  // up-right
        if (held == (btn::DDown | btn::DRight)) { side = ring_side::Right; known = true; }  // down-right
        if (held == (btn::DDown | btn::DLeft)) { side = ring_side::Near; known = true; }  // down-left
        if (held == (btn::DUp | btn::DLeft)) { side = ring_side::Left; known = true; }  // up-left
        // ? Any other word keeps s1 as the caller left it (and-ed with -1); not translatable.
        if (!known) WM_UNDECOMPILED("dpad_ring_side: diagonal word with other buttons (caller's s1)");
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)(s16)side), w->facing);
        if ((u32)(diff + 512) < 2049)
            return (s16)side;
        side = (side + 1) & 3;
        return (s16)side;
    }
    if (held == btn::DUp) { side = ring_side::Far; known = true; }  // up
    if (held == btn::DRight) { side = ring_side::Right; known = true; }  // right
    if (held == btn::DDown) { side = ring_side::Near; known = true; }  // down
    if (held == btn::DLeft) { side = ring_side::Left; known = true; }  // left
    // ? Any other word (no d-pad, or other buttons with it) returns the caller's s1; not translatable.
    if (!known) WM_UNDECOMPILED("dpad_ring_side: word not a single d-pad direction (caller's s1)");
    return (s16)side;
}

// N64 0x800F6144: no code of its own: the middle of taunt_stir_check (0x800F6124, wm_stand.cpp), from its
// second flag test to its return; decompiled there.

// N64 0x800F63D0: no code of its own: the tail of rope_rebound_slide (0x800F6270, wm_run.cpp), from the
// slide table read of dir 0 to its return; decompiled there.

// N64 0x800F6440: C-right: the nearest other wrestler (by wrestlers_by_distance's sorted list from point_120, no
// flags88 filter) that is neither w's partner (+0x41D) nor its opponent (+0x41B) becomes the opponent;
// returns 1 then, else 0. Its code runs on to 0x800F653B (the epilogue at 0x800F6534 is listed as its own
// function).
// No Mercy: opponent_switch_nearest (0x800EC484), not paired by the group. The list is built by the
// separate 0x800F5854 (No Mercy builds it inline); the HUD call is nullsub_8 (does nothing).
s32 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    NearbyEntry list[4];  // sp+16
    wrestlers_by_distance(w, &w->point_120, list, 0);
    for (s16 i = 0; i < 4; i++) {
        NearbyEntry *entry = &list[i];
        if (entry->slot == w->partner)
            entry->slot = -1;
        if (entry->slot == w->opponent)
            entry->slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        s8 slot = list[i].slot;
        if (slot != -1) {
            w->opponent = slot;
            nullsub_hud_a();  // a0 = w->slot, a1 = the new opponent; does nothing (No Mercy's HUD call)
            return 1;
        }
    }
    return 0;
}

// N64 0x800F6534: no code of its own: the epilogue of opponent_switch_nearest (jr ra; addiu sp, sp, 80); decompiled there.

// N64 0x800F653C: makes move `move` of slot `slot`'s move set w's current move. Its code runs on to
// 0x800F6683 (0x800F65A0 is listed as its own function). It sets:
// - the repeat count (+0x446), the slot (+0x444) and the move number (+0x448);
// - its 32-byte record (0x8009FDC0, 548 per slot);
// - its two animation words (+0x44A from 0x80086210, +0x44C from 0x80096370);
// - the flags8c bits 0x01 (record +0x1C bit 0x8000), 0x02 (one of its two finishers, attrs +0x1C / +0x20),
//   0x04 (moves 70-72 or 81-83).
// No Mercy: wrestler_start_move (0x800EC698), not paired by the group.
// - The repeat count compares the old slot byte (+0x444, lb) with the new move number, not the old move number.
// - No move_anim2_prev save.
// - The record is 32 bytes (No Mercy 36) and its flag word +0x1C (+0x20).
// - 0x04 covers 70-72 / 81-83 (No Mercy 70 / 81).
void wrestler_start_move(Wrestler *w, s32 slot, s32 move) {
    s16 move_index = (s16)move;
    // ? The asm compares (s8)+0x444 (the slot of the last move) with the move number: kept as written.
    if ((s8)w->move_slot != move_index)
        w->move_repeat = 1;  // repeat count (No Mercy's move_repeat)
    else
        w->move_repeat = (u16)(w->move_repeat + 1);
    s32 slot_index = (s8)slot;
    w->move_slot = (u8)slot;
    w->move_num = (s16)move;
    // the move sets (No Mercy A_MOVESETS)
    w->move = A_MOVESETS + (u32)(slot_index * 17536) + (u32)((s32)move_index * 32);
    // No Mercy's move_anim
    w->move_anim = (s16)(mem_u16(A_MOVE_ANIMS + (u32)(slot_index * 1096) + (u32)((s32)move_index * 2)));
    // the move-record indices (No Mercy A_MOVE_RECORD_IDS); No Mercy's move_anim2
    w->move_anim2 = mem_u16(A_MOVE_RECORD_IDS + (u32)(slot_index * 1096) + (u32)((s32)move_index * 2));
    if (mem_u32(w->move + 28) & 0x8000)
        w->flags8c |= flags8c::FavouriteMove;
    else
        w->flags8c &= (u16)~flags8c::FavouriteMove;
    s16 stored_move = w->move_num;
    if (stored_move == mem_s16(w->attrs + 28) || stored_move == mem_s16(w->attrs + 32))
        w->flags8c |= flags8c::OwnFinisher;  // one of its finishers
    else
        w->flags8c &= (u16)~flags8c::OwnFinisher;
    u16 stored_move_unsigned = (u16)w->move_num;
    if ((u32)(stored_move_unsigned - 70) < 3 || (u32)(stored_move_unsigned - 81) < 3)
        w->flags8c |= flags8c::GrappleFinisher;
    else
        w->flags8c &= (u16)~flags8c::GrappleFinisher;
}

// N64 0x800F65A0: no code of its own: the second half of wrestler_start_move (from the move record's address
// on); decompiled there.

// N64 0x800F6684: the variant of a move for the defender: move + 1-4, from the 2-bit entry for the move's
// animation word in the table of the defender's build (0x80087330, 720 bytes per build, attrs +1).
// - kind 0: the attacker's current move (+0x448) with its animation word +0x44C.
// - Else move `kind` with its word from 0x80096370 by the attacker's slot.
// - Returns the sum cut to an s16.
// Its code runs on to 0x800F6743 (0x800F66BC and 0x800F671C are listed as their own functions).
// No Mercy: move_anim_offset (0x800EC7D8), not paired by the group. No difference found beyond the
// addresses and offsets.
s32 move_anim_offset(Wrestler *attacker, Wrestler *defender, s32 kind) {
    s32 move = kind;  // t0
    u16 anim;         // a3
    if ((s16)kind == 0) {
        anim = attacker->move_anim2;
        move = (u16)attacker->move_num;  // lhu
    } else {
        // the move-record indices (No Mercy A_MOVE_RECORD_IDS)
        anim = mem_u16(A_MOVE_RECORD_IDS + (u32)((s32)attacker->slot * 1096) + (u32)(2 * (s32)(s16)kind));
    }
    s32 build = mem_s8(defender->attrs + 1);
    s32 anim_num = (s16)anim;
    // the variant table by build (No Mercy A_BUILD_MOVE_VARIANTS)
    u8 variants = mem_u8(A_BUILD_MOVE_VARIANTS + (u32)(build * 720) + (u32)(anim_num / 4));
    s32 shift = 6 - 2 * (s32)(anim & 3);
    return (s16)(move + ((variants >> shift) & 3) + 1);
}

// N64 0x800F66BC: no code of its own: the middle of move_anim_offset (the kind != 0 table read and the
// variant lookup); decompiled there.

// N64 0x800F671C: not a function of its own: the last ten instructions of move_anim_offset (0x800F6684-0x800F6744,
// which the symbol file also splits at 0x800F66BC). It reads the registers move_anim_offset leaves live (a0 = the
// move number & 3, v0 = the packed byte from the 0x80087330 table, t0 = the base value) and returns
// (s16)(t0 + ((v0 >> (6 - 2 * a0)) & 3) + 1). Nothing calls it; it is decompiled as part of move_anim_offset.
// ? No body written here: a C++ function cannot receive v0 / t0. The literal step, for move_anim_offset's decomp:
//     return (s16)(base + ((packed >> (6 - 2 * (move & 3))) & 3) + 1);

// N64 0x800F6744: makes a move the wrestler's current one: the move number (+0x448), its 32-byte move record
// (0x8009CE50 + 32 x move, kept as an N64 address at +0x450) and the wrestler's own slot as the move's owner
// (+0x444).
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    u8 owner = (u8)w->slot;
    w->move_num = (s16)move;
    w->move = A_GENERIC_MOVES + (u32)((s32)(s16)move << 5);  // the move records (32 bytes a move)
    w->move_slot = owner;
}

// N64 0x800F676C: clears a slot's move-use table: 87 entries of two words (0x8009F2D0 + 8 x (87 x slot + i)).
void stats_clear(s32 slot) {
    s32 base = (s32)(s8)slot * 87 * 8;
    for (s16 i = 0; i < 87; i++) {
        u32 entry = A_MOVE_STATS + (u32)(base + ((s32)i << 3));  // ? per-slot table, 87 entries of 8 bytes
        mem_w32(entry + 0, 0);
        mem_w32(entry + 4, 0);
    }
}

// N64 0x800F6964: counts one use of the wrestler's current table entry (+0x44E; 87 = none): the entry's second
// word in the slot's move-use table (0x8009F2D4 + 8 x (87 x slot + entry)) goes up by one, stopping at
// 0xFFFFFFFF.
void stats_count_landed(Wrestler *w) {
    s16 entry = w->stat_kind;
    if (entry == 87)  // no entry
        return;
    u32 addr = A_MOVE_STATS_LANDED + (u32)(((s32)w->slot * 87 + entry) << 3);
    u32 count = mem_u32(addr);
    if (count < 0xFFFFFFFFu)
        mem_w32(addr, count + 1);
}

// N64 0x800F69C4: the total of a slot's move-use counts: the second word of all 87 entries of its table
// (0x8009F2D4 + 8 x (87 x slot + i)), summed as a 64-bit number (returned in v0:v1).
u64 stats_landed_total(s32 slot) {
    s32 base = (s32)(s8)slot * 87 * 8;
    u64 total = 0;
    for (s16 i = 0; i < 87; i++)
        total += (u64)mem_u32(A_MOVE_STATS_LANDED + (u32)(base + ((s32)i << 3)));
    return total;
}

// N64 0x800F6A48: measures one entry of a slot's CPU list block (0x8016EAE0, 120 bytes a slot, 8 an entry: f32
// reach, s16 frame count) per call, the entry number kept at 0x8014D20E (0..16).
// - Returns 1 once the last entry is done (the counter wraps to 0), else 0.
// - The code runs on through 0x800F6B54 (the group's move_metrics_measure_mid is its middle) to 0x800F6FC0.
// - Sound off; the wrestler at the origin facing 0, flags40 8; the entry's move from the table at 0x8014D1EC.
// - Entry 11: plays every move 256..264; for each that has an animation (+0x44A), adds its frame count (+0x430)
//   and its reach (2 x the record's +2 x the attribute scale) into entry 11, then averages both over the count.
// - Entries 12, 13: plays the entry's move; the entry is its frame count and reach.
// - Entries 15, 16: plays the move with the style-1 animation; unless +0x42E is 2, marks the move in the slot's
//   move records (0x8009FDDC + 0x4480 x slot + 32 x move) with 0x02000000. Nothing is stored in the block.
// - Entries 0..10, 14: plays the move (14: the table value is the animation itself, no move is started), runs
//   the model through all +0x430 frames, and stores the distance from the wrestler to the move's offset point
//   (the 0x80097544 table) and the frame count.
// - Then flags40 0, animation 5648, sound back on, the entry number advances.
s32 move_metrics_measure(s32 slot) {
    s32 slot_index = (s8)slot;
    // the original does not check the slot
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("move_metrics_measure: slot out of range");
    Wrestler *w = &g_wrestlers[slot_index];
    s16 entry = mem_s16(0x8014D20E);  // the entry being measured

    mem_w16(A_ANIM_SOUND_ON, 0);
    w->flags40 = flags40::InRing;
    w->pos.x = 0.0f;
    w->pos.z = 0.0f;
    w->facing = 0;
    u16 move = mem_u16(0x8014D1EC + (u32)((s32)entry << 1));  // the entry's move (or animation for 14)

    if (entry == 11) {
        // entry 11: the average over moves 256..264
        u32 block = (u32)(slot_index * 120);
        s32 count = 0;
        mem_w16(0x8016EB3C + block, 0);  // entry 11 frames
        mem_w32(0x8016EB38 + block, 0);  // entry 11 reach (0.0f)
        s32 move_index = 256;
        do {
            wrestler_start_move(w, slot_index, (s16)move_index);
            if (w->move_anim != 0) {
                wrestler_set_anim(w, anim_style(w, 0), 0);
                mem_w16(0x8016EB3C + block, (u16)(mem_u16(0x8016EB3C + block) + w->anim_player[8]));
                f64 reach = (f64)mem_s16(w->move + 2);
                f64 scale = (f64)mem_f32(A_BUILD_SCALES + (u32)((s32)mem_s8(w->attrs + 20) << 2));  // attribute scale
                reach = reach + reach;
                reach = reach * scale;
                mem_wf32(0x8016EB38 + block, (f32)((f64)mem_f32(0x8016EB38 + block) + reach));
                count++;
            }
            move_index++;
        } while ((s16)move_index < 265);

        s16 n = (s16)count;
        if (n != 0) {
            u32 slot_block = (u32)((s32)(s8)slot * 120);
            s16 frames = (s16)WM_DIV(mem_s16(0x8016EB3C + slot_block), n);  // div at 0x800F6C20
            mem_wf32(0x8016EB38 + slot_block, mem_f32(0x8016EB38 + slot_block) / (f32)n);
            mem_w16(0x8016EB3C + slot_block, (u16)frames);
        }
    } else if ((u16)(entry - 12) < 2) {
        // entries 12, 13: one move's frames and reach
        wrestler_start_move(w, slot_index, (s16)move);
        wrestler_set_anim(w, anim_style(w, 0), 0);
        u32 addr = A_AI_MOVE_REACH + (u32)((slot_index * 15 + mem_s16(0x8014D20E)) << 3);
        mem_w16(addr + 4, w->anim_player[8]);
        f64 reach = (f64)mem_s16(w->move + 2);
        f32 scale = mem_f32(A_BUILD_SCALES + (u32)((s32)mem_s8(w->attrs + 20) << 2));  // attribute scale
        reach = reach + reach;
        reach = reach * (f64)scale;
        mem_wf32(addr, (f32)reach);
    } else if (entry >= 15) {
        // entries 15, 16: mark the move in the slot's move records
        s16 move_index = (s16)move;
        wrestler_start_move(w, slot_index, move_index);
        wrestler_set_anim(w, anim_style(w, 1), 0);
        if (w->anim_player[6] != 2) {
            // the slot's move records
            u32 record = A_MOVESET_FLAGS + (u32)((s32)move_index << 5) + (u32)(slot_index * 0x4480);
            mem_w32(record, mem_u32(record) | 0x02000000);
        }
    } else {
        // entries 0..10, 14: the distance to the move's offset point
        s32 anim;
        if (entry < 14) {
            wrestler_start_move(w, slot_index, (s16)move);
            anim = anim_style(w, 0);
        } else {
            anim = (s16)move;  // entry 14: the table value is the animation
        }
        wrestler_set_anim(w, anim, 0);
        for (s16 i = 0; i < (s32)w->anim_player[8]; i++)
            model_animate((s8)slot, w->anim_id, i, &w->pos, 0, 0);

        // ? the offset table at 0x80097544: 2480 bytes a slot, 124 bytes per +0x0D value of the move record
        u32 point = A_MODEL_JOINTS_1BASED + (u32)((s32)mem_s8(w->move + 13) * 124 + slot_index * 2480);
        Vec3 target;
        target.x = mem_f32(point + 0);
        target.z = mem_f32(point + 8);
        target.y = mem_f32(point + 4);
        f32 dist = vec_xz_offset(&w->pos, &target, nullptr);
        u32 addr = A_AI_MOVE_REACH + (u32)((slot_index * 15 + mem_s16(0x8014D20E)) << 3);
        mem_wf32(addr, dist);
        mem_w16(addr + 4, w->anim_player[8]);
    }

    w->flags40 = 0;
    wrestler_set_anim(w, 5648, 0);
    mem_w16(A_ANIM_SOUND_ON, 1);
    u16 next = (u16)(mem_u16(0x8014D20E) + 1);
    mem_w16(0x8014D20E, next);
    if ((s16)next < 17)
        return 0;
    mem_w16(0x8014D20E, 0);
    return 1;
}

// N64 0x800F6B54: not a function of its own: the middle of move_metrics_measure (0x800F6A48-0x800F6FC0), from the
// wrestler_set_anim call inside entry 11's loop to the epilogue. It uses move_metrics_measure's saved registers and
// stack frame; its code is in move_metrics_measure above.

// N64 0x800F76E8: puts a wrestler into the state a finished move leaves it in, from the end pose the move set
// (+0x42F, copied to end_pose +0x5D).
// - 0..2: settle (state 51), turned (flags8a |= 0x10).
// - 3: off balance (54); 4: dazed (53).
// - 7, 8: corner slump (24) at step 3, flags8a bit 0 = not the pose's bit 0.
// - 10: held upside down (55) at step 1.
// - Else 20..47: down (52), flags8a bit 0 = the pose's bit 0, flags40 0x400 for 44 and 45.
// - Else stand (1).
// - Each state change clears the step, +0x3C, +0x420 and +0x0E, calls input_apron_dpad(w, 0, 0, 0, 0) and sets the
//   standard flag words.
void wrestler_settle_pose(Wrestler *w) {
    w->end_pose = w->anim_player[7];
    s32 pose = (s8)w->end_pose;
    s16 new_state;
    s16 step;
    switch ((u32)pose < 11 ? pose : -1) {
    case 0:
    case 1:
    case 2: {
        u16 old_flags8a = w->flags8a;
        w->state = state::SettleAfterAnimation;  // settle
        w->state_step = 0;
        w->state_counter = 0;
        w->state_flags = 0;
        w->state_timer = 0;
        w->flags8a = old_flags8a | flags8a::SettleGetUp;
        goto plain;
    }
    case 3:
        new_state = state::OffBalance;  // off_balance
        goto set_state;
    case 4:
        new_state = state::Dazed;  // dazed
        goto set_state;
    case 7:
    case 8:
        if (w->end_pose & 1)
            w->flags8a &= (u16)~flags8a::FaceDown;
        else
            w->flags8a |= flags8a::FaceDown;
        w->state = state::SlumpedInCorner;  // corner_slump
        step = 3;
        goto stepped;
    case 10:
        w->state = state::HeldUpsideDown;  // held_upside_down
        step = 1;
        goto stepped;
    default:
        if ((u32)(w->end_pose - 20) < 28) {
            // down poses 20..47
            if (w->end_pose & 1)
                w->flags8a |= flags8a::FaceDown;
            else
                w->flags8a &= (u16)~flags8a::FaceDown;
            if ((u32)(w->end_pose - 44) < 2)
                w->flags40 |= flags40::Sitting;
            else
                w->flags40 &= (u16)~flags40::Sitting;
            w->down_hit_count = 0;
            w->down_hit_kind = 0;
            new_state = state::LyingDown;  // down
        } else {
            new_state = state::Standing;  // stand
        }
        goto set_state;
    }

set_state:
    w->state = new_state;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;
plain:
    input_apron_dpad(w, 0, 0, 0, 0);
    w->flags88 &= (u16)~flags88::RunAgain;
    w->flags8c &= (u16)~flags8c::RunStrikeCamera;
    w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
    w->flags40 |= flags40::Busy;
    w->flags8a &= (u16)~flags8a::PushingDazed;
    w->flags88 |= (flags88::StateSet | flags88::RunAgain);
    return;

stepped: {
    // the state is stored; the step is set after input_apron_dpad
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->state_timer = 0;
    input_apron_dpad(w, 0, 0, 0, 0);
    u16 old_flags8a = w->flags8a;
    u16 old_flags8c = w->flags8c;
    u16 old_flags_f7 = w->flags_f7;
    u16 old_place = w->flags40;
    w->flags88 &= (u16)~flags88::RunAgain;
    u16 old_flags88 = w->flags88;
    w->state_step = step;
    w->flags8a = old_flags8a & (u16)~flags8a::PushingDazed;
    w->flags8c = old_flags8c & (u16)~flags8c::RunStrikeCamera;
    w->flags_f7 = old_flags_f7 & (u16)~flags_f7::ShakingClimber;
    w->flags40 = old_place | flags40::Busy;
    w->flags88 = old_flags88 | (flags88::StateSet | flags88::RunAgain);
}
}

// N64 0x800F7A8C: a slot's byte +0x63.
u8 wrestler_team_member(s16 slot) {
    // the original does not check the slot
    if ((u32)slot >= 4) WM_UNDECOMPILED("wrestler_team_member: slot out of range");
    return g_wrestlers[slot].team_member;
}

// N64 0x800F7AC0: with flags8a 0x800, moves the wrestler to the x, z of +0xAC and then to 264 units out along
// the side its ring zone (+0x68) names (0: +z, 1: +x, 2: -z, 3: -x; any other zone keeps the point) and returns
// 1; else returns 0.
s32 apron_line_snap(Wrestler *w) {
    if (!(w->flags8a & flags8a::ApronLine))
        return 0;
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 264.0f; break;
    case ring_side::Right: w->pos.x = 264.0f; break;
    case ring_side::Near: w->pos.z = -264.0f; break;
    case ring_side::Left: w->pos.x = -264.0f; break;
    }
    return 1;
}

// N64 0x800F7BD8: whether a run-in is possible or under way: 1 when match flag byte 0x8016ED2A has 0x40, or
// when A_RUNIN_FLAGS has 0x200 and any of the four records has its +0x02 halfword other than -1; else 0.
s32 match_can_interrupt() {
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)  // match flag byte (No Mercy-like match flags at 0x8016ED2A)
        return 1;
    u16 runin = mem_u16(A_RUNIN_FLAGS) & runin_flags::Arrived;
    for (s16 i = 0; i < 4; i++) {
        // ? the record's +0x02 halfword (lh, in _unk01): -1 when the slot is unused for this purpose
        if (g_wrestlers[i].roster_id != -1 && runin != 0)
            return 1;
    }
    return 0;
}

// N64 0x800F7C9C: whether wrestler w may do the move command `command` against o, by w's flags78 position
// bits, w's attribute word (+0x38 of the attrs record) and, for some commands, flags_ee 0x04 and o's location.
// - 70 / 81 / 71 / 82: flags78 0x800 and 0x04, with 0x01 (70, 81) or 0x02 (71, 82); 0x80 clear (70, 71) or set
//   (81, 82); attribute bit 0x01 / 0x02 / 0x04 / 0x08.
// - 147 / 151 / 128 / 138: flags78 0x200 / 0x400 / 0x100 / 0x100 and 0x80; attribute bit 0x800 / 0x1000 /
//   0x200 / 0x400; then flags78 & 0x05 must be 0x05.
// - 102, 103: attribute 0x10, flags_ee 0x04, o in flags40 0x800 with o->flags86 & 0x220, and w and o sharing
//   flags40 0x28.
// - 257 / 275: attribute 0x2000 / 0x8000, flags_ee 0x04, o not in flags40 0x200.
// - 262: attribute 0x4000, flags_ee 0x04, o IN flags40 0x200 (the opposite test of 257 / 275).
// - Anything else (104, 105, 106 included): 0.
s32 move_allowed(Wrestler *w, Wrestler *o, s32 command) {
    u32 position;        // w's flags78 position bits
    u32 attribute_bit;   // the attribute bit tested
    switch ((s16)command) {
    case 70:
        position = w->flags78;
        if (!(position & flags78::Lockup) || !(position & flags78::FinisherMode) || !(position & flags78::Strong) ||
            (position & flags78::Rear))
            return 0;
        return (mem_u32(w->attrs + 0x38) & 0x1) != 0;
    case 81:
        position = w->flags78;
        if (!(position & flags78::Lockup) || !(position & flags78::FinisherMode) || !(position & flags78::Strong) ||
            !(position & flags78::Rear))
            return 0;
        return (mem_u32(w->attrs + 0x38) & 0x2) != 0;
    case 71:
        position = w->flags78;
        if (!(position & flags78::Lockup) || !(position & flags78::FinisherTauntBoost) ||
            !(position & flags78::Strong) || (position & flags78::Rear))
            return 0;
        return (mem_u32(w->attrs + 0x38) & 0x4) != 0;
    case 82:
        position = w->flags78;
        if (!(position & flags78::Lockup) || !(position & flags78::FinisherTauntBoost) ||
            !(position & flags78::Strong) || !(position & flags78::Rear))
            return 0;
        return (mem_u32(w->attrs + 0x38) & 0x8) != 0;
    case 147:
        position = w->flags78;
        if (!(position & flags78::DefenderOnApron))
            return 0;
        attribute_bit = mem_u32(w->attrs + 0x38) & 0x800;
        break;
    case 151:
        position = w->flags78;
        if (!(position & flags78::AttackerOnApron))
            return 0;
        attribute_bit = mem_u32(w->attrs + 0x38) & 0x1000;
        break;
    case 128:
        position = w->flags78;
        if (!(position & flags78::CornerSlumped))
            return 0;
        attribute_bit = mem_u32(w->attrs + 0x38) & 0x200;
        break;
    case 138:
        position = w->flags78;
        if (!(position & flags78::CornerSlumped) || !(position & flags78::Rear))
            return 0;
        attribute_bit = mem_u32(w->attrs + 0x38) & 0x400;
        break;
    case 102:
    case 103: {
        if (!(mem_u32(w->attrs + 0x38) & 0x10))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        u16 opponent_place = o->flags40;
        if (!(opponent_place & flags40::Running))
            return 0;
        if (!(o->flags86 & (flags86::Whipped | flags86::RopeReversal)))
            return 0;
        return ((w->flags40 & opponent_place) & (flags40::InRing | flags40::OnFloor)) != 0;
    }
    case 275:
    case 257:
        if (!(mem_u32(w->attrs + 0x38) & ((s16)command == 275 ? 0x8000 : 0x2000)))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        if (o->flags40 & flags40::Down)
            return 0;
        return 1;
    case 262:
        if (!(mem_u32(w->attrs + 0x38) & 0x4000))
            return 0;
        if (!(w->flags_ee & flags_ee::FinisherMode))
            return 0;
        // the asm returns 1 here when o IS in flags40 0x200 (257 / 275 return 0 for it)
        return (o->flags40 & flags40::Down) != 0;
    default:
        return 0;
    }
    // 147, 151, 128, 138: the attribute bit, then flags78 0x01 and 0x04 both set
    if (attribute_bit == 0)
        return 0;
    return (position & (flags78::FinisherMode | flags78::Strong)) == (flags78::FinisherMode | flags78::Strong) ? 1 : 0;
}

// N64 0x800F8310: in a match of type 0x20000 with the wrestler in the ring (flags40 0x08), starts state 171
// on a press:
// - C-right (pressed 0x0001): faces the side dpad_ring_side picks from the d-pad.
// - A or B (0xC000): when the opponent is in flags40 0x80 and either 100 away or more than 350 high, needs the
//   d-pad toward the opponent's ring zone held and faces that zone.
// - Returns 1 when it started the state.
s32 cage_climb_check(u32 ctx, u16 dpad) {
    if (!(g_match_type & match_type::Cage))
        return 0;
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->flags40 & flags40::InRing))
        return 0;
    u16 pressed = g_cur_pressed;  // ctx +0x1E
    if (pressed & btn::CRight) {
        s16 side = dpad_ring_side(w, (u16)(dpad & 0xFFFF));
        g_cur_wrestler->dir = side;
    } else {
        if (!(pressed & (btn::A | btn::B)))
            return 0;
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (!(o->flags40 & flags40::CageWall))
            return 0;
        // ctx +0x30: the distance to the opponent
        if (!(100.0 < (f64)mem_f32(ctx + 0x30))) {
            if (!(350.0 < (f64)o->pos.y))
                return 0;
        }
        s16 zone = o->ring_zone;
        // 0x8014E630: the side d-pad bits by ring zone (u16)
        u16 bits = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)zone);
        if (!(g_cur_buttons & (bits & dpad)))  // ctx +0x1C
            return 0;
        w->dir = zone;
    }
    wrestler_set_state_now(g_cur_wrestler, state::CageClimbStart);
    return 1;
}

// N64 0x800F842C: a paired scripted move driven by button presses (state_step 0-4).
// - 0: pair_scripted_place, anim 6534 (mode 2), aux_timer = (140 - spirit) / 8, slide_frames 0, then on to 1.
// - 1: pair_slide_step; when it reports done, step 2.
// - 2: on the last animation frame, anim 6535 (mode 1), step 3.
// - 3: slide 4.0 and keep in bounds; on the last animation frame with state_counter bit 0 clear, anim 6536
//   (mode 3) and step 4; with it set, clear it. Then each press of 0xC031 sets state_counter bit 0, counts
//   slide_frames; every second press, with the opponent in flags40 0x80 at w's dir zone, +1 spirit to w and
//   -1 to the opponent; once slide_frames passes aux_timer, flags_f7 0x01 and slide_frames 0.
// - 4: slide 4.0, keep in bounds, move_event(ctx, 0).
void state_AB_cage_climb_start_body(u32 ctx) {
    Wrestler *w;
    switch ((u32)(s32)g_cur_wrestler->state_step) {  // sltiu: unsigned < 5
    case 0:
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        wrestler_set_anim(g_cur_wrestler, 6534, 2);
        w = g_cur_wrestler;
        w->aux_timer = (s16)((140 - (s32)w->spirit) / 8);  // signed division (bltzl +7, sra 3)
        g_cur_wrestler->slide_frames = 0;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        if ((s8)pair_slide_step(g_cur_wrestler, nullptr) == 0)  // tests the low byte
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2:
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1)
            return;
        wrestler_set_anim(w, 6535, 1);
        g_cur_wrestler->state_step++;
        return;
    case 3:
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1) {
            u16 counter = w->state_counter;
            if (!(counter & 0x1)) {
                wrestler_set_anim(w, 6536, 3);
                g_cur_wrestler->state_step++;
                return;
            }
            w->state_counter = counter & 0xFFFE;
        }
        if (!(g_cur_pressed & (btn::A | btn::B | btn::L | btn::R | btn::CRight)))  // ctx +0x1E
            return;
        g_cur_wrestler->state_counter |= 0x1;
        g_cur_wrestler->slide_frames++;
        w = g_cur_wrestler;
        if (!(w->slide_frames & 0x1)) {
            Wrestler *o = g_cur_opponent;
            if ((o->flags40 & flags40::CageWall) && o->ring_zone == w->dir) {
                wrestler_add_spirit(w, 1);
                wrestler_add_spirit(g_cur_opponent, -1);
                w = g_cur_wrestler;
            }
        }
        if (w->aux_timer < w->slide_frames) {  // lh: aux_timer read signed
            w->flags_f7 |= flags_f7::ShakingClimber;
            g_cur_wrestler->slide_frames = 0;
        }
        return;
    case 4:
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F87E0: a move that throws the wrestler up and drops him (state_step 0-3).
// - 0: anim 6542 (mode 9), step 1.
// - 1: on the last animation frame: step_vec (0, -20, 0), anim 6543 (mode 9), flags40 0xB8 cleared and 0x08
//   set (in the ring), wrestler_set_step(-1).
// - 2: keep in bounds, translate by step_vec, step_vec.y -= 3 (f64); once point_120.y <= 100, pos.y = 90,
//   anim 6544 (mode 1), step 3.
// - 3: keep in bounds, move_event(ctx, 598).
void state_AD_cage_fall_off_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6542, 9);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (w->anim_frames_left != 1)
            break;
        w->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -20.0f;
        wrestler_set_anim(g_cur_wrestler, 6543, 9);
        g_cur_wrestler->flags40 &= (u16)~flags40::AnyPlace;
        g_cur_wrestler->flags40 |= flags40::InRing;
        wrestler_set_step(g_cur_wrestler, -1);
        break;
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);  // translate (No Mercy wrestler_translate)
        w = g_cur_wrestler;
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        if (!((f64)w->point_120.y <= 100.0))
            break;
        w->pos.y = 90.0f;
        wrestler_set_anim(g_cur_wrestler, 6544, 1);
        g_cur_wrestler->state_step++;
        break;
    case 3:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 598);
        break;
    }
}

// N64 0x800F8A4C: a move that lifts the wrestler to height 308 over aux_timer frames (state_step 0-1).
// - 0: anim 6529 (mode 14), aux_timer 12, step 1.
// - 1: while aux_timer > 0, pos.y moves 1/aux_timer of the way to 308 (f64) and aux_timer counts down; past
//   the frame in +0x439, flags40 0xB8 cleared and 0x08 set and keep in bounds; then move_event(ctx, 599).
void state_AF_cage_yank_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6529, 14);
        g_cur_wrestler->aux_timer = 12;
        g_cur_wrestler->state_step++;
        break;
    case 1: {
        s16 frames_left = w->aux_timer;  // lh: read signed
        if (frames_left > 0) {
            f64 y = (f64)w->pos.y;
            w->pos.y = (f32)(y + (308.0 - y) / (f64)(s32)frames_left);
            g_cur_wrestler->aux_timer--;
        }
        w = g_cur_wrestler;
        // +0x439: a u8 frame number (the frame the wrestler is back in the ring)
        if ((s32)w->anim_player[17] < w->anim_frame) {
            w->flags40 &= (u16)~flags40::AnyPlace;
            g_cur_wrestler->flags40 |= flags40::InRing;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 599);
        break;
    }
    }
}

// N64 0x800F8C58: turn to one side (state_step 0-1): anim 6524 or 6525 (mode 14) by the sign of the angle
// from the wrestler's ring-zone side angle to the opponent; on the last animation frame anim 6482 (mode 14)
// and state 1.
void state_B3_cage_wall_turn_to_opponent_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        // ctx +0x38: the angle to the opponent; angle_diff: angle_diff
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone), mem_s32(ctx + 0x38));
        s32 anim = ((diff >> 31) & 0x197D) | 0x197C;  // 6525 when diff < 0, else 6524
        wrestler_set_anim(g_cur_wrestler, anim, 14);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        if (w->anim_frames_left != 1)
            break;
        wrestler_set_anim(w, 6482, 14);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        break;
    }
}

// N64 0x800F8D00: a jump down from a height (state_step 0-3).
// - 0: anim 6489 (mode 9), step 1.
// - 1: on the last animation frame: the opponent's end_flags 0x100 and pair_other = this slot; facing the
//   side angle of the ring zone (0x8014E600), step_vec (0, -2.61, 0), anim 6493 (mode 9), step 2.
// - 2: on the last animation frame wrestler_restart_anim(6493, 8); otherwise translate by step_vec and, below
//   height 218, anim 6484 (mode 14), step 3.
// - 3: when the animation is over: anim_end_apply, flags40 0xB8 cleared and 0x20 set (on the floor),
//   pos.y 0, state 51.
void state_B4_cage_escape_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6489, 9);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (w->anim_frames_left != 1)
            break;
        g_cur_opponent->end_flags |= end_flags::CageEscaped;
        g_cur_opponent->pair_other = (s8)(u8)g_cur_slot;  // lbu ctx +0x00, sb
        w = g_cur_wrestler;
        // 0x8014E600: s32 per side (No Mercy's A_SIDE_IN_ANGLES)
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
        g_cur_wrestler->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -2.61f;  // 0xC0270A3D
        wrestler_set_anim(g_cur_wrestler, 6493, 9);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        if (w->anim_frames_left == 1) {
            wrestler_restart_anim(w, 6493, 8);
            break;
        }
        wrestler_translate(w, &w->step_vec);  // translate (No Mercy wrestler_translate)
        w = g_cur_wrestler;
        if (!((f64)w->pos.y < 218.0))
            break;
        wrestler_set_anim(w, 6484, 14);
        g_cur_wrestler->state_step++;
        break;
    case 3:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        g_cur_wrestler->flags40 &= (u16)~flags40::AnyPlace;
        g_cur_wrestler->flags40 |= flags40::OnFloor;
        g_cur_wrestler->pos.y = 0.0f;  // sw zero
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        break;
    }
}

// N64 0x800F9690: a slide toward the ropes with a window for a rope press (state_step 0-1).
// - 0: anim 6533 (mode 3); dir = the ring side side_point finds ahead of point_120 by facing; step 1.
// - 1: slide 2.0.
//   - Up to the frame in +0x431: keep in bounds (4.0, joints 2); a wall met, state_counter bit 0 clear, and the
//     frame at least +0x430: past +0x431 releases, else with a wall bit of the side's d-pad bits (0x8014E630
//     by dir) flags_f7 0x01 and state_counter 0x01.
//   - Past +0x431: flags_f7 0x01 cleared and keep in bounds (4.0, 0xFFFFE).
//   - Then move_event(ctx, 0).
void state_B8_run_at_cage_climber_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 6533, 3);
        w = g_cur_wrestler;
        s32 side = side_point(&w->point_120, w->facing, nullptr);  // a2 = 0: no point out
        g_cur_wrestler->dir = (s16)side;
        g_cur_wrestler->state_step++;
        break;
    }
    case 1: {
        wrestler_slide(w, 2.0f);
        w = g_cur_wrestler;
        // +0x430 / +0x431: u8 frame numbers (the press window's first and last frames)
        s32 release = (s32)w->anim_player[9] < w->anim_frame;
        if (!release) {
            u32 walls = keep_in_bounds_self(w, 4.0f, 0, 2);
            if (walls != 0) {
                w = g_cur_wrestler;
                if (!(w->state_counter & 0x1)) {
                    s16 frame = w->anim_frame;
                    if (!(frame < (s32)w->anim_player[8])) {
                        if ((s32)w->anim_player[9] < frame) {
                            release = 1;
                        } else if (walls & mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir)) {
                            // 0x8014E630: the side d-pad bits by ring zone (u16)
                            w->flags_f7 |= flags_f7::ShakingClimber;
                            g_cur_wrestler->state_counter |= 0x1;
                        }
                    }
                }
            }
            if (!release) {
                w = g_cur_wrestler;
                release = (s32)w->anim_player[9] < w->anim_frame;
            }
        }
        if (release) {
            w = g_cur_wrestler;
            w->flags_f7 &= (u16)~flags_f7::ShakingClimber;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 0);
        break;
    }
    }
}

// N64 0x800F9B0C: a turnbuckle move (state_step 0-1): anim 6526 (mode 14), flags_ee 0x02 moved to 0x04;
// then turnbuckle_check(ctx, 1) and move_event(ctx, 92) each frame.
void state_BB_cage_wall_taunt_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 6526, 14);
        w = g_cur_wrestler;
        u8 flags = w->flags_ee;
        if (flags & flags_ee::Special) {
            w->flags_ee = flags & (u8)~flags_ee::Special;
            g_cur_wrestler->flags_ee |= flags_ee::FinisherMode;
        }
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        turnbuckle_check(ctx, 1);
        move_event(ctx, 92);
        break;
    }
}

// N64 0x800F9BA8: a side point of w for the ropes test: joint `kind` of w (the 16-byte joint records at +0x9C)
// turned by the side angle of w's own ring zone (A_SIDE_ANGLES), written to the RDRAM Vec3 at `out`.
// - Then out.z takes the joint's +4 word.
// - out.x is moved by the s8 table 0x8014D210[zone][w->ring_zone]: 2 pushes it 1120 toward the middle
//   (x < 0: +1120, else -1120), any other value adds value x 560.
void cage_wall_unfold_point(Wrestler *w, s16 zone, s16 kind, u32 out) {
    s32 side_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone);
    s32 angle = angle_diff(0, side_angle);
    const Vec3 *joint = (const Vec3 *)((u8 *)w + 0x9C + 16 * (s32)kind);  // x at +0, z at +8 of the record
    // out lives in RDRAM: copy it through a host Vec3 for point_at_offset (which writes x and z only).
    Vec3 point = {mem_f32(out), mem_f32(out + 4), mem_f32(out + 8)};
    point_at_offset(nullptr, joint, angle, &point);
    mem_wf32(out, point.x);
    mem_wf32(out + 8, point.z);
    // ? the joint record's +4 word (y) is stored over out.z (swc1 +8), replacing the turned z just written.
    mem_wf32(out + 8, wf<f32>(w, 0xA0 + 16 * (s32)kind));
    s8 push = mem_s8(0x8014D210 + 4u * (u32)(s32)zone + (u32)(s32)w->ring_zone);
    f64 new_x;
    if (push == 2) {
        f64 x = (f64)mem_f32(out);
        if (x < 0.0)
            new_x = 1120.0 + x;
        else
            new_x = x - 1120.0;
    } else {
        new_x = (f64)mem_f32(out) + (f64)(s32)push * 560.0;
    }
    mem_wf32(out, (f32)new_x);
}

// N64 0x800F9CCC: a bit per slot (bit i for slot i) of the loaded wrestlers (+0x02 not -1) in state 0xB5
// (cage climb).
u8 slots_in_state_b5() {
    s32 bits = 0;
    for (s16 i = 3; i >= 0; i--) {
        bits = bits << 1;
        Wrestler *wrestler = &g_wrestlers[i];
        if (wrestler->roster_id != -1 && wrestler->state == state::CageTopClimbOver)  // 0xB5 cage climb
            bits = bits | 1;
    }
    return (u8)bits;
}

// N64 0x800FB11C: 1 when `mode` is among the first n (at most 10) entries of the CPU's AI mode history
// (0x8016ECD8 + 20 x slot, s16 each; ai_mode_history_push fills it), else 0. No Mercy's ai_mode_recent.
s32 ai_mode_recent(s16 mode, s8 n) {
    if (n >= 11)
        n = 10;
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
    for (s32 i = 0; i < n; i++)
        if (mem_s16(history + 2u * (u32)i) == mode)
            return 1;
    return 0;
}

// N64 0x800FB918: the CPU's decision with both in the ring (where-class 0x10, and 0x20 with the opponent on
// the apron); ai_choose_mode calls it. Built like No Mercy's ai_decide_in_ring (0x800F1740), with this
// game's own modes, situations and tail. In order:
// - The tag deciders (ai_tag_partner_check, ai_tag_help_check, ai_tag_reach_check + ai_tag_reach, under
//   match type 0x10000 ai_tag_extra); the tag-out wish: mode 53.
// - Opponent on the apron (where 0x20), without rules 0x404, a 20% roll: the trait +38 chance
//   (0x8014D308) for 28 (leave the ring) unless 25 is in the last five modes; then beyond 170: 8.
// - By the opponent's situation: 0x11 / 0x16 ai_decide_wait_or_engage; 0x0E / 0x19 ai_decide_in_ring_main; 30
//   ai_decide_ropes when it acts; 31: beyond 170 8, from 130 40, else the trait +37 chance (0x8014D2FC) for 7,
//   else 1.
// - Opponent on the apron and the CPU in finisher mode (flags_ee 0x04): beyond 130 40, else 2.
// - An opponent with flags_ef 0x01 in situation 2 facing the CPU (within 170 angle units): a skill roll for
//   89, else the weighted table 0x8014D2DC.
// - Helping a grapple attempt (state 0x53, flags78 0x04, neither in finisher mode) on a target in the ring
//   (flags40 0x08): under match type 0x300 the teammate (type 0x100: slot ^ 2; type 0x200: the partner);
//   otherwise any loaded wrestler still in (end_flags 0x01 clear). Same opponent within 160: 1; another
//   target within 160: a skill roll (full against situations 8, 9, 13, else half) presses C-right.
// - Match type 0x20000: against situation 8, 9 or 13 with its own spirit 71+, when the s8 limit
//   0x8014D314[opp health / 50, at most 5] is below the opponent's time down: 116, unless 13 is recent.
// - ai_decide_vs_down; a finisher-mode opponent: ai_decide_change_area.
// - Within 170: with flags_ef 0x01 and trait +38 3, a standing opponent ... (24 / 40 / 15 / 7 / 3 / 33);
//   else by situation: 6 / 10 a skill roll (x 1.2 / 0.8 against 10 by the opponent's flags78 0x04) for
//   ai_decide_close (10) or ai_decide_opponent_focused, failing it the weighted table 0x8014D2A0 on a skill
//   roll, else 33;
//   8 ai_decide_special; 9 / 13 / 26 / 27 ai_decide_vs_lying; 11 ai_decide_far; 12 ai_decide_far_b; 15
//   ai_decide_close_b; others 24 against an opponent at flags40 0x01, else ai_decide_engage_chance.
// - Beyond: an opponent at flags40 0x01: skill roll 40, else 24; with flags_ef 0x01 and trait +38 3:
//   situation 8 40, else skill roll 8, else the table 0x8014D2C4; else on a skill roll: opponent in state 7
//   ai_decide_opponent_focused, else by situation (8 / 9 / 13: 42 in flags_ee 0x02, else ai_decide_vs_down_b or 40 and
//   on; 11 / 26 / 27, 12, 15 as above; others 4 on attrs +0x30 bit 0x04 and a 60% roll).
// - Last: under type and rule 0x400 with where 0x20: 8; else the trait +37 chance (0x8014D2F0) and a roll on
//   the skill value left in s1 for 8, otherwise the table 0x8014D2C4.
void ai_decide_in_ring() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot); inline in the original.
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    // The skill roll for the C-right press: the full skill against situations 8, 9 and 13, else half.
    auto help_skill = []() -> s32 {
        AiBlock *block = g_ai_cur_block;
        s16 situation = block->sit_opp;
        if (situation >= 8 && (situation < 10 || situation == 13))
            return (s32)(u16)block->skill;
        return (s32)block->skill / 2;
    };
    // s1: the skill value the C-right rolls leave behind; the last roll of the function reads it. On paths
    // that never set it, the original reads whatever its caller left in s1.
    s32 skill_roll = 0;
    bool skill_roll_set = false;

    if ((u8)ai_tag_partner_check())
        return;
    if ((u8)ai_tag_help_check())
        return;
    if ((u8)ai_tag_reach_check() && (u8)ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && (u8)ai_tag_extra())
        return;
    if ((u8)ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::ApronWalkTowardPartner);
        return;
    }
    if ((g_ai_cur_block->flags & ai_flags::RingVsApron) && !(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) && (u8)chance_check(200)) {
        if ((u8)chance_check(mem_s16(0x8014D308 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
        if (170.0 < (f64)g_ai_cur_block->dist_p) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    s16 situation = g_ai_cur_block->sit_opp;
    if (situation == 0x11 || situation == 0x16) {
        ai_decide_wait_or_engage();
        return;
    }
    if (situation == 0x0E || situation == 0x19) {
        ai_decide_in_ring_main();
        return;
    }
    if (situation == 30 && (u8)ai_decide_ropes())
        return;
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 31) {
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
        if (!(dist < 130.0)) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((u8)chance_check(mem_s16(0x8014D2FC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))  // trait +37
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_set_mode(ai_mode::EngageNearbyOpponent);
        return;
    }
    if ((block->flags & ai_flags::RingVsApron) && (g_ai_self->flags_ee & flags_ee::FinisherMode)) {
        if (130.0 < (f64)block->dist_p)
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if ((g_ai_opp->flags_ef & flags_ef::HoldingWeapon) && g_ai_cur_block->sit_opp == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 rel[4];  // dx, distance, dz, then the angle as an s32
        vec_xz_offset(&opp_point, &self_point, rel);
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw of the angle word
        if (abs_i(angle_diff(angle, g_ai_opp->facing)) < 170) {
            if ((u8)chance_check(g_ai_cur_block->skill)) {
                ai_set_mode(ai_mode::ReplyToRunner);
                return;
            }
            ai_pick_mode_weighted(0x8014D2DC);
            return;
        }
    }
    u32 type = g_match_type;
    if (type & (match_type::Singles | match_type::Tag)) {
        u8 mate_slot = 0;  // s0; one of the two bits is set here, so it is always written below
        if (type & match_type::Singles)
            mate_slot = (u8)((u8)g_ai_self->slot ^ 2);
        if (type & match_type::Tag) {
            // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
            u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
            if (partner_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER is not a wrestler record");
            mate_slot = (u8)g_wrestlers[partner_index].slot;
        }
        s8 mate_index = (s8)mate_slot;
        if ((u32)mate_index >= 4) WM_UNDECOMPILED("teammate slot out of range");  // the original does not check
        Wrestler *mate = &g_wrestlers[mate_index];
        if (mate->roster_id != -1) {
            s8 target_slot = mate->opponent;
            if ((u32)target_slot >= 4) WM_UNDECOMPILED("teammate's opponent out of range");  // the original does not check
            Wrestler *target = &g_wrestlers[target_slot];
            if ((target->flags40 & flags40::InRing) && mate->state == state::GrappleAttempt && (mate->flags78 & flags78::Strong) && !(mate->flags_ee & flags_ee::FinisherMode) &&
                !(g_ai_self->flags_ee & flags_ee::FinisherMode)) {  // 0x53 grapple attempt
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                if (g_ai_self->opponent == target_slot) {
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
                    if ((f64)vec_xz_offset(&self_point, &opp_point, nullptr) < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else if ((f64)vec_xz_offset(&self_point, &target->point_120, nullptr) < 160.0) {
                    skill_roll = help_skill();
                    skill_roll_set = true;
                    if ((u8)chance_check((s16)skill_roll)) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        }
    } else {
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->flags_ee & flags_ee::FinisherMode)
                continue;
            if (g_ai_self->flags_ee & flags_ee::FinisherMode)
                continue;
            if (other->roster_id == -1)
                continue;
            if (other->slot == g_ai_self->slot)
                continue;
            if (other->end_flags & end_flags::Out)
                continue;
            if (other->state != state::GrappleAttempt)  // 0x53 grapple attempt
                continue;
            if (!(other->flags78 & flags78::Strong))
                continue;
            s8 target_slot = other->opponent;
            if ((u32)target_slot >= 4) WM_UNDECOMPILED("other's opponent out of range");  // the original does not check
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            if (g_ai_self->opponent == target_slot) {
                if (!(g_wrestlers[target_slot].flags40 & flags40::InRing))
                    continue;
                Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
                if ((f64)vec_xz_offset(&self_point, &opp_point, nullptr) < 160.0) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
                continue;
            }
            if (!((f64)vec_xz_offset(&self_point, &g_wrestlers[target_slot].point_120, nullptr) < 160.0))
                continue;
            s8 target_again = other->opponent;  // read again
            if ((u32)target_again >= 4) WM_UNDECOMPILED("other's opponent out of range");  // the original does not check
            if (!(g_wrestlers[target_again].flags40 & flags40::InRing))
                continue;
            skill_roll = help_skill();
            skill_roll_set = true;
            if ((u8)chance_check((s16)skill_roll)) {
                ai_press_focus_switch();
                return;
            }
        }
    }
    if (g_match_type & match_type::Cage) {
        block = g_ai_cur_block;
        s16 cage_situation = block->sit_opp;
        if (cage_situation >= 8 && (cage_situation < 10 || cage_situation == 13) && block->spirit >= 71) {
            s8 health_band = (s8)((s32)block->opp_health / 50);
            if (health_band >= 6)
                health_band = 5;
            if (mem_s8(0x8014D314 + (u32)(s32)health_band) < block->opp_down &&
                !mode_recent(ai_mode::WalkToDownedOpponentAndPickUp)) {
                ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant1);
                return;
            }
        }
    }
    if ((u8)ai_decide_vs_down())
        return;
    if ((g_ai_opp->flags_ee & flags_ee::FinisherMode) && (u8)ai_decide_change_area())
        return;
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
            if (g_ai_opp->flags40 & flags40::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            if ((u8)chance_check(block->skill)) {
                block = g_ai_cur_block;
                if (block->sit_opp == 8) {
                    if (block->body_dist < block->dist)
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                    else
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                    return;
                }
                if ((u8)chance_check(700))
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((u8)chance_check(g_ai_cur_block->skill))
                ai_set_mode(ai_mode::WalkTowardOpponent);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FD08 (situation - 6)
        case 6:
        case 10: {
            block = g_ai_cur_block;
            s16 near_situation = block->sit_opp;
            skill_roll = (s32)(u16)block->skill;  // s1
            skill_roll_set = true;
            if (near_situation == 10) {
                f64 scale = (g_ai_opp->flags78 & flags78::Strong) ? 1.2 : 0.8;
                skill_roll = (s32)((f64)(s16)skill_roll * scale);  // trunc.w.d
            }
            if ((u8)chance_check((s16)skill_roll)) {
                if (g_ai_cur_block->sit_opp == 10)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if ((u8)chance_check(g_ai_cur_block->skill)) {
                ai_pick_mode_weighted(0x8014D2A0);
                return;
            }
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        }
        case 8:
            ai_decide_special();
            return;
        case 9:
        case 13:
        case 26:
        case 27:
            ai_decide_vs_lying();
            return;
        case 11:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if (g_ai_opp->flags40 & flags40::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            ai_decide_engage_chance();
            return;
        }
    }
    if (g_ai_opp->flags40 & flags40::Busy) {
        if ((u8)chance_check(block->skill))
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
        if (block->sit_opp == 8) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((u8)chance_check(block->skill))
            ai_set_mode(ai_mode::EvadeAndCounter);
        else
            ai_pick_mode_weighted(0x8014D2C4);
        return;
    }
    if ((u8)chance_check(g_ai_cur_block->skill)) {
        if (g_ai_opp->state == state::RunningShoulderBlock) {
            ai_decide_opponent_focused();
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FD70 (situation - 8)
        case 8:
        case 9:
        case 13:
            if (g_ai_self->flags_ee & flags_ee::Special) {
                ai_set_mode(ai_mode::ApronWaitAndTaunt);  // handler ai_mode_41_apron_wait_taunt
                return;
            }
            if ((u8)ai_decide_vs_down_b())
                return;
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // the original goes on to the last part below
            break;
        case 11:
        case 26:
        case 27:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if ((mem_u32(g_ai_self->attrs + 48) & 0x04) && (u8)chance_check(600)) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            break;
        }
    }
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) && (g_ai_cur_block->flags & ai_flags::RingVsApron)) {
        ai_set_mode(ai_mode::EvadeAndCounter);
        return;
    }
    if ((u8)chance_check(mem_s16(0x8014D2F0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        // ? the roll reads s1: the skill value of the last C-right roll above, or, when none ran, whatever the
        // caller (ai_choose_mode, or its own caller) left in s1.
        if (!skill_roll_set) WM_UNDECOMPILED("chance_check on the caller's s1 register");
        if ((u8)chance_check((s16)skill_roll)) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    ai_pick_mode_weighted(0x8014D2C4);
}

// N64 0x800FC7A8: against an opponent in finisher mode (ai_decide_in_ring): on a skill roll, 1 after setting a
// mode, else 0.
// - Where 0x1000, the two in different ring zones (+0x1E / +0x2C) and more than 200 apart: without
//   flags_ef 0x01, the chance 0x8014D328[trait +38] x the f32 0x8014D340[attrs +6] (truncated) for 95 (go to
//   area); then the trait +38 chance 0x8014D334 for 25 when neither 27 nor 28 is in the last five modes.
// - Otherwise (or failing those): the trait +37 chance 0x8014D31C, then 33 at 50%, else 36; failing it 0.
s32 ai_decide_change_area() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot); inline in the original.
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp && 200.0 < (f64)block->dist_p) {
        Wrestler *self = g_ai_self;
        if (!(self->flags_ef & flags_ef::HoldingWeapon)) {
            s16 base = mem_s16(0x8014D328 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
            f32 scale = mem_f32(0x8014D340 + 4u * (u32)(s32)mem_s8(self->attrs + 6));
            s16 chance = (s16)(s32)((f32)base * scale);  // trunc.w.s
            if ((u8)chance_check(chance)) {
                ai_set_mode(ai_mode::WalkToArea);
                return 1;
            }
        }
        if ((u8)chance_check(mem_s16(0x8014D334 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::DropOffApron) &&
            !mode_recent(ai_mode::LeaveRingThroughRopes)) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
    }
    if (!(u8)chance_check(mem_s16(0x8014D31C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))  // trait +37
        return 0;
    if ((u8)chance_check(500))
        ai_set_mode(ai_mode::WalkTowardOpponent);
    else
        ai_set_mode(ai_mode::RunAtOpponent);
    return 1;
}

// N64 0x800FF014: the CPU's decision for where-class 0x100 (ai_choose_mode). In order:
// - Under match type and rule 0x400: 25.
// - The tag deciders (as ai_decide_in_ring's).
// - Same ring zone as the opponent:
//   - Within 170: 30% 3 (strike); at flags40 0x10 under match type 0x200 without rule 0x40 and flags_e9
//     0x08, ai_apron_walk then 52; a 30% roll: without rule 0x04 the trait +38 chance (0x8014D4C4) for 27
//     unless 25 is recent, else 25 when neither 27 nor 28 is recent; then a 15% roll for 48.
//   - Beyond: the trait +38 chance for 27 unless 25 is recent; a 15% roll for 48; else 25 when neither 27 nor
//     28 is recent.
// - Another zone: the trait +38 chance for 27 unless 25 is recent; else 25 with flags_e9 0x08.
// ("Recent": in the first five entries of the mode history, inline in the original.)
void ai_decide_apron_vs_apron() {
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if ((u8)ai_tag_partner_check())
        return;
    if ((u8)ai_tag_help_check())
        return;
    if ((u8)ai_tag_reach_check() && (u8)ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && (u8)ai_tag_extra())
        return;
    if (g_ai_self->ring_zone == g_ai_opp->ring_zone) {
        if ((f64)g_ai_cur_block->dist_p < 170.0) {
            if ((u8)chance_check(300)) {
                ai_set_mode(ai_mode::Strike);
                return;
            }
            Wrestler *self = g_ai_self;
            if ((self->flags40 & flags40::OnApron) && (g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && !(self->flags_e9 & flags_e9::Legal) &&
                (u8)ai_apron_walk()) {
                ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
            if ((u8)chance_check(300)) {
                s16 chance = (s16)mem_u16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // lhu here
                if (!(g_match_rules & match_rules::InRingOnly) && (u8)chance_check(chance) && !mode_recent(ai_mode::HeadForRing)) {
                    ai_set_mode(ai_mode::DropOffApron);
                    return;
                }
                if (!mode_recent(ai_mode::DropOffApron) && !mode_recent(ai_mode::LeaveRingThroughRopes)) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if ((u8)chance_check(150))
                ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if ((u8)chance_check(mem_s16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if ((u8)chance_check(150)) {
            ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (mode_recent(ai_mode::DropOffApron))
            return;
        if (mode_recent(ai_mode::LeaveRingThroughRopes))
            return;
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if ((u8)chance_check(mem_s16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (g_ai_self->flags_e9 & flags_e9::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800FF50C: the CPU's in-ring decider (AI where-class 0x1000, from ai_choose_mode, also in state 0x8C).
// - The tag reach (ai_tag_reach_check then ai_tag_reach), and under match type 0x10000 ai_tag_extra.
// - Carrying (state 140): while the own ring quarter's corner (+0x50 + 4 x quarter) is over 130 away, holds the
//   d-pad towards that corner; nothing else.
// - ai_decide_floor_timeout, ai_tag_partner_check, ai_tag_help_check.
// - An opponent with flags_ef 0x01 in situation 2 facing the CPU (within 170 of its facing): mode 89 on a skill
//   roll, else the weighted list 0x8014D508.
// - An opponent with flags_ee 0x04: ai_decide_change_area; then ai_decide_floor_b.
// - Near (perceived distance under 170):
//   - A CPU with flags_ef 0x01 and trait +38 2 / 3: wait (24) against an opponent at flags40 0x01; else on a
//     skill roll 40 / 15 (situation 8, by body distance against distance) or 7 / 3; when it fails 33 / 24.
//   - Otherwise by the opponent's situation:
//     - 6 / 10: a skill roll (x 1.2 / x 0.8 by the opponent's flags78 0x04 in situation 10), to ai_decide_close
//       / ai_decide_opponent_focused.
//     - 8: ai_decide_special. 9 / 13 / 26: ai_decide_vs_lying.
//     - 11 / 12 / 15: ai_decide_far / ai_decide_far_b / ai_decide_close_b.
//     - Others: 24 at flags40 0x01, else ai_decide_engage_chance.
// - Far:
//   - Opponent at flags40 0x01: 40 on a skill roll, else 24.
//   - A CPU with flags_ef 0x01 and trait +38 2 / 3: 40 in situation 8, else 8 on a skill roll, else the list
//     0x8014D4F4.
//   - Otherwise on a skill roll: opponent in state 7 ai_decide_opponent_focused; else by situation:
//     - 8 / 9 / 13: 42 with flags_ee 0x02, else 40 and on to the last step.
//     - 11 / 26 ai_decide_far, 12 ai_decide_far_b, 15 ai_decide_close_b.
//     - Others: attrs +0x30 bit 0x04 and a 45% roll mode 4.
//   - The last step: trait +37's chance and a 30% roll mode 8, else the list 0x8014D4F4.
void ai_decide_floor() {
    if ((s8)ai_tag_reach_check() != 0 && (s8)ai_tag_reach() != 0)
        return;
    if ((g_match_type & match_type::TripleThreat) && (s8)ai_tag_extra() != 0)
        return;
    if (g_ai_self->state == state::CarryAttacker) {
        AiBlock *block = g_ai_cur_block;
        f32 corner_dist = ((f32 *)((u8 *)block + 0x50))[block->quad_self];  // +0x50: the corners' distances
        if (!((f64)corner_dist > 130.0))
            return;
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)block->quad_self);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; dir8_to reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)g_ai_cur_block->quad_self);
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        s32 dir = dir8_to(&self_point, &corner);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        return;
    }
    if ((s8)ai_decide_floor_timeout() != 0)
        return;
    if ((s8)ai_tag_partner_check() != 0)
        return;
    if ((s8)ai_tag_help_check() != 0)
        return;
    if ((g_ai_opp->flags_ef & flags_ef::HoldingWeapon) && g_ai_cur_block->sit_opp == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 offset[4];  // dx, xz distance, dz, angle (an s32 in the fourth word)
        vec_xz_offset(&opp_point, &self_point, offset);  // the return value is dropped
        s32 angle;
        std::memcpy(&angle, &offset[3], 4);
        if (abs_i(angle_diff(angle, g_ai_opp->facing)) < 170) {
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_set_mode(ai_mode::ReplyToRunner);
            else
                ai_pick_mode_weighted(0x8014D508);
            return;
        }
    }
    if ((g_ai_opp->flags_ee & flags_ee::FinisherMode) && (s8)ai_decide_change_area() != 0)
        return;
    if ((s8)ai_decide_floor_b() != 0)
        return;
    AiBlock *block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        // Near.
        if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2) {  // trait +38 2 / 3
            if (g_ai_opp->flags40 & flags40::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            if ((s8)chance_check(block->skill) != 0) {
                AiBlock *cur_block = g_ai_cur_block;
                if (cur_block->sit_opp == 8) {
                    if (cur_block->body_dist < cur_block->dist)
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                    else
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                    return;
                }
                if ((s8)chance_check(700) != 0)
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_set_mode(ai_mode::WalkTowardOpponent);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FF00 (situation - 6)
        case 8:
            ai_decide_special();
            return;
        case 9: case 13: case 26:
            ai_decide_vs_lying();
            return;
        case 6: case 10: {
            AiBlock *cur_block = g_ai_cur_block;
            s16 chance = cur_block->skill;
            if (cur_block->sit_opp == 10) {
                f64 factor = (g_ai_opp->flags78 & flags78::Strong) ? 1.2 : 0.8;
                chance = (s16)(s32)((f64)(s16)cur_block->skill * factor);
            }
            if ((s8)chance_check(chance) != 0) {
                if (g_ai_cur_block->sit_opp == 10)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_pick_mode_weighted(0x8014D4D0);
            else
                ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        }
        case 11:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if (g_ai_opp->flags40 & flags40::Busy)
                ai_set_mode(ai_mode::WaitAndWatch);
            else
                ai_decide_engage_chance();
            return;
        }
    }
    // Far.
    if (g_ai_opp->flags40 & flags40::Busy) {
        if ((s8)chance_check(block->skill) != 0)
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2) {  // trait +38 2 / 3
        if (block->sit_opp == 8) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((s8)chance_check(block->skill) != 0)
            ai_set_mode(ai_mode::EvadeAndCounter);
        else
            ai_pick_mode_weighted(0x8014D4F4);
        return;
    }
    if ((s8)chance_check(g_ai_cur_block->skill) != 0) {
        if (g_ai_opp->state == state::RunningShoulderBlock) {
            ai_decide_opponent_focused();
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FF68 (situation - 8)
        case 8: case 9: case 13:
            if (g_ai_self->flags_ee & flags_ee::Special) {
                ai_set_mode(ai_mode::ApronWaitAndTaunt);
                return;
            }
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            goto last_step;  // the original goes on after setting 40
        case 11: case 26:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if ((mem_u32(g_ai_self->attrs + 0x30) & 0x4) && (s8)chance_check(450) != 0) {  // attrs +0x30 bit 0x04
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            break;
        }
    }
last_step:
    // 0x8016F0B2: trait +37 (s8); 0x8014D51C: its chance table (s16).
    if ((s8)chance_check(mem_s16(0x8014D51C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) != 0 &&
        (s8)chance_check(300) != 0) {
        ai_set_mode(ai_mode::EvadeAndCounter);
        return;
    }
    ai_pick_mode_weighted(0x8014D4F4);
}

// N64 0x80100048: the CPU's decider for AI where-class 0x4000 (from ai_choose_mode).
// - +0x88 bit 0x20 on the CPU: mode 118.
// - On a skill roll, within 160 and a height difference under 180: opponent in state 83 and trait +36's chance
//   (0x8014D584): mode 4; within 130: opponent in state 176 and trait +35's chance (0x8014D57C): mode 4; the
//   opponent's situation not 8 / 9 / 11-14 and not at flags40 0x05: trait +37's chance (0x8014D570) x trait
//   +34's rate (0x8014D594, f32): mode 121.
// - Then (also from a height difference of 180+ within 160): within 130 with the opponent in state 171, its
//   own spirit under 10 and a skill roll: holds 0x8000 (A).
// - Then (also when the skill roll fails or 160+ away): a height difference over 200: spirit under 25 and trait
//   +39's chance (0x8014D58C) mode 41; the opponent in situation 8 / 9 / 13 and that chance: 41; else 113.
//   A height difference of 200 or less: 113.
void ai_decide_cage_wall_vs_ring() {
    if (g_ai_self->dpad_held & 0x20) {  // No Mercy's dpad_held
        ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant3);
        return;
    }
    AiBlock *block;
    if ((s8)chance_check(g_ai_cur_block->skill) == 0)
        goto high;
    block = g_ai_cur_block;
    if (!((f64)block->dist_p < 160.0))
        goto high;
    if ((f64)block->height_diff < 180.0) {
        // 0x8016F169: trait +36 (s8); 0x8014D584: its chance table (s16).
        if (g_ai_opp->state == state::GrappleAttempt &&
            (s8)chance_check(mem_s16(0x8014D584 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36))) != 0) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        if ((f64)g_ai_cur_block->dist_p < 130.0) {
            // 0x8016ED28: trait +35 (s8); 0x8014D57C: its chance table (s16).
            if (g_ai_opp->state == state::StrikeAtOpponentOnCageWall &&
                (s8)chance_check(mem_s16(0x8014D57C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) != 0) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            s16 situation = g_ai_cur_block->sit_opp;
            bool skip = (situation >= 8 && situation < 10) || (situation >= 11 && situation < 15);
            if (!skip && !(g_ai_opp->flags40 & (flags40::Busy | flags40::Aerial))) {
                // trait +37's chance (0x8014D570, s16) x trait +34's rate (0x801671D8 indexes 0x8014D594, f32).
                s16 base = mem_s16(0x8014D570 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
                f32 rate = mem_f32(0x8014D594 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
                s32 chance = (s32)((f32)base * rate);
                if ((s8)chance_check((s16)chance) != 0) {
                    ai_set_mode(ai_mode::StrikeFromCageWall);
                    return;
                }
            }
        }
    }
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 130.0 && g_ai_opp->state == state::CageClimbStart && block->spirit < 10 &&
        (s8)chance_check(block->skill) != 0) {
        g_ai_cur_block->held = btn::A;
        return;
    }
high:
    block = g_ai_cur_block;
    if (!(200.0 < (f64)block->height_diff)) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    // A_AI_TRAIT_39 (s8) indexes 0x8014D58C (s16).
    if (block->spirit < 25 && (s8)chance_check(mem_s16(0x8014D58C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0) {
        ai_set_mode(ai_mode::ApronWait);
        return;
    }
    s16 situation = g_ai_cur_block->sit_opp;
    if (situation < 8) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    if (!(situation < 10) && situation != 13) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    if ((s8)chance_check(mem_s16(0x8014D58C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0)
        ai_set_mode(ai_mode::ApronWait);
    else
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
}

// N64 0x80100364: the CPU's decider for AI where-class 0x8000 (from ai_choose_mode), by the two wrestlers' ring
// zones (+0x68).
// - A failed skill roll: the fallback (118 with +0x88 bit 0x20, else 113).
// - Within 130 with the opponent in state 178 and trait +35's chance (0x8014D5B4): mode 4.
// - The chance: trait +37's (0x8014D5A8) x trait +34's rate (0x8014D5C4, f32); +300 against state 181, and
//   against state 172 +300 when its own spirit is 51+ or -150 when under 20.
// - Same zone: that chance, else the fallback. Within 250: within 140 and a height difference under 180 mode
//   121; spirit 20-80 the fallback; a height difference of 180 or less 115; else 113 when below the opponent
//   (point_120.y), 114 when not. 250+: not against state 181, spirit under 25 and trait +39's chance
//   (0x8014D5BC): 41, else the fallback.
// - Opposite zone (zone ^ 2): against state 181 the fallback; spirit under 20 without +0x88 0x20: 119 with
//   +0x88 0x10, else 114; spirit under 25 and trait +39's chance: 41; else the fallback.
// - Other zones: within 140 and a height difference under 180: the chance 121, else the fallback. Against
//   state 181 the fallback. Within 350: spirit 35+ the fallback, a height difference of 180 or less 115, else
//   113 / 114 by height. 350+: as the opposite zone.
void ai_decide_both_cage_wall() {
    s16 mode;
    if ((s8)chance_check(g_ai_cur_block->skill) == 0)
        goto fallback;
    // 0x8016ED28: trait +35 (s8); 0x8014D5B4: its chance table (s16).
    if ((f64)g_ai_cur_block->dist_p < 130.0 && g_ai_opp->state == state::CageWallStrike &&
        (s8)chance_check(mem_s16(0x8014D5B4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) != 0) {
        mode = ai_mode::ShortBlockHold;
        goto set;
    }
    {
        // trait +37's chance (0x8016F0B2 indexes 0x8014D5A8, s16) x trait +34's rate (0x801671D8 indexes
        // 0x8014D5C4, f32).
        s16 base = mem_s16(0x8014D5A8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
        f32 rate = mem_f32(0x8014D5C4 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
        s32 scaled = (s32)((f32)base * rate);
        s32 chance = scaled;
        s16 opp_state = g_ai_opp->state;
        if (opp_state == state::CageHang) {
            s16 spirit = g_ai_cur_block->spirit;
            if (spirit >= 51)
                chance = scaled + 300;
            if (spirit < 20)
                chance = chance - 150;
        } else if (opp_state == state::CageTopClimbOver) {
            chance = scaled + 300;
        }
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s16 zone = self->ring_zone;
        if (zone == o->ring_zone) {
            // Same zone.
            if ((s8)chance_check((s16)chance) == 0)
                goto fallback;
            AiBlock *block = g_ai_cur_block;
            f64 dist = (f64)block->dist_p;
            if (dist < 250.0) {
                if (dist < 140.0 && (f64)block->height_diff < 180.0) {
                    mode = ai_mode::StrikeFromCageWall;
                    goto set;
                }
                block = g_ai_cur_block;
                if ((u32)((u32)(u16)block->spirit - 20) < 61)  // spirit 20-80
                    goto fallback;
                if (!(180.0 < (f64)block->height_diff)) {
                    mode = ai_mode::WalkInDirectionVariant3;
                    goto set;
                }
                mode = g_ai_self->point_120.y < g_ai_opp->point_120.y ? ai_mode::WalkInDirectionVariant1
                                                                      : ai_mode::WalkInDirectionVariant2;
                goto set;
            }
            if (g_ai_opp->state == state::CageTopClimbOver)
                goto fallback;
            if (!(block->spirit < 25))
                goto fallback;
            // A_AI_TRAIT_39 (s8) indexes 0x8014D5BC (s16).
            if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) == 0)
                goto fallback;
            mode = ai_mode::ApronWait;
            goto set;
        }
        if ((s16)(zone ^ 2) == o->ring_zone) {
            // The opposite zone.
            if (o->state == state::CageTopClimbOver)
                goto fallback;
            if (g_ai_cur_block->spirit < 20) {
                u32 dpad = self->dpad_held;
                if (!(dpad & 0x20)) {
                    mode = (dpad & 0x10) ? ai_mode::CUpWithDpadDown : ai_mode::WalkInDirectionVariant2;
                    goto set;
                }
            }
            if (!(g_ai_cur_block->spirit < 25))
                goto fallback;
            if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) == 0)
                goto fallback;
            mode = ai_mode::ApronWait;
            goto set;
        }
        // Other zones.
        AiBlock *block = g_ai_cur_block;
        if ((f64)block->dist_p < 140.0 && (f64)block->height_diff < 180.0) {
            if ((s8)chance_check((s16)chance) == 0)
                goto fallback;
            mode = ai_mode::StrikeFromCageWall;
            goto set;
        }
        if (g_ai_opp->state == state::CageTopClimbOver)
            goto fallback;
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 350.0) {
            if (!(block->spirit < 35))
                goto fallback;
            if (!(180.0 < (f64)block->height_diff)) {
                mode = ai_mode::WalkInDirectionVariant3;
                goto set;
            }
            mode = g_ai_self->point_120.y < g_ai_opp->point_120.y ? ai_mode::WalkInDirectionVariant1
                                                                  : ai_mode::WalkInDirectionVariant2;
            goto set;
        }
        if (block->spirit < 20) {
            u32 dpad = g_ai_self->dpad_held;
            if (!(dpad & 0x20)) {
                mode = (dpad & 0x10) ? ai_mode::CUpWithDpadDown : ai_mode::WalkInDirectionVariant2;
                goto set;
            }
        }
        if (!(g_ai_cur_block->spirit < 25))
            goto fallback;
        if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0) {
            mode = ai_mode::ApronWait;
            goto set;
        }
    }
fallback:
    mode = (g_ai_self->dpad_held & 0x20) ? ai_mode::WalkToEdgeAndClimbOutVariant3
                                             : ai_mode::WalkInDirectionVariant1;
set:
    ai_set_mode(mode);
}

// N64 0x80100848: whether the CPU should leave the tag decision to ai_tag_reach (1) or not (0).
// - Match type 0x200: 1 under rule 0x40 or when the CPU lacks flags_e9 0x08.
// - Not match type 0x100: 0.
// - A following wrestler (flags_e9 0x01): 1 when another present (+0x02 not -1) line-up wrestler (flags_e9 0x02)
//   is marked flags_f1 0x02.
// - A line-up wrestler (flags_e9 0x02): 1 when itself marked flags_f1 0x02, or another is (as above); else 0.
s8 ai_tag_reach_check() {
    if (g_match_type & match_type::Tag) {
        if (g_match_rules & match_rules::NoTag)
            return 1;
        if (!(g_ai_self->flags_e9 & flags_e9::Legal))
            return 1;
    }
    if (!(g_match_type & match_type::Singles))
        return 0;
    Wrestler *self = g_ai_self;
    if (self->flags_e9 & flags_e9::RingsideAlly) {
        s8 own_slot = self->slot;
        for (s8 i = 0; i < 4; i++) {
            if (i == own_slot)
                continue;
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)
                continue;
            if (!(other->flags_e9 & flags_e9::RunIn))
                continue;
            if (other->flags_f1 & flags_f1::FreshRunIn)
                return 1;
        }
        self = g_ai_self;
    }
    if (!(self->flags_e9 & flags_e9::RunIn))
        return 0;
    if (self->flags_f1 & flags_f1::FreshRunIn)
        return 1;
    s8 own_slot = self->slot;
    for (s8 i = 0; i < 4; i++) {
        if (i == own_slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)
            continue;
        if (!(other->flags_e9 & flags_e9::RunIn))
            continue;
        if (other->flags_f1 & flags_f1::FreshRunIn)
            return 1;
    }
    return 0;
}

// N64 0x80100E54: whether the CPU's partner (A_AI_PARTNER) is busy.
// - State 69: 1.
// - State 73 at step 5, or states 88 / 104 / 106: 1 when its current move's record (0x8009FDDC + 0x4480 x slot
//   + 32 x move_num) has bits 0x600.
// - Else 0.
s8 ai_partner_busy() {
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_partner_busy: A_AI_PARTNER is not a wrestler record");
    Wrestler *partner = &g_wrestlers[partner_index];
    switch (partner->state) {  // jump table 0x80150060 (state - 69)
    case state::CoverFromStanding:
        return 1;
    case state::GroundGrappleAttacker:
        if (partner->state_step != 5)
            return 0;
        break;
    case state::MoveAttacker: case state::ChainMoveAttacker: case state::CarryMoveAttacker:
        break;
    default:
        return 0;
    }
    // The partner's move record: 0x8009FDDC + 17536 x slot + 32 x move_num (flags word).
    u32 flags = mem_u32(A_MOVESET_FLAGS + 17536u * (u32)(s32)partner->slot + 32u * (u32)(s32)partner->move_num);
    if (flags & 0x600)
        return 1;
    return 0;
}

// N64 0x80102838: the near decider's follow-up against an opponent in situation 10 (from ai_decide_floor).
// - The chance: trait +36's (0x8014D6EC, s16) x trait +37's rate (0x8014D6D8, f32).
// - Over 200 away: the list 0x8014D628 on that chance, else 0x8014D604. Over 160: 0x8014D674, else 0x8014D648.
// - Closer, only against state 83: (skill + spirit) x 2.2 (block +0x12 zero) or x 1.2, x the rate, x trait
//   +36's table entry (as u16): the list 0x8014D6C4 on that chance, else 0x8014D6A4.
void ai_decide_close() {
    // 0x8016F169: trait +36 (s8); 0x8016F0B2: trait +37 (s8).
    s16 base = mem_s16(0x8014D6EC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36));
    f32 rate = mem_f32(0x8014D6D8 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    AiBlock *block = g_ai_cur_block;
    f32 product = (f32)base * rate;
    f64 dist = (f64)block->dist_p;
    s32 chance = (s32)product;
    if (200.0 < dist) {
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D628);
        else
            ai_pick_mode_weighted(0x8014D604);
        return;
    }
    if (160.0 < dist) {
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D674);
        else
            ai_pick_mode_weighted(0x8014D648);
        return;
    }
    if (g_ai_opp->state != state::GrappleAttempt)
        return;
    s16 sum = (s16)((u16)block->skill + (u16)block->spirit);
    f64 factor = (*(s16 *)((u8 *)block + 0x12) == 0) ? 2.2 : 1.2;  // +0x12: ? (s16; unnamed)
    f64 scaled = (f64)sum * factor;
    scaled = scaled * (f64)rate;
    s32 truncated = (s32)scaled;
    u16 entry = mem_u16(0x8014D6EC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36));
    s32 close_chance = (s32)((u32)truncated * (u32)entry);  // mult, low word
    if ((s8)chance_check((s16)close_chance) != 0)
        ai_pick_mode_weighted(0x8014D6C4);
    else
        ai_pick_mode_weighted(0x8014D6A4);
}

// N64 0x801029DC: the follow-up against an opponent in situation 6 (or in state 7) (from ai_decide_floor).
// - Opponent in state 7: trait +35's chance (0x8014D748) x 1.3, x 1.15 when its perceived health is 100+:
//   mode 39, else 38.
// - Over 200 away: trait +35's chance (0x8014D748 with attrs +0x30 bit 0x04, else 0x8014D750) x trait +37's
//   rate (0x8014D734, f32): the list 0x8014D714, else 0x8014D6F4.
// - Closer: own health more than 100 over the opponent's and a 60% roll: wait (24). Else (skill + spirit) x
//   2.2 (block +0x12 zero) or x 1.2, x the rate, x 1.2 against states 35 / 38, x 1.35 against 39; when that
//   passes, trait +35's chance (0x8014D748 with attrs bit 0x04 or the opponent's flags_ef 0x01, else
//   0x8014D750): 39, else 38.
void ai_decide_opponent_focused() {
    s16 mode;
    if (g_ai_opp->state == state::RunningShoulderBlock) {
        // 0x8016ED28: trait +35 (s8); 0x8014D748: its chance table (s16).
        s16 base;
        f64 factor;
        if (!(g_ai_cur_block->opp_health < 100)) {
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
            factor = 1.15;
        } else {
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
            factor = 1.3;
        }
        s32 chance = (s32)((f64)base * factor);
        mode = (s8)chance_check((s16)chance) != 0 ? ai_mode::BlockDive : ai_mode::HoldBlock;
        ai_set_mode(mode);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        s16 base;
        if (mem_u32(g_ai_self->attrs + 0x30) & 0x4)  // attrs +0x30 bit 0x04
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
        else
            base = mem_s16(0x8014D750 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
        f32 rate = mem_f32(0x8014D734 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // trait +37's rate
        s32 chance = (s32)((f32)base * rate);
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D714);
        else
            ai_pick_mode_weighted(0x8014D6F4);
        return;
    }
    if (block->health - block->opp_health >= 101 && (s8)chance_check(600) != 0) {
        ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    block = g_ai_cur_block;
    s16 sum = (s16)((u16)block->skill + (u16)block->spirit);
    f64 factor = (*(s16 *)((u8 *)block + 0x12) == 0) ? 2.2 : 1.2;  // +0x12: ? (s16; unnamed)
    f64 scaled = (f64)sum * factor;
    scaled = scaled * (f64)mem_f32(0x8014D734 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // trait +37's rate
    s32 chance = (s32)scaled;
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::WeaponSwingLight)
        chance = (s32)((f64)(s16)chance * 1.2);
    else if (opp_state == state::StrongStrike)
        chance = (s32)((f64)(s16)chance * 1.2);
    else if (opp_state == state::WeaponSwingHard)
        chance = (s32)((f64)(s16)chance * 1.35);
    if ((s8)chance_check((s16)chance) == 0)
        return;
    u16 entry;
    if ((mem_u32(g_ai_self->attrs + 0x30) & 0x4) || (g_ai_opp->flags_ef & flags_ef::HoldingWeapon))
        entry = mem_u16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
    else
        entry = mem_u16(0x8014D750 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
    mode = (s8)chance_check((s16)entry) != 0 ? ai_mode::BlockDive : ai_mode::HoldBlock;
    ai_set_mode(mode);
}

// N64 0x80102D78: the follow-up against an opponent in situation 11 / 26 (from ai_decide_floor).
// - Over 170 away: mode 8 on a skill roll, else 40.
// - Under 160: trait +34's chance (0x8014D770) x 10: the list 0x8014D758, else 0x8014D764.
// - 160-170: 40.
void ai_decide_far() {
    AiBlock *block = g_ai_cur_block;
    f64 dist = (f64)block->dist_p;
    if (170.0 < dist) {
        ai_set_mode((s8)chance_check(block->skill) != 0 ? ai_mode::EvadeAndCounter : ai_mode::WalkToDownedOpponent);
        return;
    }
    // 0x801671D8: trait +34 (s8); 0x8014D770: its table (read as u16, then s16).
    s16 entry = (s16)mem_u16(0x8014D770 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (!(dist < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((s8)chance_check((s16)(entry * 10)) != 0)
        ai_pick_mode_weighted(0x8014D758);
    else
        ai_pick_mode_weighted(0x8014D764);
}

// N64 0x80102E54: the follow-up against an opponent in situation 12 (from ai_decide_floor).
// - A failed skill roll: mode 40.
// - Over 170 away: mode 8 on another skill roll, else 40. Over 160: 40.
// - Closer: trait +34's chance (0x8014D794) x 10: the list 0x8014D77C, else 0x8014D788.
void ai_decide_far_b() {
    if ((s8)chance_check(g_ai_cur_block->skill) == 0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    f64 dist = (f64)block->dist_p;
    if (170.0 < dist) {
        ai_set_mode((s8)chance_check(block->skill) != 0 ? ai_mode::EvadeAndCounter : ai_mode::WalkToDownedOpponent);
        return;
    }
    if (160.0 < dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    // 0x801671D8: trait +34 (s8); 0x8014D794: its table (s16).
    s16 entry = mem_s16(0x8014D794 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if ((s8)chance_check((s16)(entry * 10)) != 0)
        ai_pick_mode_weighted(0x8014D77C);
    else
        ai_pick_mode_weighted(0x8014D788);
}

// N64 0x80102F50: the follow-up against an opponent in situation 15 (from ai_decide_floor). Only on a skill roll:
// - Over 160 away: the list 0x8014D7A0 (attrs +0x30 bit 0x04) or 0x8014D7AC.
// - Closer: mode 37 (that bit) or the list 0x8014D7C0.
void ai_decide_close_b() {
    AiBlock *block = g_ai_cur_block;
    if (160.0 < (f64)block->dist_p) {
        if ((s8)chance_check(block->skill) == 0)
            return;
        if (mem_u32(g_ai_self->attrs + 0x30) & 0x4)
            ai_pick_mode_weighted(0x8014D7A0);
        else
            ai_pick_mode_weighted(0x8014D7AC);
        return;
    }
    if ((s8)chance_check(block->skill) == 0)
        return;
    if (mem_u32(g_ai_self->attrs + 0x30) & 0x4)
        ai_set_mode(ai_mode::BackAway);
    else
        ai_pick_mode_weighted(0x8014D7C0);
}

// N64 0x8010301C: an AI decider (called from ai_decide_in_ring, the ring-vs-ring where-classes): picks the next
// mode from the opponent's situation, the block's +0x66 plan bits, the perceived distance and the opponent's
// perceived health / down time.
// - Opponent situation 14 and own flags_ee 0x02: mode 42.
// - The per-slot byte 0x8016EEE8 set: with plan bit 0x1000 (unless the opponent has frame_flags 0x08, or plan
//   bit 0x08 without own flags_ee 0x04): 0x400 mode 43; 0x100 by distance: beyond 170 mode 32, beyond 160
//   mode 40, else mode 88 when the opponent's flags8a 0x01 differs from plan bit 0x10, else 2 (plan 0x2000)
//   or 1. Without 0x1000 (plan bit 0x08 needing own flags_ee 0x04): beyond 170 mode 32, beyond 160 mode 40,
//   else mode 86.
// - Own flags_ef 0x01 with trait 38 == 3: beyond 170 a skill roll picks list 0x8014D7EC, else mode 31;
//   closer than 160 list 0x8014D7D4; else mode 31.
// - Opponent situation 25: the trait-37 chance (0x8014D81C) for mode 31, else list 0x8014D7EC.
// - Own flags_ee 0x04 and no opponent frame_flags 0x08: beyond 170 mode 32, beyond 160 mode 40; else
//   (attrs +0x38 without 0x600 and a 30% roll) mode 86, else list 0x8014D7D4 with attrs +0x30 0x04, else
//   mode 2.
// - Opponent down 91+ and its health under 40: the trait-39 chance (0x8014D834) for mode 41.
// - Beyond 160: a skill roll picks list 0x8014D7EC, else 0x8014D7F8.
// - Opponent frame_flags 0x08: down longer than the trait-37 threshold (0x8014D810) mode 7, else list
//   0x8014D7D4.
// - Else a chance (1000 with attrs +0x30 0x04, else 0x8014D828 by trait 34): down longer than the threshold:
//   mode 7 on the roll, else 2; otherwise list 0x8014D7D4 on the roll, else 0x8014D7E0.
void ai_decide_in_ring_main() {
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 14 && (g_ai_self->flags_ee & flags_ee::Special)) {
        ai_set_mode(ai_mode::ApronWaitAndTaunt);
        return;
    }
    Wrestler *self = g_ai_self;
    if (mem_s8(A_AI_FINISH_PLAN + self->slot) != 0) {  // a per-slot byte (u8 x 4), indexed by the slot
        block = g_ai_cur_block;
        u16 plan = block->target_bits;
        if (plan & target_bits::InCorner) {
            Wrestler *o = g_ai_opp;
            if (!(o->frame_flags & frame_flags::HeldUpsideDown) &&
                (!(plan & target_bits::NeedsFinisherMode) || (self->flags_ee & flags_ee::FinisherMode))) {
                if (plan & 0x400) {
                    ai_set_mode(ai_mode::RunThenMove);
                    return;
                }
                if (plan & target_bits::Grapple) {
                    f64 dist = (f64)block->dist_p;
                    if (170.0 < dist) {
                        ai_set_mode(ai_mode::Run);
                        return;
                    }
                    if (160.0 < dist) {
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                        return;
                    }
                    s32 opp_face_down = o->flags8a & flags8a::FaceDown;
                    if ((plan & target_bits::FromBehind) ? opp_face_down == 0 : opp_face_down != 0) {
                        ai_set_mode(ai_mode::CornerSetUp);
                        return;
                    }
                    if (plan & target_bits::StrongGrapple)
                        ai_set_mode(ai_mode::GrappleApproach);
                    else
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            }
        } else if (!(plan & target_bits::NeedsFinisherMode) || (self->flags_ee & flags_ee::FinisherMode)) {
            f64 dist = (f64)block->dist_p;
            if (170.0 < dist) {
                ai_set_mode(ai_mode::Run);
                return;
            }
            if (160.0 < dist)
                ai_set_mode(ai_mode::WalkToDownedOpponent);
            else
                ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
    }
    // L801031D8
    if ((g_ai_self->flags_ef & flags_ef::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
        block = g_ai_cur_block;
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            if ((u8)chance_check(block->skill))
                ai_pick_mode_weighted(0x8014D7EC);
            else
                ai_set_mode(ai_mode::HeadForOpponent);
            return;
        }
        if (dist < 160.0)
            ai_pick_mode_weighted(0x8014D7D4);
        else
            ai_set_mode(ai_mode::HeadForOpponent);
        return;
    }
    block = g_ai_cur_block;
    if (block->sit_opp == 25) {
        // 0x8016F0B2: trait +37 (s8); 0x8014D81C: s16 per-mille by it
        if ((u8)chance_check(mem_s16(0x8014D81C + 2 * (s32)mem_s8(A_AI_TRAIT_37))))
            ai_set_mode(ai_mode::HeadForOpponent);
        else
            ai_pick_mode_weighted(0x8014D7EC);
        return;
    }
    self = g_ai_self;
    if ((self->flags_ee & flags_ee::FinisherMode) && !(g_ai_opp->frame_flags & frame_flags::HeldUpsideDown)) {
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            ai_set_mode(ai_mode::Run);
            return;
        }
        if (160.0 < dist) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if (!(mem_u32(self->attrs + 56) & 0x600) && (u8)chance_check(300)) {
            ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
        if (mem_u32(g_ai_self->attrs + 48) & 0x04)
            ai_pick_mode_weighted(0x8014D7D4);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    block = g_ai_cur_block;
    if (!(block->opp_down < 91) && block->opp_health < 40) {
        // A_AI_TRAIT_39 (s8); 0x8014D834: s16 per-mille by it
        if ((u8)chance_check(mem_s16(0x8014D834 + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::ApronWait);
            return;
        }
        block = g_ai_cur_block;
    }
    if (160.0 < (f64)block->dist_p) {
        if ((u8)chance_check(block->skill))
            ai_pick_mode_weighted(0x8014D7EC);
        else
            ai_pick_mode_weighted(0x8014D7F8);
        return;
    }
    if (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) {
        // 0x8014D810: s16 down-time threshold by trait +37 (0x8016F0B2)
        if (mem_s16(0x8014D810 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < block->opp_down)
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_pick_mode_weighted(0x8014D7D4);
        return;
    }
    s32 chance = 1000;
    if (!(mem_u32(g_ai_self->attrs + 48) & 0x04))
        chance = mem_u16(0x8014D828 + 2 * (s32)mem_s8(A_AI_TRAIT_34));  // u16 by trait +34 (0x801671D8)
    block = g_ai_cur_block;
    if (mem_s16(0x8014D810 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < block->opp_down) {
        if ((u8)chance_check((s16)chance))
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if ((u8)chance_check((s16)chance))
        ai_pick_mode_weighted(0x8014D7D4);
    else
        ai_pick_mode_weighted(0x8014D7E0);
}

// N64 0x80103568: the AI's decision against an opponent on the ropes (situation 30). Mode 58 when:
// - the opponent is at the ropes (flags40 0x08) and the CPU's attrs +0x34 has 0x100000, or
// - the opponent has flags40 0x20, the CPU's attrs +0x34 has 0x200000 and it is not a match with match type
//   0x400 and rules 0x404.
// Returns 1 when it set the mode, else 0.
s8 ai_decide_ropes() {
    if ((g_ai_opp->flags40 & flags40::InRing) && (mem_u32(g_ai_self->attrs + 52) & 0x100000)) {
        ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
        return 1;
    }
    if (!(g_ai_opp->flags40 & flags40::OnFloor))
        return 0;
    if ((g_match_type & match_type::Elimination) && (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)))
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 52) & 0x200000))
        return 0;
    ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
    return 1;
}

// N64 0x80103B50: an AI decider for a far opponent (called from ai_decide_floor). After a skill roll, with the
// opponent in another zone and beyond 200 (or in the same zone and beyond 250) it tries in turn:
// - Only without own flags_ef 0x01: mode 95 on a chance (0x8014D874 by trait 38, scaled by the f32 at
//   0x8014D8A0 by attrs +0x06), then mode 30 on the trait-39 chance (0x8014D88C).
// - Mode 25 on the trait-38 chance (0x8014D880).
// - Mode 32 on the trait-38 chance (0x8014D894).
// - Else list 0x8014D860.
// In the same zone the first three chances are halved. Returns 1 when it set a mode, else 0.
s32 ai_decide_floor_b() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if (block->zone_self != block->zone_opp) {
        if (!(200.0 < (f64)block->dist_p))
            return 0;
        Wrestler *self = g_ai_self;
        if (!(self->flags_ef & flags_ef::HoldingWeapon)) {
            s8 size = mem_s8(self->attrs + 6);
            // 0x8014D874: s16 by trait 38; 0x8014D8A0: f32 factor by attrs +0x06 (s8)
            f32 scaled = (f32)mem_s16(0x8014D874 + 2 * (s32)mem_s8(A_AI_TRAIT_38)) * mem_f32(0x8014D8A0 + 4 * (s32)size);
            if ((u8)chance_check((s16)(s32)scaled)) {
                ai_set_mode(ai_mode::WalkToArea);
                return 1;
            }
            if (!(g_ai_self->flags_ef & flags_ef::HoldingWeapon)) {
                if ((u8)chance_check(mem_s16(0x8014D88C + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
                    ai_set_mode(ai_mode::TauntUnlessMeterMode);
                    return 1;
                }
            }
        }
        if ((u8)chance_check(mem_s16(0x8014D880 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
        if ((u8)chance_check(mem_s16(0x8014D894 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::Run);
            return 1;
        }
        ai_pick_mode_weighted(0x8014D860);
        return 1;
    }
    if (!(250.0 < (f64)block->dist_p))
        return 0;
    Wrestler *self = g_ai_self;
    if (!(self->flags_ef & flags_ef::HoldingWeapon)) {
        s8 size = mem_s8(self->attrs + 6);
        f32 scaled = (f32)mem_s16(0x8014D874 + 2 * (s32)mem_s8(A_AI_TRAIT_38)) * mem_f32(0x8014D8A0 + 4 * (s32)size);
        s16 chance = (s16)(s32)scaled;
        if ((u8)chance_check(chance / 2)) {
            ai_set_mode(ai_mode::WalkToArea);
            return 1;
        }
        if (!(g_ai_self->flags_ef & flags_ef::HoldingWeapon)) {
            s16 taunt_chance = (s16)mem_u16(0x8014D88C + 2 * (s32)mem_s8(A_AI_TRAIT_39));
            if ((u8)chance_check(taunt_chance / 2)) {
                ai_set_mode(ai_mode::TauntUnlessMeterMode);
                return 1;
            }
        }
    }
    s16 ring_chance = (s16)mem_u16(0x8014D880 + 2 * (s32)mem_s8(A_AI_TRAIT_38));
    if ((u8)chance_check(ring_chance / 2)) {
        ai_set_mode(ai_mode::HeadForRing);
        return 1;
    }
    if ((u8)chance_check(mem_s16(0x8014D894 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {  // not halved
        ai_set_mode(ai_mode::Run);
        return 1;
    }
    ai_pick_mode_weighted(0x8014D860);
    return 1;
}

// N64 0x80103E5C: whether a ring side is in walking reach.
// - The side facing the opponent (dir8_to from the CPU's point to the opponent's, halved, xor 2) and its
//   distance (ai_side_distance).
// - 1 when the distance is beyond 7 walking steps + 60 and under 250; then, given a record (s16 side at +0,
//   s8 frames at +2), fills it with the side and (distance - 60) / walk speed.
// - Else 0.
s32 ai_side_target(u32 out_addr) {
    f32 speed = walk_speed(g_ai_self, nullptr, 2);
    f32 reach = (f32)((f64)(speed * 7.0f) + 60.0);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s16 angle = (s16)dir8_to(&self_point, &opp_point);
    s8 side = (s8)((angle / 2) ^ 2);
    f32 dist = ai_side_distance(side, A_AI_SELF_POINT);
    if (!(reach < dist))
        return 0;
    if (!((f64)dist < 250.0))
        return 0;
    if (out_addr == 0)
        return 1;
    f64 frames = ((f64)dist - 60.0) / (f64)speed;
    mem_w16(out_addr, (u16)(s16)side);
    mem_w8(out_addr + 2, (u8)(s32)frames);
    return 1;
}

// N64 0x801059F0: whether a third wrestler is busy with the CPU's opponent: 1 when a record other than the
// CPU and its opponent (with +0x02 not -1) has the same opponent as the CPU and is in state 10, 108-109,
// 124-130 or 132-134; else 0.
s32 ai_third_party_active() {
    Wrestler *self = g_ai_self;
    Wrestler *o = g_ai_opp;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // +0x02: -1 for a record not in the match
            continue;
        if (self->slot == other->slot)
            continue;
        if (o->slot == other->slot)
            continue;
        if (self->opponent != other->opponent)
            continue;
        s16 other_state = other->state;
        if (other_state >= state::RunningFlyingMove) {
            if (other_state < state::TurnbuckleDiveMove279 && other_state >= state::TurnbuckleDiveMoves256And257)
                return 1;
            continue;
        }
        if (other_state >= state::RunningMoveOffTheSide)
            return 1;
        if (other_state == state::TurnbucklePerch)
            return 1;
        if (other_state < state::TurnbucklePerch || other_state >= state::HitWhileDown)
            continue;
        if (other_state >= state::BareHandedGroundAttack)
            return 1;
    }
    return 0;
}

// N64 0x80105C0C: a ground-move plan check: both in the ring (where 0x10), the opponent's situation 8, down
// for 21+ and the CPU's attrs +0x34 with 0x2000: mode 83 and 1; else 0.
s32 ai_try_ground_move_269() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 21)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 52) & 0x2000))
        return 0;
    ai_set_mode(ai_mode::WalkToOpponentAndGrappleAcrossRopes);
    return 1;
}

// N64 0x80105C84: as ai_try_ground_move_269 with down 46+, attrs +0x34 0x4000 and mode 84.
s32 ai_try_ground_move_270() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 46)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 52) & 0x4000))
        return 0;
    ai_set_mode(ai_mode::GoToCorner);
    return 1;
}

// N64 0x80105CFC: as ai_try_ground_move_269 with down 16+, attrs +0x34 0x40000 and mode 59.
s32 ai_try_ground_move_274() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 16)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 52) & 0x40000))
        return 0;
    ai_set_mode(ai_mode::RunAtCarriedOpponent);
    return 1;
}

// N64 0x80107338: builds a slot's list of usable moves from `n` 8-byte pairs {u32 attrs mask, s16 move}: a
// pair with mask 0, or whose mask meets the wrestler's attrs +0x34, adds a 4-byte entry {u16 move, u8 flag}
// to `out`, the flag being bit 0x8000 of the slot's move-table word (0x8009FDDC + move * 32, 0x4480 bytes a
// slot). Returns the count (s8); with none, the first entry's move is -1.
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs) {
    s8 wrestler_slot = (s8)slot;
    s8 count = 0;
    for (s8 i = 0; i < (s8)n; i++) {
        u32 pair = pairs + 8 * (s32)i;
        u32 mask = mem_u32(pair);
        if (mask != 0) {
            if ((u32)wrestler_slot >= 4)  // the original does not check
                WM_UNDECOMPILED("g_wrestlers[slot] with an unchecked slot");
            if (!(mem_u32(g_wrestlers[wrestler_slot].attrs + 52) & mask))
                continue;
        }
        u32 entry = out + 4 * (s32)count;
        mem_w16(entry, mem_u16(pair + 4));
        s16 move = mem_s16(pair + 4);
        // 0x8009FDDC: a word per move (32-byte entries), 0x4480 bytes per slot
        mem_w8(entry + 2,
               (mem_u32(A_MOVESET_FLAGS + 32 * (s32)move + 0x4480 * (s32)wrestler_slot) & 0x8000) ? 1 : 0);
        count++;
    }
    if (count == 0)
        mem_w16(out, 0xFFFF);
    return count;
}

// N64 0x80107474: as ai_list_build, but a pair is taken when the slot's move-table word for its move has
// bit 0x200 (the mask word is not read).
s32 ai_list_build_moveset(s32 slot, s32 n, u32 out, u32 pairs) {
    s8 wrestler_slot = (s8)slot;
    s8 count = 0;
    for (s8 i = 0; i < (s8)n; i++) {
        u32 pair = pairs + 8 * (s32)i;
        s16 move = mem_s16(pair + 4);
        if (!(mem_u32(A_MOVESET_FLAGS + 32 * (s32)move + 0x4480 * (s32)wrestler_slot) & 0x200))
            continue;
        u32 entry = out + 4 * (s32)count;
        mem_w16(entry, (u16)move);
        s16 move_reread = mem_s16(pair + 4);
        mem_w8(entry + 2,
               (mem_u32(A_MOVESET_FLAGS + 32 * (s32)move_reread + 0x4480 * (s32)wrestler_slot) & 0x8000) ? 1 : 0);
        count++;
    }
    if (count == 0)
        mem_w16(out, 0xFFFF);
    return count;
}

// N64 0x80107950: the body of state 0x5A (state_5A_strike_exchange_attacker passes the context block
// 0x801588F0): the attacker's side of a paired move that chains three moves (284, 285, 286).
// - It keeps each move's two styles per slot in the s16 table at 0x80158930 (6 rows of 4 slots: rows 0/1
//   move 284 styles 0/1, rows 2/3 move 285, rows 4/5 move 286) for the defender's side
//   (state_5B_strike_exchange_defender_body) to read.
// - Step 0: sets the three moves in turn and stores their styles; plays row 0 (mode 3); aux_timer 10 with
//   flags78 0x01, else 6.
// - Step 1: on the animation's last frame (frames left 1) goes on.
// - Step 2: plays row 2 (mode 3) and goes on into step 3.
// - Step 3: state_flags 0x01 (cleared) goes on; else grapple_strikes_attacker_next_blow goes on too, and the
//   move's events (0) send the opponent to its step 3.
// - Step 4: grapple_strikes_move_pick; with flags78 0x100000 the scripted place, row 4 (mode 2), step 6 and
//   the opponent to step 7; else the pelvis move, style 0 (wrestler_restart_anim mode 2), next step and the
//   opponent to step 4 with its state_flags 0x02 cleared. aux_timer counts down either way.
// - Step 5: up to the frame at +0x431 slides to 130 in front of the opponent and turns to face it; at that
//   frame the opponent's state_flags 0x04, then the opponent's style 1 (or stats_count_landed); from 4
//   frames before +0x42C grapple_strikes_attacker_next_blow sets state_flags 0x01; at the end either step 2
//   again (aux_timer left, the opponent in 0x5B, no flags78 0x800000) or anim_end_apply, unpaired,
//   wrestler_set_state_now (0x33).
// - Step 6: the slide; at the end the pair's ending (0x64 / 0x65 with the move's 0x1800 bits) or 0x68.
void state_5A_strike_exchange_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    s32 slot = g_cur_slot;         // ctx +0x00 (s8)
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // 0x80158930: s16 [6][4] the three moves' styles per slot
        wrestler_start_move(w, slot, 284);
        mem_w16(0x80158930 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_0 + slot * 2, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 285);
        mem_w16(0x80158940 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_1 + slot * 2, (u16)anim_style(w, 1));
        wrestler_start_move(w, slot, 286);
        mem_w16(0x80158950 + slot * 2, (u16)anim_style(w, 0));
        mem_w16(A_STRIKE_EXCHANGE_STYLES_2 + slot * 2, (u16)anim_style(w, 1));
        wrestler_set_anim(w, mem_s16(0x80158930 + slot * 2), 3);
        w->aux_timer = (w->flags78 & flags78::FinisherMode) ? 10 : 6;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
        if (w->anim_frames_left == 1)
            w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        wrestler_set_anim(w, mem_s16(0x80158940 + slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 3:
        if (w->state_flags & 0x1) {
            w->state_flags &= 0xFFFE;
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (grapple_strikes_attacker_next_blow(ctx))
            w->state_step = (s16)(w->state_step + 1);
        if ((u8)move_event(ctx, 0))
            o->state_step = 3;
        break;
    case 4:
        grapple_strikes_move_pick(ctx);
        if (w->flags78 & flags78::ExchangeFinish) {
            pair_scripted_place(w, o, 0);
            wrestler_set_anim(w, mem_s16(0x80158950 + slot * 2), 2);
            w->state_step = 6;
            w->aux_timer = (s16)(w->aux_timer - 1);
            o->state_step = 7;
        } else {
            wrestler_move_pos_to_pelvis(w);
            wrestler_restart_anim(w, anim_style(w, 0), 2);
            w->aux_timer = (s16)(w->aux_timer - 1);
            w->state_step = (s16)(w->state_step + 1);
            o->state_step = 4;
            o->state_flags &= 0xFFFD;
        }
        break;
    case 5: {
        s32 contact_frame = w->anim_player[9];  // ? the move's contact frame
        if (contact_frame >= w->anim_frame) {
            Vec3 offset;  // ? y is not written by the original
            Vec3 target;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = 130.0f;
            s16 frames = (s16)(contact_frame - w->anim_frame + 1);
            point_at_offset(&o->point_120, &offset, o->facing, &target);
            vec_xz_step(&w->pos, &target, frames, &w->step_vec);
            wrestler_translate_xz(w, &w->step_vec);
            s32 behind = angle_add(o->facing, 2048);
            s32 diff = angle_diff(behind, w->facing);
            w->facing = angle_add(w->facing, WM_DIV(diff, frames));  // frames >= 1 here (the original traps on 0)
        }
        if (w->anim_frame == w->anim_player[9]) {
            o->state_flags |= 0x4;
            if (o->state_flags & 0x2) {
                if ((w->aux_timer == 0 || (o->state_flags & 0x8)) && !(w->flags78 & flags78::ExchangeLastBlow)) {
                    if (mem_s16(o->move + 4) != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(w, anim_style(o, 1), 2);
                    } else {
                        wrestler_set_anim(w, anim_style(o, 1), 1);
                    }
                }
            } else {
                stats_count_landed(w);
            }
        }
        if (w->anim_frame >= (s32)w->anim_player[4] - 4) {
            if (grapple_strikes_attacker_next_blow(ctx))
                w->state_flags |= 0x1;
        }
        if (w->anim_frames_left > 0)
            break;
        if (w->aux_timer != 0 && o->state == state::StrikeExchangeDefender && !(w->flags78 & flags78::ExchangeLastBlow)) {
            wrestler_set_step(w, 2);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        break;
    }
    case 6:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            break;
        if (mem_u32(w->move + 28) & 0x1800) {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_anim(o, anim_style(w, 1), 1);
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
        } else {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_state(w, state::ChainMoveAttacker);
        }
        break;
    }
}

// N64 0x80107F1C: the body of state 0x5B (state_5B_strike_exchange_defender passes the context block
// 0x801588F0): the defender's side of state_5A_strike_exchange_attacker_body's chained move, playing the
// styles the attacker stored at 0x80158930 for its slot.
// - Step 0: row 1 (mode 3), slide_frames 0, next.
// - Step 1: at its end row 3 (mode 3), next.
// - Step 2: at its end row 3 again through wrestler_restart_anim (mode 3).
// - Step 3: anim_end_apply and wrestler_settle_pose.
// - Step 4: row 3 at its end (wrestler_restart_anim); grapple_strikes_defender_block's result 1 / 2 sets
//   state_flags 0x02 / 0x0A; on state_flags 0x04 (cleared):
//   - with 0x02 either the chain check (move +4 in 180..203), the attacker's own style 0 (placed, or not)
//     and step 6, or damage to itself and the next step, then stats 43 and stats_count_landed;
//   - without 0x02 the opponent's damage and the aftermath check (flags8a 0x02 cleared and out), else the
//     opponent's style 1 and the next step.
//   Then state_flags 0x02 cleared and flags88 0x01.
// - Step 5: at its end, while the attacker has aux_timer left, is in 0x5A and has no flags78 0x800000,
//   row 3 and step 2 (flags88 0x01); otherwise as step 3.
// - Step 6: with move +4 set, waits for the slide; then 0x6A / 0x6B, the opponent unpaired, flags88 0x04
//   and the two slots swapped into pair_slot / pair_other.
// - Step 7: flags_f0 low bits cleared, row 5 (mode 3), next.
// - Step 8: grapple_strikes_defender_reverse; at its end the opponent's style 1 and 0x69.
void state_5B_strike_exchange_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // the attacker's style table at 0x80158930, indexed by the opponent's slot (ctx +0x01)
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_0 + g_cur_opp_slot * 2), 3);
        w->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_restart_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        break;
    case 3:
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    case 4: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        s16 result = grapple_strikes_defender_block(ctx);
        if (result == 1)
            w->state_flags |= 0x2;
        else if (result == 2)
            w->state_flags |= 0xA;
        if (!(w->state_flags & 0x4))
            break;
        w->state_flags &= 0xFFFB;
        if (w->state_flags & 0x2) {
            if ((o->aux_timer == 0 || (w->state_flags & 0x8)) && !(o->flags78 & flags78::ExchangeLastBlow)) {
                s16 move_id = mem_s16(w->move + 4);
                if (move_id != 0) {
                    if ((u16)(move_id - 180) < 24) {
                        move_chain_check(ctx);
                        break;
                    }
                    wrestler_restart_anim(w, anim_style(w, 0), 2);
                    pair_scripted_place(w, o, 0);
                } else {
                    wrestler_restart_anim(w, anim_style(w, 0), 1);
                }
                w->state_step = 6;
            } else {
                wrestler_restart_anim(w, anim_style(w, 0), 1);
                apply_damage(w, w, o);
                w->state_step = (s16)(w->state_step + 1);
            }
            stats_slot_count(w, 43);
            stats_count_landed(w);
        } else {
            apply_damage(o, o, w);
            if ((u8)move_aftermath_check(o, o, w, 0)) {
                w->flags8a &= (u16)~flags8a::FromBehind;
                break;
            }
            wrestler_restart_anim(w, anim_style(o, 1), 1);
            w->state_step = (s16)(w->state_step + 1);
        }
        w->state_flags &= 0xFFFD;
        w->flags88 |= flags88::RunAgain;
        break;
    }
    case 5:
        if (w->anim_frames_left > 0)
            break;
        if (o->aux_timer == 0 || o->state != state::StrikeExchangeAttacker || (o->flags78 & flags78::ExchangeLastBlow)) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
            break;
        }
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_1 + g_cur_opp_slot * 2), 3);
        w->state_step = 2;
        w->flags88 |= flags88::RunAgain;
        break;
    case 6:
        if (mem_s16(w->move + 4) != 0) {
            if (!(u8)pair_slide_step(w, nullptr))
                break;
        }
        wrestler_set_state(w, state::CarryMoveAttacker);
        wrestler_set_state(o, state::CarryMoveDefender);
        wrestler_unpair(o);
        w->flags88 |= flags88::PairLeader;
        w->pair_slot = (s8)g_cur_opp_slot;  // ctx +0x01
        o->pair_other = g_cur_slot;         // ctx +0x00
        break;
    case 7:
        w->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
        wrestler_set_anim(w, mem_s16(A_STRIKE_EXCHANGE_STYLES_2 + g_cur_opp_slot * 2), 3);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 8:
        grapple_strikes_defender_reverse(ctx);
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, anim_style(o, 1), 1);
        wrestler_set_state(w, state::ChainMoveDefender);
        break;
    }
}

// N64 0x80108404: the body of state 0x5C (state_5C_mount_tackle_attacker passes the context block
// 0x801588F0): a short approach into a pair.
// - Step 0: the pelvis move, animation 6607 (6384 with flags78 0x04, 6419 with 0x04 and 0x80).
// - Step 1: after 7 frames (count_timer) without flags78 0x04 the pair goes to 0x5E / 0x5F; until then it
//   keeps in bounds with the opponent and runs the move's events (0x400).
void state_5C_mount_tackle_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_move_pos_to_pelvis(w);
        s32 anim;
        if (w->flags78 & flags78::Strong)
            anim = (w->flags78 & flags78::Rear) ? 6419 : 6384;
        else
            anim = 6607;
        wrestler_set_anim(w, anim, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer >= 7 && !(w->flags78 & flags78::Strong)) {
            wrestler_pair_set_state_move(w, state::TackleStrikeExchangeAttacker, g_cur_opponent,
                                         state::TackleStrikeExchangeDefender);
            break;
        }
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 6.0f, 0x8F1FE);
        move_event(ctx, 1024);
        break;
    }
}

// N64 0x80108508: the body of state 0x5D (state_5D_mount_tackle_defender passes the context block
// 0x801588F0): lines up with the opponent over 6 frames.
// - Step 0: the spot 73.5 in front of the opponent's pos (x 0; with its flags78 0x04 x -5, or x 5 and its
//   own facing kept with 0x80), facing turned a half turn (slide_vector_from_point 6 frames, the turn a
//   sixth a frame in turn_step), the pelvis move and the opponent's animation + 1 (mode 2).
// - Step 1: for 6 frames (count_timer) the step and the turn; keeps in bounds with the opponent each frame.
void state_5D_mount_tackle_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0: {
        s32 goal_facing = angle_add(o->facing, 2048);
        Vec3 offset;  // ? y is not written by the original
        Vec3 target;
        offset.y = 0.0f;
        if (o->flags78 & flags78::Strong) {
            offset.x = -5.0f;
            offset.z = 73.5f;
            if (o->flags78 & flags78::Rear) {
                offset.x = 5.0f;
                goal_facing = o->facing;
            }
        } else {
            offset.x = 0.0f;
            offset.z = 73.5f;
        }
        point_at_offset(&o->pos, &offset, o->facing, &target);
        slide_vector_from_point(w, &target, 6);
        w->turn_step = angle_diff(goal_facing, w->facing) / 6;
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7) {
            wrestler_translate_xz(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
        }
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 6.0f, 0x8F1FE);
        break;
    }
}

// N64 0x801086BC: the body of state 0x5E (state_5E_tackle_strike_exchange_attacker passes the context block
// 0x801588F0): one side of a held struggle (animation 6607) the wrestler breaks with button presses.
// - Step 0: with flags78 0x80 move 73 (stats 0) and the pair's ending: grapple_strikes_check_reversal
//   decides who gets 0x6A and who 0x6B (with each one's style). Else aux_timer 10 with flags78 0x01
//   (else 6), the opponent's slide_frames 0, next.
// - Step 1: 6607 (mode 2), count_timer 90 (the opponent's flags_ee 0x0C) or 150, next.
// - Step 2: count_timer counts down; out of time or pressed 0x10 sets state_flags 0x01; pressed 0x20 sets
//   0x10 (not after 0x01); grapple_strikes_attacker_next_blow sets 0x02 (not after 0x01 / 0x10).
//   0x01: 6609, next; 0x02: step 4; 0x10: step 6.
// - Step 3: the move's events (0x200).
// - Step 4: grapple_strikes_move_pick; with flags78 0x100000 style 0 (mode 3); else style 0 (mode 2),
//   aux_timer down, next and the opponent's state_flags 0x0C cleared.
// - Step 5: at the frame at +0x430 the opponent's state_flags 0x08 and its style 0 (mode 0) with its 0x04,
//   else stats_count_landed; at the end step 1 again with aux_timer left and the opponent in 0x5F, else
//   anim_end_apply, unpaired, wrestler_set_state_now (0x33).
// - Step 6: 5795 (mode 3), state_flags 0x10 cleared, next.
// - Step 7: at its end anim_end_apply, flags78 0x80, 5775 (mode 1) and back to step 0.
void state_5E_tackle_strike_exchange_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        if (w->flags78 & flags78::Rear) {
            wrestler_start_move(w, g_cur_slot, 73);
            stats_slot_count(w, 0);
            if (grapple_strikes_check_reversal(ctx)) {
                wrestler_set_anim(w, anim_style(o, 1), 1);
                wrestler_set_anim(o, anim_style(o, 0), 1);
                wrestler_pair_set_state_move(o, state::CarryMoveAttacker, w, state::CarryMoveDefender);
            } else {
                wrestler_set_anim(w, anim_style(w, 0), 1);
                wrestler_set_anim(o, anim_style(w, 1), 1);
                wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
            }
            break;
        }
        w->aux_timer = (w->flags78 & flags78::FinisherMode) ? 10 : 6;
        o->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        wrestler_set_anim(w, 6607, 2);
        w->count_timer = (o->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)) ? 90 : 150;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 2:
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            w->state_flags |= 0x1;
        if (g_cur_pressed & btn::R)  // ctx +0x1E
            w->state_flags |= 0x1;
        if ((g_cur_pressed & btn::L) && !(w->state_flags & 0x1))
            w->state_flags |= 0x10;
        if (grapple_strikes_attacker_next_blow(ctx) && !(w->state_flags & 0x11))
            w->state_flags |= 0x2;
        if (w->state_flags & 0x1) {
            wrestler_set_anim(w, 6609, 2);
            w->state_step = (s16)(w->state_step + 1);
        }
        if (w->state_flags & 0x2)
            w->state_step = 4;
        if (w->state_flags & 0x10)
            w->state_step = 6;
        break;
    case 3:
        move_event(ctx, 512);
        break;
    case 4:
        grapple_strikes_move_pick(ctx);
        if (w->flags78 & flags78::ExchangeFinish) {
            wrestler_set_anim(w, anim_style(w, 0), 3);
            break;
        }
        wrestler_set_anim(w, anim_style(w, 0), 2);
        w->aux_timer = (s16)(w->aux_timer - 1);
        w->state_step = (s16)(w->state_step + 1);
        o->state_flags &= 0xFFF3;
        break;
    case 5:
        if (w->anim_frame == w->anim_player[8]) {  // ? the move's contact frame
            o->state_flags |= 0x8;
            if (o->state_flags & 0x4)
                wrestler_set_anim(w, anim_style(o, 0), 0);
            else
                stats_count_landed(w);
        }
        if (w->anim_frames_left > 0)
            break;
        if (w->aux_timer != 0 && o->state == state::TackleStrikeExchangeDefender) {
            wrestler_set_step(w, 1);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        }
        break;
    case 6:
        wrestler_set_anim(w, 5795, 3);
        w->state_flags &= 0xFFEF;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->flags78 |= flags78::Rear;
        wrestler_set_anim(w, 5775, 1);
        w->state_step = 0;
        break;
    }
}

// N64 0x80108B6C: the body of state 0x5F (state_5F_tackle_strike_exchange_defender passes the context block
// 0x801588F0): the other side of state_5E_tackle_strike_exchange_attacker_body's struggle, following the
// opponent's state_flags.
// - Step 0: flags_f0 low bits cleared, next.
// - Step 1: 6608 (mode 2) and struggle_reversal_press; the opponent's 0x01: 6610, next; its 0x02
//   (cleared): step 3; its 0x10: step 6.
// - Step 2: the move's events (0).
// - Step 3: with the opponent's flags78 0x100000 its style 1 (mode 3), grapple_strikes_defender_reverse and
//   0x68 / 0x69 for the pair; else its style 1 (mode 2), next.
// - Step 4: grapple_strikes_defender_block's 1 / 2 set state_flags 0x04 / 0x24; on 0x08:
//   - with 0x04 its own style 1 (mode 0) and 0x6A / 0x6B (opponent out of aux_timer, or 0x20) or damage to
//     itself, stats 43, stats_count_landed and the next step;
//   - without 0x04 the opponent's damage and the aftermath check (flags8a 0x02 cleared and out), else the
//     next step.
// - Step 5: at its end step 0 again (wrestler_set_step) with the opponent's aux_timer left and it in 0x5E,
//   else anim_end_apply and wrestler_settle_pose.
// - Step 6: 5796 (mode 3), next.
// - Step 7: struggle_reversal_press; at its end anim_end_apply, 5776 (mode 1), step 1.
void state_5F_tackle_strike_exchange_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    w->flags8a |= flags8a::InMove;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        w->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        wrestler_set_anim(w, 6608, 2);
        struggle_reversal_press(ctx);
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, 6610, 2);
            w->state_step = (s16)(w->state_step + 1);
        }
        if (o->state_flags & 0x2) {
            o->state_flags &= 0xFFFD;
            w->state_step = 3;
        }
        if (o->state_flags & 0x10)
            w->state_step = 6;
        break;
    case 2:
        move_event(ctx, 0);
        break;
    case 3:
        if (o->flags78 & flags78::ExchangeFinish) {
            wrestler_set_anim(w, anim_style(o, 1), 3);
            grapple_strikes_defender_reverse(ctx);
            wrestler_pair_set_state_move(o, state::ChainMoveAttacker, w, state::ChainMoveDefender);
            break;
        }
        wrestler_set_anim(w, anim_style(o, 1), 2);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 4: {
        s16 result = grapple_strikes_defender_block(ctx);
        if (result == 1)
            w->state_flags |= 0x4;
        else if (result == 2)
            w->state_flags |= 0x24;
        if (!(w->state_flags & 0x8))
            break;
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, anim_style(w, 1), 0);
            if (o->aux_timer == 0 || (w->state_flags & 0x20)) {
                wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
                break;
            }
            apply_damage(w, w, o);
            stats_slot_count(w, 43);
            stats_count_landed(w);
        } else {
            apply_damage(o, o, w);
            if ((u8)move_aftermath_check(o, o, w, 0)) {
                w->flags8a &= (u16)~flags8a::FromBehind;
                break;
            }
        }
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 5:
        if (w->anim_frames_left > 0)
            break;
        if (o->aux_timer == 0 || o->state != state::TackleStrikeExchangeAttacker) {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        } else {
            wrestler_set_step(w, 0);
        }
        break;
    case 6:
        wrestler_set_anim(w, 5796, 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        struggle_reversal_press(ctx);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, 5776, 1);
        w->state_step = 1;
        break;
    }
}

// N64 0x80108F08: the body of state 0x60 (state_60_mount_from_side_attacker passes the context block
// 0x801588F0): walks to a downed opponent's side and starts a ground move on it, the way
// state_3B_pick_up_downed_opponent_attacker_body approaches.
// - Step 0: flags40 0x01, flags8a 0x100, anim_pick's walk over (mode 3), next.
// - Step 1, the plan: to the side it already is on (by the angle to the opponent, ctx +0x38: x 90 out,
//   z 5 with the opponent's flags8a 0x01 face down, else -5), facing a quarter turn in from it
//   (lockup_facing); aux_timer the row (side, + 2 face down).
// - Step 2: flags40 0x01, flags8a 0x100; walks there (keep_in_bounds_pair_c, ground_approach_plan, turn 56
//   a frame) and, both done, the row's animation from the s16 table at 0x8014D93C (mode 2), state_flags
//   0x01, next.
// - Step 3: keeps in bounds with the opponent and runs the move's events (0x400).
void state_60_mount_from_side_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0:
        w->flags40 |= flags40::Busy;
        w->flags8a |= flags8a::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        Vec3 offset;  // ? y is not written by the original
        Vec3 target;
        offset.y = 0.0f;
        s32 turn;
        if (angle_diff(o->facing, mem_s32(ctx + 0x38)) < 0) {  // ctx +0x38: the angle to the opponent
            offset.x = -90.0f;
            turn = 1024;
            w->aux_timer = 0;
        } else {
            offset.x = 90.0f;
            turn = -1024;
            w->aux_timer = 1;
        }
        if (o->flags8a & flags8a::FaceDown) {  // face down
            offset.z = 5.0f;
            w->aux_timer = (s16)(w->aux_timer + 2);
        } else {
            offset.z = -5.0f;
        }
        point_at_offset(&o->point_120, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    }
    case 2: {
        w->flags40 |= flags40::Busy;
        w->flags8a |= flags8a::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, &g_cur_wrestler->approach_pts[0].x, 2);
        s32 arrived = ground_approach_plan(ctx, nullptr, 1);
        s16 done_count = (s16)(arrived + (s8)wrestler_turn_toward(w, w->lockup_facing, 56, 0));
        if (done_count != 2)
            break;
        // 0x8014D93C: s16 animation per row (side, + 2 face down)
        wrestler_set_anim(w, mem_s16(0x8014D93C + w->aux_timer * 2), 2);
        w->state_flags |= 0x1;
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_event(ctx, 1024);
        break;
    }
}

// N64 0x80109178: the body of state 0x61 (state_61_mount_from_side_defender passes the context block
// 0x801588F0): the downed opponent's side of state_60_mount_from_side_attacker_body's ground move.
// - flags40 0x201 each frame.
// - Step 0: lying_anim_settle.
// - Step 1: waits for the attacker's state_flags 0x01 and plays its animation + 1 (mode 6).
// - Step 2: keeps in bounds with it.
void state_61_mount_from_side_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->flags40 |= (flags40::Busy | flags40::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        if (g_cur_opponent->state_flags & 0x1) {
            wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
            w->state_step = (s16)(w->state_step + 1);
        }
        break;
    case 2:
        keep_in_bounds_pair(w, g_cur_opponent, nullptr, 4.0f, 0xFFFFE);
        break;
    }
}

// N64 0x80109254: state 0x62's worker (state_62_mount_attacker passes it the context block 0x801588F0): one
// side of a paired exchange against rec_a, under state_bounds each frame. The animations depend on whether
// the opponent lies face up (its flags8a 0x01): 6386.. here, 6421.. then.
// - Step 0: aux_timer, +0x72, +0x48 cleared; the opponent's slide_frames and +0x88 cleared.
// - Step 1: +0x58 |= 0x01; the ready animation (6421 / 6386; mode 6 with state_flags 0x01 set, else 1);
//   count_timer 90 (flags_ee 0x0C) or 60.
// - Step 2: state_flags 0x01; the break test (ground_strikes_check_push_off); count_timer runs out ->
//   step 7 with state_flags 0x2C.
//   - With the opponent's +0x88 set (its state_bounds results; ? perhaps a rope break), rule 0x02 and the
//     opponent in the ring: state_flags 0x02, stats 86 for the opponent, stats_count_landed (and
//     hud_submission_message when both have flags_e9 0x08).
//   - R or state_flags 0x02: 6423 / 6388 and step 3.
//   - Else the A/B press (ground_strikes_attacker_buttons): A -> step 7; B -> 6425 / 6390 + 2 x side,
//     generic move 54 / 45 + side, step 4; with the input byte the side from the stick: 6439 / 6410 + side,
//     side + 1, generic move 53, step 4.
// - Step 4: the break test; state_flags 0x100 on the hit window's first frame; after the window, the press
//   test again. At the animation's end apply_damage (w, w, opponent), then:
//   - state_flags 0x60 -> the follow-up (6433 / 6400, + 2 and opponent state_flags 0x40 with 0x40),
//     generic move 59 / 50 (+ 1), step 5;
//   - state_flags 0x200 -> back to step 1;
//   - else the direction bit into +0x48: four directions, opponent +0x414 below 6, a 50% chance, rule 0x10,
//     both flags_e9 0x08 and (rule 0x100 or in the ring) -> state_flags 0x400, 6437 / 6406, step 9;
//     otherwise +0x72 counts, and from the tenth with the opponent not face up state_flags 0x80, 6404,
//     +0x48 cleared, step 6; else step 1.
// - Step 5: unless state_flags 0x40, the break test; at the animation's end apply_damage (w, opponent, w);
//   with 0x40 the events (512); else state_flags &= ~0x60 and step 1.
// - Step 6: +0x58 |= 0x01; at the animation's end state_flags &= ~0x80, anim_end_apply, 6421 (mode 1),
//   generic move 52, apply_damage (w, w, opponent), step 1.
// - Step 7: state_flags 0x20 -> anim_style (opponent, 1); else the move 254 / 252 and anim_style (w, 0);
//   that animation (mode 6), step 8.
// - Step 8: the events (512 with state_flags 0x20, else 9216). Steps 3 and 9: the events (0).
void state_62_mount_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    state_bounds(w, o, nullptr, 0);  // result unused
    s32 anim;
    s32 move;
    switch (w->state_step) {
    case 0:
        w->aux_timer = 0;
        w->mount_strike_count = 0;
        w->mount_input = 0;
        o->slide_frames = 0;
        o->dpad_held = 0;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags_58 |= flags_58::Holding;
        anim = (o->flags8a & flags8a::FaceDown) ? 6421 : 6386;
        wrestler_set_anim(w, (s16)anim, (w->state_flags & 0x1) ? 6 : 1);
        w->count_timer = (w->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)) ? 90 : 60;
        w->state_step++;
        return;
    case 2: {
        w->state_flags |= 0x1;
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        w->count_timer--;
        if ((s16)w->count_timer < 0) {  // ? count_timer (u16) is tested as s16 here
            w->state_step = 7;
            w->state_flags |= 0x2C;
            return;
        }
        if (o->dpad_held != 0 && (g_match_rules & match_rules::RopeBreak) && (o->flags40 & flags40::InRing)) {  // in the ring
            w->state_flags |= 0x2;
            stats_slot_count(o, 86);
            stats_count_landed(o);
            if (w->flags_e9 & o->flags_e9 & flags_e9::Legal)
                hud_submission_message();
        }
        if ((g_cur_pressed & btn::R) || (w->state_flags & 0x2)) {  // ctx +0x1E
            w->state_flags |= 0x2;
            anim = (o->flags8a & flags8a::FaceDown) ? 6423 : 6388;
            wrestler_set_anim(w, (s16)anim, 6);
            w->state_step++;
            return;
        }
        ground_strikes_attacker_buttons(ctx);
        u16 flags = w->state_flags;
        if (flags & 0x4) {
            if (flags & 0x8) {
                w->state_step = 7;
                return;
            }
            if (o->flags8a & flags8a::FaceDown) {
                anim = 6425;
                move = 54;
            } else {
                anim = 6390;
                move = 45;
            }
            wrestler_set_anim(w, (s16)(anim + 2 * (s32)w->strike_side), 6);
            wrestler_set_generic_move(w, (s16)(move + (s32)w->strike_side));
            w->state_step = 4;
            return;
        }
        if ((s16)g_cur_in_byte == 0)  // ctx +0x24 (lh)
            return;
        w->state_flags = flags | 0x200;
        s8 side = (s8)angle_to_side(vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y));  // ctx +0x26 / +0x28
        w->strike_side = side;
        anim = (o->flags8a & flags8a::FaceDown) ? 6439 : 6410;
        wrestler_set_anim(w, (s16)(anim + side), 6);
        w->strike_side = (s8)((u8)w->strike_side + 1);
        wrestler_set_generic_move(w, 53);
        w->state_step = 4;
        return;
    }
    case 4: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->anim_frame == w->anim_player[8])  // the hit window's first frame
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if (w->anim_player[9] < w->anim_frame)  // past the hit window
            ground_strikes_attacker_buttons(ctx);
        s16 frames_left = w->anim_frames_left;
        if (frames_left != 1)
            return;
        apply_damage(w, w, o);
        u16 flags = w->state_flags;
        if (flags & 0x60) {
            w->state_flags = flags & 0xFDFF;
            if (o->flags8a & flags8a::FaceDown) {
                anim = 6433;
                move = 59;
            } else {
                anim = 6400;
                move = 50;
            }
            if (w->state_flags & 0x40) {
                o->state_flags |= 0x40;
                anim += 2;
                move += 1;
            }
            wrestler_set_anim(w, (s16)anim, 6);
            wrestler_set_generic_move(w, (s16)move);
            w->mount_strike_count = 0;
            w->mount_input = 0;
            w->state_step++;
            return;
        }
        if (flags & 0x200) {
            w->state_flags = flags & 0xFDFF;
            w->state_step = 1;
            return;
        }
        w->aux_timer++;
        // the direction bit: the asm shifts the anim_frames_left it read (1 here) by the side
        u16 direction_bits = (u16)(w->mount_input | (frames_left << (w->strike_side & 31)));
        w->mount_input = direction_bits;
        s16 count = 0;
        for (u32 rest = direction_bits; rest != 0; rest = (rest & 0xFFFF) >> 1)
            if (rest & 0x1)
                count++;
        if (count >= 4 && o->region[0] < 6 && (u8)chance_check(500)) {
            u32 rules = g_match_rules;
            if ((rules & match_rules::Submission) && (w->flags_e9 & o->flags_e9 & flags_e9::Legal) &&
                ((rules & match_rules::FallsCountAnywhere) || (w->flags40 & flags40::InRing))) {  // in the ring
                w->state_flags |= 0x400;
                anim = (o->flags8a & flags8a::FaceDown) ? 6437 : 6406;
                wrestler_set_anim(w, (s16)anim, 6);
                w->state_step = 9;
                return;
            }
        }
        w->mount_strike_count++;
        if (w->mount_strike_count < 10 || (o->flags8a & flags8a::FaceDown)) {
            w->state_step = 1;
            return;
        }
        w->state_flags |= 0x80;
        wrestler_set_anim(w, 6404, 6);
        w->mount_input = 0;
        w->state_step = 6;
        return;
    }
    case 5:
        if (!(w->state_flags & 0x40)) {
            if ((u8)ground_strikes_check_push_off(ctx))
                return;
        }
        if (w->anim_frames_left != 1)
            return;
        apply_damage(w, o, w);
        if (w->state_flags & 0x40) {
            move_event(ctx, 512);
            return;
        }
        w->state_flags &= 0xFF9F;
        w->state_step = 1;
        return;
    case 6:
        w->flags_58 |= flags_58::Holding;
        if (w->anim_frames_left > 0)
            return;
        w->state_flags &= 0xFF7F;
        anim_end_apply(w);
        wrestler_set_anim(w, 6421, 1);
        wrestler_set_generic_move(w, 52);
        apply_damage(w, w, o);
        w->state_step = 1;
        return;
    case 7: {
        s16 style;
        if (w->state_flags & 0x20) {
            style = anim_style(o, 1);
        } else {
            wrestler_start_move(w, g_cur_slot, (o->flags8a & flags8a::FaceDown) ? 254 : 252);  // ctx +0x00
            style = anim_style(w, 0);
        }
        wrestler_set_anim(w, style, 6);
        w->state_step++;
        return;
    }
    case 8:
        move_event(ctx, (w->state_flags & 0x20) ? 512 : 9216);
        return;
    case 3:
    case 9:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80109948: state 0x63's worker (state_63_mount_defender passes it the context block 0x801588F0): the
// receiving side of the paired exchange state_62_mount_attacker_body drives, following the opponent's
// state_flags and playing the opponent's animation + 1. state_bounds' result is ORed into +0x88 each frame.
// - Step 0: +0x58 |= 0x02; the opponent's animation + 1 (mode 6 with its state_flags 0x01, else 1); step 1.
// - Step 1: the break test, then by the opponent's state_flags:
//   - 0x02 -> its animation + 1, step 2;
//   - 0x04 (cleared here): with 0x08 the answer (ground_strikes_defender_guard) or opponent 0x20 sets its
//     0x20 and the move 255 / 253, then step 6; without 0x08 its animation + 1 and step 3;
//   - 0x200 -> 6443 / 6414, its 0x800 cleared, +0x48 = the input byte, step 3.
// - Step 3: the break test; a change of the input byte sets the opponent's 0x800; in the opponent's hit
//   window (0x100): with 0x200 and 0x800 it gets 0x60, without 0x200 an answer sets its 0x20 and counts
//   slide_frames. At the animation's end: none of 0x4E0 -> step 0; else its animation + 1 and step 5
//   (0x80), 8 (0x400) or 4.
// - Step 4: with own state_flags 0x40 the events (0); else the break test and step 0 at the end.
// - Step 5: +0x58 |= 0x02; at the end anim_end_apply, the opponent's animation + 1 (mode 1), step 0.
// - Step 6: the opponent's animation + 1, step 7.
// - Step 7: the events (9216 with opponent 0x20, else 512).
// - Step 2: the events (512).
// - Step 8: end_flags 0x20 when a (frame, 2) entry of the opponent animation's 8-entry table
//   (anim_record_events) matches the frame; the events (512), end_flags 0x20 when they return non-zero.
void state_63_mount_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 bounds = state_bounds(w, o, nullptr, 0);
    w->dpad_held |= bounds;
    switch (w->state_step) {
    case 0:
        w->flags_58 |= flags_58::Held;
        wrestler_set_anim(w, (s16)(o->anim_id + 1), (o->state_flags & 0x1) ? 6 : 1);
        w->state_step++;
        return;
    case 1: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        u16 opp_flags = o->state_flags;
        if (opp_flags & 0x2) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
            w->state_step++;
            return;
        }
        if (opp_flags & 0x4) {
            o->state_flags = opp_flags & 0xFFFB;
            if (opp_flags & 0x8) {
                if ((u8)ground_strikes_defender_guard(ctx) || (o->state_flags & 0x20)) {
                    o->state_flags |= 0x20;
                    wrestler_start_move(w, g_cur_slot, (w->flags8a & flags8a::FaceDown) ? 255 : 253);  // ctx +0x00
                }
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
            w->state_step = 3;
            return;
        }
        if (!(opp_flags & 0x200))
            return;
        wrestler_set_anim(w, (w->flags8a & flags8a::FaceDown) ? 6443 : 6414, 6);
        o->state_flags &= 0xF7FF;
        w->state_step = 3;
        w->mount_input = g_cur_in_byte;  // ctx +0x24
        return;
    }
    case 3: {
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->mount_input != g_cur_in_byte)  // ctx +0x24
            o->state_flags |= 0x800;
        w->mount_input = g_cur_in_byte;
        u16 opp_flags = o->state_flags;
        if (opp_flags & 0x100) {
            if (opp_flags & 0x200) {
                if (opp_flags & 0x800)
                    o->state_flags = opp_flags | 0x60;
            } else if ((u8)ground_strikes_defender_guard(ctx)) {
                o->state_flags |= 0x20;
                w->slide_frames++;
            }
        }
        if (w->anim_frames_left != 1)
            return;
        if (!(o->state_flags & 0x4E0)) {
            w->state_step = 0;
            return;
        }
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        opp_flags = o->state_flags;
        if (opp_flags & 0x80) {
            w->state_step = 5;
            return;
        }
        if (opp_flags & 0x400) {
            w->state_step = 8;
            return;
        }
        w->state_step++;
        return;
    }
    case 4:
        if (w->state_flags & 0x40) {
            move_event(ctx, 0);
            return;
        }
        if ((u8)ground_strikes_check_push_off(ctx))
            return;
        if (w->anim_frames_left != 1)
            return;
        w->state_step = 0;
        return;
    case 5:
        w->flags_58 |= flags_58::Held;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
        w->state_step = 0;
        return;
    case 6:
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 6);
        w->state_step++;
        return;
    case 7:
        if (o->state_flags & 0x20) {
            move_event(ctx, 9216);
            return;
        }
        move_event(ctx, 512);
        return;
    case 2:
        move_event(ctx, 512);
        return;
    case 8: {
        u32 entry = anim_record_events(o->anim_id);  // 8 (frame, kind) byte pairs for the opponent's animation
        for (s16 i = 0; i < 8; i++, entry += 2) {
            u8 frame = mem_u8(entry);
            if (frame != 0 && (s32)frame == (s32)w->anim_frame && mem_u8(entry + 1) == 2)
                w->end_flags |= end_flags::Submitted;
        }
        if ((u8)move_event(ctx, 512))
            w->end_flags |= end_flags::Submitted;
        return;
    }
    default:
        return;
    }
}

// N64 0x80109D54: once per exchange, when A or B is pressed (pressed 0xC000) and state_flags 0x04 is not
// yet set:
// - Sets state_flags 0x04 and takes the side from the held d-pad (dpad_to_side) + 1 into +0x61.
// - With A (pressed 0x8000) also sets state_flags 0x08.
// Takes the context block (0x801588F0).
void ground_strikes_attacker_buttons(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x1C / +0x1E are g_cur_wrestler / g_cur_buttons / g_cur_pressed
    u16 flags = g_cur_wrestler->state_flags;
    if (flags & 0x4)
        return;
    if (!(g_cur_pressed & (btn::A | btn::B)))
        return;
    g_cur_wrestler->state_flags = flags | 0x4;
    s32 side = dpad_to_side(g_cur_buttons);
    g_cur_wrestler->strike_side = (s8)(side + 1);
    if (g_cur_pressed & btn::A)
        g_cur_wrestler->state_flags |= 0x8;
}

// N64 0x80109DD0: the exchange's break test, shared by both sides.
// - In state 98 (0x62, the side run by state_62_mount_attacker_body): +0x58 |= 0x05, and when its own
//   state_flags 0x10 is set, 6423 (opponent flags8a 0x01) or 6408 and step 3.
// - Else (the other side, state_63_mount_defender_body): +0x58 |= 0x06, and when the opponent's
//   state_flags 0x10 is set, the opponent's animation + 1 and step 2.
// - Returns 1 when it broke off, else 0.
// Takes the context block.
s32 ground_strikes_check_push_off(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent
    Wrestler *w = g_cur_wrestler;
    if (w->state == state::MountAttacker) {
        w->flags_58 |= (flags_58::Holding | flags_58::BreakUpTarget);
        if (!(g_cur_wrestler->state_flags & 0x10))
            return 0;
        wrestler_set_anim(g_cur_wrestler, (g_cur_opponent->flags8a & flags8a::FaceDown) ? 6423 : 6408, 6);
        g_cur_wrestler->state_step = 3;
        return 1;
    }
    w->flags_58 |= (flags_58::Held | flags_58::BreakUpTarget);
    Wrestler *o = g_cur_opponent;
    if (!(o->state_flags & 0x10))
        return 0;
    wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 6);
    g_cur_wrestler->state_step = 2;
    return 1;
}

// N64 0x80109EA8: the receiving side's (state 0x63) answer to the other side's input.
// - When the opponent pressed A (its state_flags 0x08): a chance of
//   1000 / max(1, opponent aux_timer + 8 - own slide_frames) per mille, returned as is.
// - Otherwise, only when the held d-pad matches the opponent's side (+0x61, the d-pad masks at 0x8014D930):
//   face up (own flags8a 0x01) sets the opponent's state_flags 0x40 outright; then a chance of the table at
//   0x8014D944 [min(slide_frames, 4)] scaled by own spirit / 40 over the opponent's (each at least 1) also
//   sets it; returns 1 either way.
// - Returns 0 on a d-pad mismatch.
// Takes the context block.
s32 ground_strikes_defender_guard(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C / +0x1C are g_cur_wrestler / g_cur_opponent / g_cur_buttons
    Wrestler *o = g_cur_opponent;
    u16 opp_flags = o->state_flags;
    if (opp_flags & 0x8) {
        s16 gap = (s16)(o->aux_timer + 8 - g_cur_wrestler->slide_frames);
        if (gap <= 0)
            gap = 1;
        f64 per_mille = 1.0 / (f64)gap * 1000.0;  // 0x80150988 1.0, 0x80150990 1000.0
        return (s8)chance_check((s16)(s32)per_mille);
    }
    // the d-pad direction table at 0x8014D930 (u16 per side)
    if ((g_cur_buttons & btn::DPad) != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))
        return 0;
    if (g_cur_wrestler->flags8a & flags8a::FaceDown)
        o->state_flags = opp_flags | 0x40;
    Wrestler *w = g_cur_wrestler;
    s16 row = w->slide_frames;  // lhu, kept when the s16 is below 5
    if (!(w->slide_frames < 5))
        row = 4;
    s16 own = (s16)(w->spirit / 40);
    if (own <= 0)
        own = 1;
    s16 other = (s16)(g_cur_opponent->spirit / 40);
    if (other <= 0)
        other = 1;
    f32 ratio = (f32)own / (f32)other;
    f32 chance = (f32)mem_s16(0x8014D944 + 2 * (s32)row) * ratio;  // s16 chance table at 0x8014D944
    if (!(u8)chance_check((s16)(s32)chance))
        return 1;
    g_cur_opponent->state_flags |= 0x40;
    return 1;
}

// N64 0x8010A098: whether the wrestler answers now.
// - 0 while match_can_interrupt (No Mercy match_can_interrupt) says so.
// - With flags78 0x01 and its attrs record's +0x38 bit 0x01, or flags78 0x02 and bit 0x04, the input byte
//   sets flags78 0x400000 and returns 1.
// - Otherwise 1 when A or B was pressed, else 0.
// Takes the context block.
s32 grapple_strikes_attacker_next_blow(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x1E / +0x24 are g_cur_wrestler / g_cur_pressed / g_cur_in_byte
    if ((u8)match_can_interrupt())
        return 0;
    Wrestler *w = g_cur_wrestler;
    u32 flags = w->flags78;
    if (((flags & flags78::FinisherMode) && (mem_u32(w->attrs + 0x38) & 0x1)) ||
        ((flags & flags78::FinisherTauntBoost) && (mem_u32(w->attrs + 0x38) & 0x4))) {  // attrs: an N64 pointer to a record
        if ((s16)g_cur_in_byte != 0) {
            g_cur_wrestler->flags78 |= flags78::FinisherCalled;
            return 1;
        }
    }
    if (g_cur_pressed & (btn::A | btn::B))
        return 1;
    return 0;
}

// N64 0x8010A144: picks the move for the answer grapple_strikes_attacker_next_blow allowed, sets flags78
// 0x100000 and counts stats 0.
// - flags78 0x400000 (the input byte): move 71 (flags78 0x02) or 70.
// - flags78 0x01 with A+B held (input word +0x0C 0xC000): move 72 against the opponent's slot.
// - A held: 35 / 40 / 30 / 25 by the d-pad (up / down / left-right / none, side 1 / 3 / 2 / 0 into +0x61),
//   then 287 when the move record's +0x1C has 0x1800 and the wrestler is outside the ring.
// - Otherwise 45 + the d-pad (up 50, right 65, down 55, left 60, the last held winning; side 0-4): with the
//   move record's +0x1C 0x80000 flags78 0x800000, else the move again, + 2 when aux_timer is 1.
// Takes the context block.
void grapple_strikes_move_pick(u32 ctx) {
    (void)ctx;  // ctx +0x00 / +0x01 / +0x08 / +0x1C / +0x22 are g_cur_slot / g_cur_opp_slot /
                // g_cur_wrestler / g_cur_buttons / g_cur_in_0c
    Wrestler *w = g_cur_wrestler;
    u32 flags = w->flags78;
    if (flags & flags78::FinisherCalled) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, (flags & flags78::FinisherTauntBoost) ? 71 : 70);
    } else if ((flags & flags78::FinisherMode) && (g_cur_in_0c & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(g_cur_wrestler, g_cur_opp_slot, 72);
    } else if (g_cur_in_0c & btn::A) {
        g_cur_wrestler->flags78 |= flags78::ExchangeFinish;
        u16 held = g_cur_buttons;
        s16 move;
        s8 side;
        if (held & btn::DUp) {
            move = 35;
            side = 1;
        } else if (held & btn::DDown) {
            move = 40;
            side = 3;
        } else if (held & (btn::DLeft | btn::DRight)) {
            move = 30;
            side = 2;
        } else {
            move = 25;
            side = 0;
        }
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        g_cur_wrestler->strike_side = side;
        Wrestler *self = g_cur_wrestler;
        if ((mem_u32(self->move + 0x1C) & 0x1800) && !(self->flags40 & flags40::InRing))  // outside the ring
            wrestler_start_move(self, g_cur_slot, 287);
    } else {
        u16 held = g_cur_buttons;
        s16 move = 45;
        s8 side = 0;
        if (held & btn::DUp) {
            move = 50;
            side = 1;
        }
        if (held & btn::DRight) {
            move = 65;
            side = 2;
        }
        if (held & btn::DDown) {
            move = 55;
            side = 3;
        }
        if (held & btn::DLeft) {
            move = 60;
            side = 4;
        }
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        g_cur_wrestler->strike_side = side;
        Wrestler *self = g_cur_wrestler;
        if (mem_u32(self->move + 0x1C) & 0x80000) {
            self->flags78 |= flags78::ExchangeLastBlow;
        } else {
            if (self->aux_timer == 1)  // lh: aux_timer read signed
                move += 2;
            wrestler_start_move(self, g_cur_slot, move);
        }
    }
    stats_slot_count(g_cur_wrestler, 0);
}

// N64 0x8010A368: the counter to the opponent's move.
// - Only on the frame before the opponent's hit window (its +0x430 - 1), with its move record's +0x1C bit
//   0x01, the wrestler's flags_e9 0x01 clear and the held d-pad matching the opponent's side (+0x61).
// - Counts slide_frames.
// - With the opponent's aux_timer set, flags78 0x800000 clear and (flags78 0x01 clear or own flags_ee 0x0C):
//   a chance from the table at 0x8014D950 [min(slide_frames, 5)] starts move_anim_offset (opponent, w, its
//   move_num) and returns 2.
// - Then: aux_timer set or flags78 0x800000 -> the opponent's move_num + 1, returns 1; else
//   move_anim_offset (opponent, w, move_num - 2), returns 2.
// - Returns 0 when it does not apply.
// Takes the context block.
s32 grapple_strikes_defender_block(u32 ctx) {
    (void)ctx;  // ctx +0x08 / +0x0C / +0x1C are g_cur_wrestler / g_cur_opponent / g_cur_buttons
    Wrestler *o = g_cur_opponent;
    s32 hit_from = o->anim_player[8];  // the hit window's first frame
    s16 frame = o->anim_frame;
    if (frame < hit_from - 1)
        return 0;
    if (!(frame < hit_from))
        return 0;
    if (!(mem_u32(o->move + 0x1C) & 0x1))
        return 0;
    Wrestler *w = g_cur_wrestler;
    if (w->flags_e9 & flags_e9::RingsideAlly)
        return 0;
    if ((g_cur_buttons & btn::DPad) != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))  // d-pad per side
        return 0;
    w->slide_frames++;
    bool plus_one = false;
    if (g_cur_opponent->aux_timer != 0) {  // lh: aux_timer read signed
        u32 opp_flags = g_cur_opponent->flags78;
        if (!(opp_flags & flags78::ExchangeLastBlow) && (!(opp_flags & flags78::FinisherMode) ||
                                                          (g_cur_wrestler->flags_ee & (flags_ee::FinisherMode | flags_ee::FinisherTauntBoost)))) {
            Wrestler *self = g_cur_wrestler;
            s16 row = self->slide_frames;
            if (!(self->slide_frames < 5))
                row = 5;
            if ((u8)chance_check(mem_s16(0x8014D950 + 2 * (s32)row))) {  // s16 chance table at 0x8014D950
                s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, g_cur_opponent->move_num);
                wrestler_start_move(g_cur_wrestler, g_cur_opponent->slot, (s16)move);
                return 2;
            }
        }
        if (g_cur_opponent->aux_timer != 0)
            plus_one = true;
    }
    if (!plus_one && (g_cur_opponent->flags78 & flags78::ExchangeLastBlow))
        plus_one = true;
    if (plus_one) {
        Wrestler *other = g_cur_opponent;
        wrestler_start_move(g_cur_wrestler, other->slot, (s16)(other->move_num + 1));
        return 1;
    }
    s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, (s16)(g_cur_opponent->move_num - 2));
    wrestler_start_move(g_cur_wrestler, g_cur_opponent->slot, (s16)move);
    return 2;
}

// N64 0x8010A518: the defender's reversal try in a grapple strike exchange.
// - Clears the low four bits of flags_f0.
// - Then, against an opponent move other than 70 / 72 with its move record's +0x1C bit 0x01, the wrestler's
//   flags_e9 0x01 clear, and (the opponent's flags_ee 0x04 clear or the wrestler's set): when the held d-pad
//   (left read as right) matches the opponent's side (+0x61) and a 50% chance passes, flags_f0 0x02 and the
//   move move_anim_offset (opponent, w, 0) gives, against the opponent's slot.
// Takes the context block.
void grapple_strikes_defender_reverse(u32 ctx) {
    (void)ctx;  // ctx +0x01 / +0x08 / +0x0C / +0x1C are g_cur_opp_slot / g_cur_wrestler / g_cur_opponent /
                // g_cur_buttons
    g_cur_wrestler->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
    Wrestler *o = g_cur_opponent;
    s16 move_num = o->move_num;
    if (!(move_num != 0x46 && move_num != 0x48))
        return;
    if (!(mem_u32(o->move + 0x1C) & 0x1))
        return;
    Wrestler *w = g_cur_wrestler;
    if (w->flags_e9 & flags_e9::RingsideAlly)
        return;
    if ((o->flags_ee & flags_ee::FinisherMode) && !(w->flags_ee & flags_ee::FinisherMode))
        return;
    u16 held = g_cur_buttons;
    u16 dpad = held & btn::DPad;
    if (held & btn::DLeft)
        dpad = (u16)((held & (btn::DUp | btn::DDown | btn::DRight)) | btn::DRight);
    if (dpad != mem_u16(A_EXCHANGE_GUARD_DPAD + 2 * (s32)o->strike_side))  // d-pad per side
        return;
    if (!(u8)chance_check(500))
        return;
    g_cur_wrestler->flags_f0 |= flags_f0::MoveReversal;
    s32 move = move_anim_offset(g_cur_opponent, g_cur_wrestler, 0);
    wrestler_start_move(g_cur_wrestler, g_cur_opp_slot, (s16)move);
}

// N64 0x8010A6BC: the wrestler's side of grapple_strikes_defender_reverse's answer.
// - For its own move other than 70 / 72 with the move record's +0x1C bit 0x01, (flags78 0x01 clear or the
//   opponent's flags_ee 0x04) and the opponent's flags_f0 0x06:
//   - with flags78 0x80 the opponent gets move 85 (flags78 0x04) or 84 against the opponent's slot and
//     counts stats 0;
//   - else it gets the move move_anim_offset (w, opponent, 0) against the wrestler's slot;
//   - returns 1.
// - Otherwise clears the low four bits of the opponent's flags_f0 and returns 0.
// Takes the context block.
s32 grapple_strikes_check_reversal(u32 ctx) {
    (void)ctx;  // ctx +0x00 / +0x01 / +0x08 / +0x0C are g_cur_slot / g_cur_opp_slot / g_cur_wrestler /
                // g_cur_opponent
    Wrestler *w = g_cur_wrestler;
    s16 move_num = w->move_num;
    if (move_num != 0x46 && move_num != 0x48 && (mem_u32(w->move + 0x1C) & 0x1)) {
        u32 flags = w->flags78;
        if (!(flags & flags78::FinisherMode) || (g_cur_opponent->flags_ee & flags_ee::FinisherMode)) {
            Wrestler *o = g_cur_opponent;
            if (o->flags_f0 & (flags_f0::MoveReversal | flags_f0::LockupReversal)) {
                if (flags & flags78::Rear) {
                    wrestler_start_move(o, g_cur_opp_slot, (flags & flags78::Strong) ? 85 : 84);
                    stats_slot_count(g_cur_opponent, 0);
                    return 1;
                }
                s32 move = move_anim_offset(w, o, 0);
                wrestler_start_move(g_cur_opponent, g_cur_slot, (s16)move);
                return 1;
            }
        }
    }
    g_cur_opponent->flags_f0 &= (u8)~(flags_f0::ReversalPlayed | flags_f0::MoveReversal | flags_f0::LockupReversal | flags_f0::ReversalTried);
    return 0;
}

// N64 0x8010A7BC: in states 0x5A / 0x5E, the wrestler in `slot`'s aux_timer (read as an s16); otherwise -1.
s16 grapple_strikes_blows_left(s16 slot) {
    // the original does not check the slot
    if ((u32)(s32)slot >= 4) WM_UNDECOMPILED("slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    s16 state_id = w->state;
    if (state_id == state::StrikeExchangeAttacker || state_id == state::TackleStrikeExchangeAttacker)
        return w->aux_timer;  // lh: read signed
    return -1;
}

// N64 0x8010A81C: in states 0x5B / 0x5F / 0x63, the wrestler in `slot`'s slide_frames; otherwise 0.
s16 strikes_defender_guard_count(s16 slot) {
    // the original does not check the slot
    if ((u32)(s32)slot >= 4) WM_UNDECOMPILED("slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    s16 state_id = w->state;
    if (state_id == state::StrikeExchangeDefender || state_id == state::TackleStrikeExchangeDefender ||
        state_id == state::MountDefender)
        return w->slide_frames;
    return 0;
}

// N64 0x8010AB48: sets the CPU AI's mode as ai_set_mode does (mode, step 0, timer 0, the opponent's state
// noted, where bits 0x03 cleared), then sets bit 0x01 of its own flags88.
void ai_set_mode_now(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    block->mode = mode;
    block->step = 0;
    block->timer = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;  // lhu, sh
    block->flags = (u16)(block->flags & 0xFFFC);
    g_ai_self->flags88 = (u16)(g_ai_self->flags88 | flags88::RunAgain);
}

// N64 0x8010AB90: sets the CPU AI's mode as ai_set_mode does, but only when it is not already that mode.
void ai_set_mode_if_new(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    if (block->mode == mode)
        return;
    block->mode = mode;
    block->step = 0;
    block->timer = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;  // lhu, sh
}

// N64 0x8010B208: a weighted pick from a table in RDRAM of {s16 threshold, s16 value} pairs ended by a
// threshold of -1: draws rand_pool_next and returns the value of the first entry whose threshold is not
// below the roll; 0 when the roll passes every entry.
s16 ai_pick_dpad(u32 table) {
    s16 roll = (s16)rand_pool_next();
    while (mem_s16(table) != -1) {
        if (!(mem_s16(table) < roll))
            return mem_s16(table + 2);
        table += 4;
    }
    return 0;
}

// N64 0x8010B280: a standing CPU's ring decision when nothing else was chosen.
// - Only while standing (state 1).
// - With flags_e9 0x01 and its opponent byte not its partner byte: farther than 200 from the opponent it
//   switches its opponent (+0x41B) to the partner byte (+0x41D) and stops. Otherwise, with the A_AI_PARTNER
//   record in state 27 or flags_ee 0x20, or the A_AI_REC_4 record with flags_ee 0x20: ai_stick_taunt, stop.
// - Then, outside the ring (flags40 0x20): at z 528 or more, mode 63; else slot 2 goes to mode 64 when its
//   zone is below 2, any other slot when its zone is 2 or more.
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    if (self->flags_e9 & flags_e9::RingsideAlly) {
        s8 partner_slot = self->partner;  // lb +0x41D
        if (self->opponent != partner_slot && (f64)g_ai_cur_block->dist > 200.0) {
            self->opponent = partner_slot;  // sb +0x41B
            return;
        }
        // A_AI_PARTNER / A_AI_REC_4: N64 pointers to wrestler records (no host mirrors yet).
        const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u];
        if (partner->state == state::Taunt || (partner->flags_ee & flags_ee::HitFlash) ||
            (partner_opp->flags_ee & flags_ee::HitFlash)) {
            ai_stick_taunt();
            return;
        }
    }
    self = g_ai_self;
    if (!(self->flags40 & flags40::OnFloor))
        return;
    // A_AI_SELF_POINT + 8: the CPU's perceived z (RDRAM).
    if (528.0 <= (f64)mem_f32(A_AI_SELF_POINT + 8)) {
        ai_set_mode(ai_mode::WalkDownTheRing);  // inlined in the asm: mode, step, timer, opp_state, where &= 0xFFFC
        return;
    }
    if (self->slot == 2) {
        if (!(g_ai_cur_block->zone_self < 2))
            return;
    } else {
        if (g_ai_cur_block->zone_self < 2)
            return;
    }
    ai_set_mode(ai_mode::WalkToRingCentre);  // inlined in the asm
}

// N64 0x8010CDD4: picks an entry from one of two RDRAM tables of {s16 move, s16 result} (kind 0:
// 0x8014DBE4, kind 1: 0x8014DC00), returning the result.
// - With flags_ee 0x04: with the slot's byte at 0x8016EEE8 set, 12 when its 0x8016ECCA value is 102; without
//   it, 12 when its attrs record's word +0x38 has bit 0x10.
// - The count: 7 entries when the CPU's distance to the side it faces the opponent across (230 minus / plus
//   its perceived x or z) is under 210, else 3.
// - With the 0x8016EEE8 byte set: the first of those entries whose move is the slot's 0x8016ECCA value.
// - In a match type and rules with bit 0x400, an 85% roll with 7 entries: a 50% roll, 101 or 102.
// - A 40% roll: the first entry whose move record (0x8009FDDC + 0x4480 x slot + 32 x move) has 0x8000.
// - Otherwise a random entry of the count.
s16 ai_partner_mode(s32 kind) {
    Wrestler *self = g_ai_self;
    if (self->flags_ee & flags_ee::FinisherMode) {
        s8 slot = self->slot;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0) {  // the weak-opponent byte (No Mercy 0x8016B718)
            // ? the slot's s16 at 0x8016ECCA (A_SLOT_ROSTER + 8)
            if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot) == 102)
                return 12;
        } else if (mem_u32(self->attrs + 56) & 0x10) {
            return 12;
        }
    }
    // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 side = ((s32)(s16)dir8_to(&self_point, &opp_point) / 2) ^ 2;
    // the original leaves f20 unset for a side outside 0-3; dir8_to returns 0-7 (& 7), so it cannot happen
    f32 room = 0.0f;
    switch (side) {
    case 0: room = (f32)(230.0 - (f64)self_point.z); break;
    case 1: room = (f32)(230.0 - (f64)self_point.x); break;
    case 2: room = (f32)((f64)self_point.z + 230.0); break;
    case 3: room = (f32)((f64)self_point.x + 230.0); break;
    }
    s32 count = ((f64)room < 210.0) ? 7 : 3;
    s8 kind_byte = (s8)kind;
    // the original leaves s1 (the table) unset for a kind other than 0 / 1; its one caller
    // (ai_mode_9_partner_decide, 0x8010CD88) passes only 0 or 1
    u32 table = 0;
    if (kind_byte == 0)
        table = 0x8014DBE4;
    if (kind_byte == 1)
        table = 0x8014DC00;
    s8 slot = g_ai_self->slot;
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0 && count != 0) {
        s16 roster = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);
        for (s8 i = 0; i < count; i++) {
            u32 entry = table + 4u * (u32)(s32)i;
            if (roster == mem_s16(entry))
                return mem_s16(entry + 2);
        }
    }
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) && (s8)chance_check(850) != 0 &&
        count == 7) {
        if ((s8)chance_check(500) != 0)
            return 101;
        return 102;
    }
    if ((s8)chance_check(400) != 0 && count != 0) {
        s8 own_slot = g_ai_self->slot;
        u32 moves = A_MOVESET_FLAGS + 0x4480u * (u32)(s32)own_slot;  // ? the slot's move records, 32 bytes a move
        for (s8 i = 0; i < count; i++) {
            u32 entry = table + 4u * (u32)(s32)i;
            if (mem_u32(moves + 32u * (u32)(s32)mem_s16(entry)) & 0x8000)
                return mem_s16(entry + 2);
        }
    }
    s32 roll = (s16)rand_pool_next();
    u32 entry = table + 4u * (u32)WM_REM(roll, count);
    return mem_s16(entry + 2);
}

// N64 0x8010DAB8: whether the CPU should not use a move against a lying opponent.
// - With the opponent's flags40 0x200 set, picks a move from the s16 table at 0x8014DC1C by whether the CPU
//   faces the opponent's facing within 1024, the opponent's flags8a 0x01 and flags40 0x400.
// - Returns 1 when the slot's move record has bit 0x200, else whether the move's animation maps to 2507 in
//   the table at 0x80168440.
// - 0 without flags40 0x200.
s32 ai_ground_move_needs_pickup() {
    Wrestler *o = g_ai_opp;
    if (!(o->flags40 & flags40::Down))
        return 0;
    s32 near = abs_i(angle_diff(g_ai_cur_block->angle, o->facing)) < 1024;
    o = g_ai_opp;
    u32 table_index;
    if (o->flags8a & flags8a::FaceDown) {
        if (near)
            table_index = ((o->flags40 & flags40::Sitting) ? 7u : 0u) | 3u;
        else
            table_index = ((o->flags40 & flags40::Sitting) ? 5u : 0u) | 1u;
    } else {
        if (near)
            table_index = (u32)(o->flags40 >> 8) & 4u;
        else
            table_index = ((o->flags40 & flags40::Sitting) ? 6u : 0u) | 2u;
    }
    s16 move = mem_s16(0x8014DC1C + 2u * table_index);
    s8 slot = g_ai_self->slot;
    // ? the slot's move records at 0x8009FDDC (0x4480 bytes a slot, 32 a move)
    if (mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)slot + 32u * (u32)(s32)move) & 0x200)
        return 1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)(s32)slot + 2u * (u32)(s32)move);
    // ? an s16 table at 0x80168440 by animation (No Mercy A_STYLE_ANIMS)
    return (s32)mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 0x23A6;
}

// N64 0x8010E6F0: one step of a CPU's press sequence, by its AI block flag bits (+0x64 where, +0x66): queues
// a direction (the tables at 0x8014E630 / 0x8014E640, with bit 0x04) or 0xC000 into pending, or 80 into
// stick_pending, and advances the step; or presses 0x20 and sets step 3; or sets mode 18. Returns 1 when it
// did something, 0 otherwise.
// - Nothing with flags78 0x600, with +0x66 0x08 unless flags_ee 0x04, or without where 0x10.
// - +0x66 0x800: not with flags78 0x180, and only when the opponent's attrs word +0x30 has 0x1000. With
//   +0x66 0x08 (needs flags_ee 0x04), +0x66 0x2000 (needs flags78 0x04) or neither (needs no flags78 0x04): the
//   direction from ai_lockup_dir_move.
// - +0x66 0x1000: with flags78 0x100: without +0x66 0x08 mode 18; with it (flags78 0x05 both set) the slot's
//   0x8016ECCA value: 138 / 128 (flags78 0x80 set / clear) stick 80, 139 / 129 0xC000. Without flags78 0x100
//   (and none of 0x680 / 0x04): a random entry of 0x8014E640.
// - +0x66 0x08 (flags78 0x105 == 0x05): with +0x66 0x10, without flags78 0x80 the 0x20 press; with it 82
//   (flags78 0x02) / 81 stick 80, 83 0xC000. Without +0x66 0x10 (and no flags78 0x80): 71 (flags78 0x02) / 70
//   stick 80, 72 0xC000.
// - Otherwise (+0x66 0x2000 needs flags78 0x04, else no flags78 0x04): with +0x66 0x10 the 0x20 press unless
//   flags78 0x80 (mode 18); without it mode 18 unless flags78 0x80.
s8 ai_lockup_special() {
    Wrestler *self = g_ai_self;
    if (self->flags78 & flags78::AcrossRopes)
        return 0;
    if ((g_ai_cur_block->target_bits & target_bits::NeedsFinisherMode) && !(self->flags_ee & flags_ee::FinisherMode))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    u16 bits = block->target_bits;
    if (bits & 0x800) {
        self = g_ai_self;
        u32 flags = self->flags78;
        if (flags & (flags78::Rear | flags78::CornerSlumped))
            return 0;
        // the opponent's attrs record (RDRAM), word +0x30
        if (!(mem_u32(g_ai_opp->attrs + 48) & 0x1000))
            return 0;
        if (bits & target_bits::NeedsFinisherMode) {
            if (!(self->flags_ee & flags_ee::FinisherMode))
                return 0;
        } else if (bits & target_bits::StrongGrapple) {
            if (!(flags & flags78::Strong))
                return 0;
        } else {
            if (flags & flags78::Strong)
                return 0;
        }
        s8 dir = ai_lockup_dir_move();
        block = g_ai_cur_block;
        u16 press = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)dir) | btn::CDown);  // ? a u16 table by direction
        u16 step = block->step;
        block->pending = press;
        block->step = (u16)(step + 1);
        return 1;
    }
    if (bits & target_bits::InCorner) {
        self = g_ai_self;
        u32 flags = self->flags78;
        if (flags & flags78::CornerSlumped) {
            if (!(bits & target_bits::NeedsFinisherMode))
                goto set_mode_18;
            if ((flags & (flags78::FinisherMode | flags78::Strong)) != (flags78::FinisherMode | flags78::Strong))
                return 0;
            // ? the slot's s16 at 0x8016ECCA (A_SLOT_ROSTER + 8)
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
            if (flags & flags78::Rear) {
                if (finisher == 138) {
                    block->stick_pending = 80;
                    goto step_up;
                }
                if (finisher != 139)
                    return 0;
                goto press_c000;
            } else {
                if (finisher == 128) {
                    block->stick_pending = 80;
                    goto step_up;
                }
                if (finisher != 129)
                    return 0;
                goto press_c000;
            }
        }
        if (flags & (flags78::Rear | flags78::AcrossRopes))
            return 0;
        if (flags & flags78::Strong)
            return 0;
        s16 roll = (s16)rand_pool_next();
        s16 pick = (s16)(roll % 4);
        block = g_ai_cur_block;
        u16 press = (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)pick) | btn::CDown);  // ? a u16 table of four
        u16 step = block->step;
        block->pending = press;
        block->step = (u16)(step + 1);
        return 1;
    }
    if (bits & target_bits::NeedsFinisherMode) {
        self = g_ai_self;
        u32 flags = self->flags78;
        if ((flags & (flags78::CornerSlumped | flags78::Strong | flags78::FinisherMode)) !=
            (flags78::FinisherMode | flags78::Strong))
            return 0;
        if (bits & target_bits::FromBehind) {
            if (!(flags & flags78::Rear))
                goto press_20;
            if (flags & flags78::FinisherTauntBoost) {
                if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot) == 82) {
                    block->stick_pending = 80;
                    goto step_up;
                }
            }
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
            if (finisher == 81)
                goto stick_80;
            if (finisher != 83)
                return 0;
            block = g_ai_cur_block;
            goto press_c000;
        } else {
            if (flags & flags78::Rear)
                return 0;
            if (flags & flags78::FinisherTauntBoost) {
                if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot) == 71) {
                    block->stick_pending = 80;
                    goto step_up;
                }
            }
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
            if (finisher == 70)
                goto stick_80;
            if (finisher != 72)
                return 0;
            block = g_ai_cur_block;
            goto press_c000;
        }
    }
    if (bits & target_bits::StrongGrapple) {
        if (!(g_ai_self->flags78 & flags78::Strong))
            return 0;
    } else {
        if (g_ai_self->flags78 & flags78::Strong)
            return 0;
    }
    block = g_ai_cur_block;
    if (block->target_bits & target_bits::FromBehind) {
        if (g_ai_self->flags78 & flags78::Rear)
            goto set_mode_18;
        goto press_20;
    }
    if (g_ai_self->flags78 & flags78::Rear)
        return 0;
    goto set_mode_18;

stick_80:
    g_ai_cur_block->stick_pending = 80;
step_up:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return 1;
press_c000: {
        u16 step = block->step;
        block->pending = (btn::A | btn::B);
        block->step = (u16)(step + 1);
        return 1;
    }
press_20:
    block->pressed = btn::L;
    block->held = btn::L;
    block->step = 3;
    return 1;
set_mode_18:
    ai_set_mode(ai_mode::LockupPressMove);  // inlined in the asm: mode, step, timer, opp_state, where &= 0xFFFC
    return 1;
}

// N64 0x8010EF1C: the side (0-3) the CPU should head for.
// - Notes the 8-way directions to up to two other wrestlers present (not itself or its opponent) that share
//   a flags40 bit 0xB8 with it.
// - Then takes the three sides listed for its own facing (the s8 x3 table at 0x8014DCD4):
//   - the first when it has more room than the second and third and no noted wrestler lies that way;
//   - else the second when it has more room than the third and no noted wrestler lies that way;
//   - else the third, or a random side when the third is -1.
s8 ai_lockup_dir_move() {
    s8 dirs[2];  // sp+16 / sp+17: the directions to the wrestlers found
    dirs[0] = -1;
    dirs[1] = -1;
    s8 found = 0;
    for (s8 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // No Mercy's roster_id: an empty slot
            continue;
        if (other->slot == g_ai_self->slot)
            continue;
        if (other->slot == g_ai_opp->slot)
            continue;
        if (!((g_ai_self->flags40 & other->flags40) & flags40::AnyPlace))
            continue;
        // A_AI_SELF_POINT: the CPU's perceived point (RDRAM), copied to a host temporary.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 rel[4];  // sp+24: dx, distance, dz, then the angle as an s32
        vec_xz_offset(&self_point, &other->point_120, rel);  // the return value is dropped
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+36
        s32 dir = angle_dir8(angle);
        dirs[found] = (s8)dir;
        found++;
        if (!(found < 2))
            break;
    }
    s8 facing_dir = (s8)angle_dir8(g_ai_self->facing);
    u32 row = 0x8014DCD4 + 3u * (u32)(s32)facing_dir;  // ? three sides per facing direction
    s8 side_a = mem_s8(row);
    u8 side_b = mem_u8(row + 1);
    u8 side_c = mem_u8(row + 2);
    f32 self_x = mem_f32(A_AI_SELF_POINT);
    f32 self_z = mem_f32(A_AI_SELF_POINT + 8);
    // f20 / f22 are left unset for a side outside 0-3; the table's first two columns are all 0-3 (ROM: rows
    // 2,1,3 / 3,2,-1 / 3,0,2 / 3,0,-1 / 0,1,3 / 1,0,-1 / 1,0,2 / 1,2,-1), so the 0 defaults are never used
    f32 room_a = 0.0f;
    switch (side_a) {
    case 0: room_a = (f32)(230.0 - (f64)self_z); break;
    case 1: room_a = (f32)(230.0 - (f64)self_x); break;
    case 2: room_a = (f32)((f64)self_z + 230.0); break;
    case 3: room_a = (f32)((f64)self_x + 230.0); break;
    }
    f32 room_b = 0.0f;
    switch ((s8)side_b) {
    case 0: room_b = (f32)(230.0 - (f64)self_z); break;
    case 1: room_b = (f32)(230.0 - (f64)self_x); break;
    case 2: room_b = (f32)((f64)self_z + 230.0); break;
    case 3: room_b = (f32)((f64)self_x + 230.0); break;
    }
    // ? the third side's room is 0, or, when the third side is -1 (every odd facing direction), f24, which
    // this function never sets: callee-saved and untouched by every caller up to match_main (lockup_choose,
    // ai_update, wrestler_tick, wrestlers_update_all, match_tick, 0x800E1BC0), so it is the main thread's
    // f24 at match_main's entry; unknown statically, written 0 here
    f32 f24_unset = 0.0f;  // ? f24: never set in this function
    f32 room_c = 0.0f;
    if ((s8)side_c == -1)
        room_c = f24_unset;  // ? mov.s f4, f24
    if (room_b < room_a && room_c < room_a) {
        s8 side = side_a;
        if (dirs[0] != side * 2 && dirs[1] != side * 2)
            return side;
    }
    if (room_c < room_b) {
        s8 side = (s8)side_b;
        if (dirs[0] != side * 2 && dirs[1] != side * 2)
            return side;
    }
    if ((s8)side_c != -1)
        return (s8)side_c;
    s16 roll = (s16)rand_pool_next();
    return (s8)(roll % 4);
}

// N64 0x8010F4D4: CPU AI check for a lock-up press move (mode 106) when flags78 0x80 is set.
// - Needs the CPU inside (flags40 0x08), not a match-type 0x100 match.
// - In a 0x200 (tag) match the partner must be inside and in state 1.
// - In a 0x10400 match some third wrestler (not the CPU, not its opponent, slot in use) must be in state 1,
//   inside, without flags_f1 0x01.
// - Then the CPU's spirit edge (ai_advantage(1)) must be 81 or more, neither the CPU nor the opponent may
//   have flags_ee 0x04, and a 150 per mille roll must pass.
// - Returns 1 when all hold, else 0.
s8 ai_lockup_whip_check() {
    if (!(g_ai_self->flags40 & flags40::InRing))
        return 0;
    u32 type = g_match_type;
    if (type & match_type::Singles)
        return 0;
    if (type & match_type::Tag) {
        // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
        Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        if (!(partner->flags40 & flags40::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s8 i = 0;
        for (; i < 4; i = (s8)(i + 1)) {
            Wrestler *rec = &g_wrestlers[i];
            // ? the record's +0x02 halfword (lh, in _unk01): -1 when the slot is unused
            if (rec->roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == o->slot)
                continue;
            s16 rec_state = rec->state;
            if (rec_state == state::RunIn)
                continue;
            if (rec->flags_f1 & flags_f1::NextEntrantPending)
                continue;
            if (rec_state != state::Standing)
                continue;
            if (rec->flags40 & flags40::InRing)
                break;
        }
        if (i == 4)
            return 0;
    }
    if (ai_advantage(1) < 81)
        return 0;
    if (g_ai_self->flags_ee & flags_ee::FinisherMode)
        return 0;
    if (g_ai_opp->flags_ee & flags_ee::FinisherMode)
        return 0;
    if ((s8)chance_check(150))
        return 1;
    return 0;
}

// N64 0x8010F6B4: CPU AI check for the second lock-up press move (mode 107), tried after
// ai_lockup_whip_check.
// - Not a match-type 0x100 match.
// - In a 0x200 (tag) match the partner must be inside (flags40 0x08) and in state 1, and its attrs record's
//   +0x34 word must have 0x100000 when the CPU is inside and 0x200000 when the CPU has flags40 0x20.
// - In a 0x10400 match some third wrestler (slot in use, not the CPU or its opponent) in state 1, inside,
//   without flags_f1 0x01, must have the same attrs bit (0x100000 while the CPU is inside, else 0x200000
//   while the CPU has flags40 0x20).
// - Then ai_advantage(2) must be 101 or more, neither the CPU nor the opponent may have flags_ee 0x04, and a
//   150 per mille roll must pass.
// - Returns 1 when all hold, else 0.
s8 ai_lockup_tag_check() {
    u32 type = g_match_type;
    if (type & match_type::Singles)
        return 0;
    if (type & match_type::Tag) {
        // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
        Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        if (!(partner->flags40 & flags40::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
        // attrs: an N64 pointer to the attribute record; +0x34 a flag word there.
        if ((g_ai_self->flags40 & flags40::InRing) && !(mem_u32(partner->attrs + 0x34) & 0x100000))
            return 0;
        if (g_ai_self->flags40 & flags40::OnFloor) {
            partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];  // reloaded
            if (!(mem_u32(partner->attrs + 0x34) & 0x200000))
                return 0;
        }
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s8 i = 0;
        for (; i < 4; i = (s8)(i + 1)) {
            Wrestler *rec = &g_wrestlers[i];
            // ? the record's +0x02 halfword (lh, in _unk01): -1 when the slot is unused
            if (rec->roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == o->slot)
                continue;
            s16 rec_state = rec->state;
            if (rec_state == state::RunIn)
                continue;
            if (rec->flags_f1 & flags_f1::NextEntrantPending)
                continue;
            if (rec_state != state::Standing)
                continue;
            if (!(rec->flags40 & flags40::InRing))
                continue;
            u16 self_location = self->flags40;
            if ((self_location & flags40::InRing) && (mem_u32(rec->attrs + 0x34) & 0x100000))
                break;
            if ((self_location & flags40::OnFloor) && (mem_u32(rec->attrs + 0x34) & 0x200000))
                break;
        }
        if (i == 4)
            return 0;
    }
    if (ai_advantage(2) < 101)
        return 0;
    if (g_ai_self->flags_ee & flags_ee::FinisherMode)
        return 0;
    if (g_ai_opp->flags_ee & flags_ee::FinisherMode)
        return 0;
    if ((s8)chance_check(150))
        return 1;
    return 0;
}

// N64 0x8010F930: the CPU's edge for the lock-up press checks: (base + own spirit / 2) less (opponent's health
// + opponent's spirit / 4), halved, from the AI block's perceived values. base is 200 for kind 1, 300 for
// kind 2.
s16 ai_advantage(s8 kind) {
    s32 base = 0;  // ? the original leaves the base (a2) unset for any kind but 1 / 2; both callers pass 1 or 2
    if (kind == 1)
        base = 200;
    if (kind == 2)
        base = 300;
    AiBlock *block = g_ai_cur_block;
    s32 own = base + (s16)block->spirit / 2;
    s32 theirs = (s32)(u16)block->opp_health + (s16)block->opp_spirit / 4;  // opp_health read lhu
    s32 diff = (s32)(s16)own - (s32)(s16)theirs;
    return (s16)(diff / 2);
}

// N64 0x80112078: the wait for a late L (AI mode 34): against an opponent in its grapple attempt (state 83)
// that passes a skill roll, the opponent's +0x430 frame less his animation frame less 1, not below 0; else 0.
s16 ai_evade_timer() {
    s32 wait = 0;
    if (g_ai_opp->state == state::GrappleAttempt) {
        if ((s8)chance_check(g_ai_cur_block->skill)) {
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? 0 : frames_left;
        }
    }
    return (s16)wait;
}

// N64 0x80112814: the wait for AI mode 39's block: when the opponent's situation (sit_opp) is 6, 22, 178 or 17
// and a skill roll passes, the opponent's +0x430 frame less his animation frame less 1, not below 0; else 0.
s16 ai_block_timer() {
    AiBlock *block = g_ai_cur_block;
    s32 wait = 0;
    s16 situation = block->sit_opp;
    if (situation == 6 || situation == 22 || situation == 178 || situation == 17) {
        if ((s8)chance_check(block->skill)) {
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? 0 : frames_left;
        }
    }
    return (s16)wait;
}

// N64 0x80114470: AI mode 54's way out to an opponent outside, for a CPU whose attrs record has +0x34 bit 0x04:
// a sub-step switch on the block's timer (+0x04). Returns 0 to end the mode, 1 to go on.
// - timer 0: of the two ring corners next to the opponent's zone (zone_opp + 1, wrapping 4 to 0, and
//   zone_opp ^ 2; corners at 0x8014E5B0), measures from each the distance to its side point toward the
//   opponent's point; holds that corner's d-pad bits (0x8014E640) with C-down (0x04): the first corner when the
//   second's distance is smaller, else the second. timer 1.
// - timer 1: CPU state 3 (run): timer 2; state 4 (run_rebound): timer 3; else 0.
// - timer 2: state 3: go on; state 1 or 51: step + 1; state 4: timer 3; else 0.
// - timer 3: state 3: presses 0x0F00; state 4: go on; else 0.
// - Any other timer: 1.
u8 ai_go_outside_steps() {
    AiBlock *block = g_ai_cur_block;
    s16 timer = block->timer;
    switch (timer) {
    case 0: {
        // The first corner: zone_opp's low byte (lbu +0x2D) + 1, 4 wrapping to 0.
        s8 first = (s8)(u8)((u8)block->zone_opp + 1);
        if (first == 4)
            first = 0;
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 corner;  // sp+32
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; vec_xz_offset reads only x and z
        f32 rel[4];       // sp+16: dx, xz distance, dz, then the angle as an s32
        Vec3 side;        // sp+16 again in the original (side_point writes over rel)
        s32 angle;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)first);  // the ring corners, (x, z) f32 pairs
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)first);
        vec_xz_offset(&corner, &opp_point, rel);
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        side_point(&corner, angle, &side);
        f32 first_dist = vec_xz_offset(&corner, &side, nullptr);
        // The second corner: zone_opp's low byte ^ 2 (re-read).
        s8 second = (s8)(u8)((u8)g_ai_cur_block->zone_opp ^ 2);
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)second);
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)second);
        vec_xz_offset(&corner, &opp_point, rel);
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        side_point(&corner, angle, &side);
        f32 second_dist = vec_xz_offset(&corner, &side, nullptr);
        s8 pick = second;
        if (second_dist < first_dist)
            pick = first;
        // 0x8014E640: d-pad bits by corner (u16); the index is not range-checked by the original.
        u16 pad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)pick);
        g_ai_cur_block->held = (u16)(pad | btn::CDown);  // with C-down
        g_ai_cur_block->timer = (s16)(g_ai_cur_block->timer + 1);
        return 1;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            block->timer = 2;
            return 1;
        }
        if (self_state == state::RunningRopeRebound) {
            block->timer = 3;
            return 1;
        }
        return 0;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running)
            return 1;
        if (self_state == state::RunningRopeRebound) {
            block->timer = 3;
            return 1;
        }
        if (self_state == state::Standing || self_state == state::SettleAfterAnimation) {
            AiBlock *current = g_ai_cur_block;
            current->step = (u16)(current->step + 1);
            return 1;
        }
        return 0;
    }
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            block->pressed = btn::DPad;
            return 1;
        }
        if (self_state == state::RunningRopeRebound)
            return 1;
        return 0;
    }
    default:
        return 1;
    }
}

// N64 0x8011505C: whether the CPU's corner on quadrant `quad` is free.
// - 0 when another wrestler (slot in use, not the CPU) whose dir is `quad` is in state 24 at a step below 5,
//   or in state 10 / 28, or has frame_flags 0x08, or is in state 3 (run) with flags86 0x08.
// - Else 1.
s8 ai_runner_target(s16 quad) {
    Wrestler *self = g_ai_self;
    for (s8 i = 0; i < 4; i = (s8)(i + 1)) {
        Wrestler *rec = &g_wrestlers[i];
        // ? the record's +0x02 halfword (lh, in _unk01): -1 when the slot is unused
        if (rec->roster_id == -1)
            continue;
        if (rec->slot == self->slot)
            continue;
        if (rec->dir != quad)
            continue;
        if (rec->state == state::SlumpedInCorner && rec->state_step < 5)
            return 0;
        s16 rec_state = rec->state;
        if (rec_state == state::TurnbucklePerch)
            return 0;
        if (rec_state == state::CornerTaunt)
            return 0;
        if (rec->frame_flags & frame_flags::HeldUpsideDown)
            return 0;
        if (rec_state != state::Running)
            continue;
        if (rec->flags86 & flags86::ToCorner)
            return 0;
    }
    return 1;
}

// N64 0x801175D4: a wait in frames for a CPU outside the ring (used with AI mode's `frames` from 0x80158972):
// the room between the opponent and the ring side he faces from the CPU (230 - / + his x or z by the side
// dir8_to(self point, opp point) / 2 gives, 0..3) less 100, over the opponent's walk speed, truncated, plus
// 18, plus (460 - (the CPU's reach + 30)) over the same speed, truncated, less (frames + the CPU's list-block
// halfword at 0x8016EB4C).
s16 ai_counter_run_wait_frames(s8 frames) {
    // 0x8016EB4C + 120 x slot: a halfword of the slot's list block (next to its reach at 0x8016EB48).
    s32 base = (s32)frames + (s32)mem_u16(0x8016EB4C + 120u * (u32)(s32)g_ai_self->slot);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 angle = dir8_to(&self_point, &opp_point);
    s8 side = (s8)((s16)angle / 2);
    f32 room = 0.0f;  // ? the original leaves f20 (the caller's value) for any side but 0..3
    switch (side) {
    case 0:
        room = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT + 8));
        break;
    case 1:
        room = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT));
        break;
    case 2:
        room = (f32)((f64)mem_f32(A_AI_OPP_POINT + 8) + 230.0);
        break;
    case 3:
        room = (f32)((f64)mem_f32(A_AI_OPP_POINT) + 230.0);
        break;
    }
    f32 speed = walk_speed(g_ai_opp, nullptr, 2);
    f64 run_frames = ((f64)room - 100.0) / (f64)speed;
    // 0x8016EB48 + 120 x slot: the reach of the slot's list block (No Mercy's list block +0x68).
    f32 reach = (f32)((f64)mem_f32(A_AI_MOVE_REACH_13 + 120u * (u32)(s32)g_ai_self->slot) + 30.0);
    f32 back = (f32)(460.0 - (f64)reach);
    f32 back_frames = back / speed;
    s16 lead = (s16)((s32)run_frames + 18);
    s32 total = (s32)((f32)lead + back_frames);
    return (s16)(total - base);
}

// N64 0x8011964C: a chance (per mille) for AI mode's A press: the table value at 0x8014DD8C for the opponent's
// tier (strikes_defender_guard_count, capped at 5), scaled by the CPU's perceived health / 50 over the opponent's
// perceived health / 50 (each at least 1).
s32 ai_mode_99_a_chance() {
    s16 tier = strikes_defender_guard_count(g_ai_opp->slot);
    if (tier >= 6)
        tier = 5;
    AiBlock *block = g_ai_cur_block;
    s16 own = (s16)((s16)block->health / 50);
    if (own == 0)
        own = 1;
    s16 theirs = (s16)((s16)block->opp_health / 50);
    if (theirs == 0)
        theirs = 1;
    f32 ratio = (f32)own / (f32)theirs;
    // 0x8014DD8C: s16 chances by tier; a negative tier is not checked by the original.
    f32 chance = (f32)mem_s16(0x8014DD8C + 2u * (u32)(s32)tier) * ratio;
    return (s16)(s32)chance;
}

// N64 0x8011975C: a chance (per mille) for AI mode's ai_stick_taunt branch: (250 - the opponent's perceived
// health, capped at 250) / 25, scaled by the trait-39 factor (f32 table at 0x8014DD98), truncated, times 10.
s32 ai_mode_99_stick_chance() {
    AiBlock *block = g_ai_cur_block;
    u16 health = (u16)block->opp_health;
    if (!(block->opp_health < 251))
        health = 250;
    s16 left = (s16)(250 - (s32)health);
    s16 steps = (s16)(left / 25);
    // 0x8014DD98: f32 factors by trait 39; the index is not range-checked by the original.
    f32 factor = mem_f32(0x8014DD98 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_39));
    s16 scaled = (s16)(s32)((f32)steps * factor);
    return (s16)(scaled * 5 * 2);
}

// N64 0x80119804: pushes the CPU's stick for a taunt: a random direction from rand_pool_next % 4: up (0, 80),
// down (0, -80), right (80, 0) or left (-80, 0) into the AI block's stick_x / stick_y.
// No Mercy: ai_stick_taunt (0x8010A084). No 40% pick of a favourite taunt (the 0x8000 move flag scan of the
// four taunt moves): the direction is always random.
void ai_stick_taunt() {
    s16 roll = (s16)rand_pool_next();
    s16 pick = (s16)(roll % 4);
    switch (pick) {
    case 0:
        g_ai_cur_block->stick_x = 0;
        g_ai_cur_block->stick_y = 80;
        return;
    case 1:
        g_ai_cur_block->stick_x = 0;
        g_ai_cur_block->stick_y = -80;
        return;
    case 2:
        g_ai_cur_block->stick_x = 80;
        g_ai_cur_block->stick_y = 0;
        return;
    case 3:
        g_ai_cur_block->stick_x = -80;
        g_ai_cur_block->stick_y = 0;
        return;
    default:
        return;
    }
}

// N64 0x8011A5E4: a CPU AI test for a tag match (match type 0x200, not rule 0x40); 1 when all of these hold,
// else 0:
// - the opponent's ring quarter (quad_opp) is 0 for an opponent in slots 2-3, or 2 for one in slots 0-1;
// - the partner's flags40 has 0x10;
// - and so has the location of the opponent's own partner (slot ^ 1).
s32 ai_tag_corner_check() {
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    if ((u8)g_ai_opp->slot & 0x2) {
        if (g_ai_cur_block->quad_opp != 0)
            return 0;
    } else {
        if (g_ai_cur_block->quad_opp != 2)
            return 0;
    }
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    // The CPU's frame (0x800FA644) stores A_WRESTLERS + 1172 x partner slot here; the original does not check.
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_tag_corner_check: A_AI_PARTNER is not a wrestler record");
    const Wrestler *partner = &g_wrestlers[partner_index];
    if (!(partner->flags40 & flags40::OnApron))
        return 0;
    s32 opp_partner_slot = (s8)((u8)g_ai_opp->slot ^ 1);  // the opponent's partner's slot
    if ((u32)opp_partner_slot >= 4)
        WM_UNDECOMPILED("ai_tag_corner_check: opponent's slot ^ 1 out of range");  // the original does not check
    return (g_wrestlers[opp_partner_slot].flags40 & flags40::OnApron) ? 1 : 0;
}

// N64 0x8011C0F0: the worker of state 0x3D (pulling an opponent slumped in the corner out); takes the context
// block (0x801588F0).
// No Mercy: state_3A_pull_down (0x8010E5C8).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5893, or 5895 with the opponent's flags8a 0x01 (mode 2), the scripted placing against the
//   opponent, step 1; then on into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_3D_corner_pull_down_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (g_cur_opponent->flags8a & flags8a::FaceDown) ? 5895 : 5893, 2);  // ctx +0x0C
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C200: the worker of state 0x3F (setting an opponent slumped in the corner on the top turnbuckle);
// takes the context block.
// No Mercy: state_3C_place_up (0x8010E6D0).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5897, or 5899 with the opponent's flags8a 0x01 (mode 2), the scripted placing, step 1; then on
//   into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_3F_corner_place_on_top_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (g_cur_opponent->flags8a & flags8a::FaceDown) ? 5899 : 5897, 2);  // ctx +0x0C
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C298: the worker of state 0x41 (the flip from a front lock-up in the corner); takes the context
// block.
// No Mercy: state_3E_corner_hang_flip (0x8010E768). No difference found beyond the numbers.
// - Step 0: with the opponent's flags_f0 0x06 the flipped-into-the-corner animation 5910 (mode 3), replayed
//   each frame while it lasts; else the flip 5901 (mode 3), step 1 and the move's events (0) at once.
// - Step 1: the events (0).
void state_41_lockup_corner_hang_flip_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (g_cur_opponent->flags_f0 & (flags_f0::MoveReversal | flags_f0::LockupReversal)) {  // ctx +0x0C
            wrestler_set_anim(w, 5910, 3);
            return;
        }
        wrestler_set_anim(w, 5901, 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C460: the worker of state 0x43 (yanking an opponent down from the turnbuckle); takes the context
// block.
// No Mercy: state_40_yank_down (0x8010E928).
// - Inline here what No Mercy's small_pair_attacker does.
// - pair_scripted_place takes a third argument (0).
// - Step 0: 5904 (mode 2), the scripted placing, step 1; then on into step 1.
// - Step 1: pair_slide_step and the move's events (0).
void state_43_yank_down_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 5904, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);  // ctx +0x0C
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011C4E4: the worker of states 0x15 / 0x16 (running into a corner); takes the context block. The run
// into the corner (5841) turning to the side's angle over 5 frames; a press (one try, not against an opponent
// in flags_ee 0x04 unless itself in it) rolls chance_roll kind 3 to stay up.
// No Mercy: state_15_run_into_corner (0x800E6424).
// - Step 0: 5841 (mode 3); turn_step = the angle from facing to the side's angle (s32 table 0x8014E600 by
//   dir & 3) / 5; count_timer 0; step 1.
// - Step 1: the first 5 frames facing += turn_step. Without flags86 0x80, with its own flags_ee 0x04 or the
//   opponent's clear, and state_counter 0x01 clear: a press of 0xC030 sets 0x01, and 0x02 on chance_roll kind 3.
//   At the animation's end: with 0x02 step 3 and 5843 (state 0x15) / 5840; else step 2 and 5842 / 5839.
// - Step 2: at the end of the move's events (969) the time down (escape_time kind 4) and mash_count.
// - Step 3: the events (194).
void state_15_run_into_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 5841, 3);
        // 0x8014E600: s32 angles by side (No Mercy's A_SIDE_IN_ANGLES)
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(w->dir & 3)), w->facing);  // angle_diff
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 5;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 6)  // ? count_timer (u16) is tested as s16 here
            w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        if (!(w->flags86 & flags86::AfterHop) &&
            ((w->flags_ee & flags_ee::FinisherMode) || !(g_cur_opponent->flags_ee & flags_ee::FinisherMode))) {  // ctx +0x0C
            if (!(w->state_counter & 0x1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {  // ctx +0x1E
                w->state_counter |= 0x1;
                if ((u8)chance_roll(w, nullptr, 3))
                    w->state_counter |= 0x2;  // stays up
            }
        }
        if (w->anim_frames_left <= 0) {
            s32 anim;
            if (w->state_counter & 0x2) {
                w->state_step = 3;
                anim = (w->state == state::RunIntoCorner) ? 5843 : 5840;
            } else {
                anim = (w->state == state::RunIntoCorner) ? 5842 : 5839;
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 3);
        }
        return;
    case 2:
        if ((u8)move_event(ctx, 969)) {
            w->escape = escape_time(w, nullptr, 4);  // No Mercy escape_time
            mash_count(w, 0, 0);
        }
        return;
    case 3:
        move_event(ctx, 194);
        return;
    default:
        return;
    }
}

// N64 0x8011C714: the worker of state 0x17 (falling from a running knockout); takes the context block.
// No Mercy: state_16_run_knockout_fall (0x8010E9AC). No Mercy sets its animation every frame with no step;
// here it is set once at step 0 and the events run from step 1.
// - Step 0: 6344 (mode 3), step 1.
// - Step 1: the move's events (3018).
void state_17_run_knockout_fall_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 6344, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        move_event(ctx, 3018);
        return;
    default:
        return;
    }
}

// N64 0x8011C77C: the worker of state 0x18 (slumped in the corner after a run into it); takes the context block.
// Animations are one higher with flags8a 0x01.
// No Mercy: state_18_slumped_in_corner (0x8010E9E8).
// - Step 0: placed at corner dir (f32 x / z pairs 0x8014DF20 with flags8a 0x01, else 0x8014E5D0), 5877 / 5876
//   (mode 2), turning (341 a frame) to the corner's angle (s32 tables 0x8014E610 / 0x8014E620 by dir). Turned:
//   with flags8a 0x01 clear and flags86 0x40, 5886 and step 6; else 5879 / 5878 and step 1.
// - Step 1: frame_flags 0x01; at the animation's end the generic move 13 (wrestler_set_generic_move), apply_damage (w,
//   opponent, w) and wrestler_set_step(w, -1).
// - Step 2: the time down (escape_time kind 2), fall_chance 0, mash_count; step 3.
// - Step 3: placed again, facing set to the corner's angle, 5883 / 5882 (mode 0), fall_chance + 1; step 4.
// - Step 4: frame_flags 0x05; with the byte 0x8016ED2A 0x40 and end_flags 0x04, 5885 / 5884 (mode 2) and step 5;
//   else when recover_tick lets it up: with the input byte escape 0, otherwise 5885 / 5884 (mode 0) and step 5.
// - Step 5: frame_flags 0x03, kept in bounds (2.0), the events (0).
// - Step 6: flags8c 0x40, the slide (4.0), the events (512).
void state_18_slumped_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch ((u16)w->state_step) {  // the asm compares the s16 step unsigned (sltiu 7)
    case 0: {
        s32 anim;
        s32 angle;
        if (w->flags8a & flags8a::FaceDown) {
            // 0x8014DF20: f32 x / z by corner (No Mercy's corner_place, inline)
            w->pos.x = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir + 4);
            angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // corner angle table
            anim = 5877;
        } else {
            // 0x8014E5D0: f32 x / z by corner
            w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
            angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // corner angle table
            anim = 5876;
        }
        wrestler_set_anim(w, anim, 2);
        if (!(u8)wrestler_turn_toward(w, angle, 341, 0))
            return;
        if (!(w->flags8a & flags8a::FaceDown) && (w->flags86 & flags86::StrongWhip)) {
            wrestler_set_anim(w, 5886, 2);  // hit hard, stumbling out
            w->state_step = 6;
            return;
        }
        wrestler_set_anim(w, (w->flags8a & flags8a::FaceDown) ? 5879 : 5878, 2);
        w->state_step++;
        return;
    }
    case 1:
        w->frame_flags |= frame_flags::CornerSlumped;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 13);  // No Mercy wrestler_set_generic_move
        apply_damage(w, g_cur_opponent, w);  // ctx +0x0C
        wrestler_set_step(w, -1);  // -1: the next step
        return;
    case 2:
        w->escape = escape_time(w, nullptr, 2);  // No Mercy escape_time
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        s32 anim;
        if (w->flags8a & flags8a::FaceDown) {
            w->pos.x = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(0x8014DF20 + 8u * (u32)(s32)w->dir + 4);
            w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
            anim = 5883;
        } else {
            w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
            w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
            w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
            anim = 5882;
        }
        wrestler_set_anim(w, anim, 0);
        w->fall_chance++;
        w->state_step++;
        [[fallthrough]];
    }
    case 4:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpWaiting);
        // ? 0x8016ED2A: a flag byte (No Mercy tests g_match_flags[1] 0x40, match over, here)
        if ((mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            wrestler_set_anim(w, (w->flags8a & flags8a::FaceDown) ? 5885 : 5884, 2);
            w->state_step++;
            return;
        }
        if (!(u8)recover_tick(w, g_cur_pressed))  // ctx +0x1E
            return;
        if ((s16)g_cur_in_byte != 0) {  // ctx +0x24 (lh)
            w->escape = 0;
            return;
        }
        wrestler_set_anim(w, (w->flags8a & flags8a::FaceDown) ? 5885 : 5884, 0);
        w->state_step++;
        return;
    case 5:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpRising);
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 6:
        w->flags8c |= flags8c::CornerStumble;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8011CB24: the worker of state 0x19 (stopping and turning from a run); takes the context block.
// No Mercy: state_19_turning_in_corner (0x8010EC90). corner_place is inline (only the x / z, from 0x8014E5D0).
// - Step 0: placed at corner dir (f32 x / z pairs 0x8014E5D0), 5881 (mode 0), turning (341 a frame) to the
//   angle of the s32 table 0x8014E610 by dir; turned, step 1.
// - Step 1: the move's events (195).
void state_19_turning_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir + 4);
        wrestler_set_anim(w, 5881, 0);
        if ((u8)wrestler_turn_toward(w, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir), 341, 0))
            w->state_step++;
        return;
    case 1:
        move_event(ctx, 195);
        return;
    default:
        return;
    }
}

// N64 0x8011CD90: a run's worker, given the handler context block (0x801588F0): starts the run (run_start
// writes the slot's run angle at 0x801589B0 + 4 x slot), turns into it, runs, and handles the rope / apron
// ends. The running bit (+0x40 0x800) and tag_reach_flags_update every frame.
// - Step 0: run_start fails: on the apron (+0x40 0x10) 5649 (mode 2) unless already 5684 / 5649;
//   0x800F4EC0(w, 1) and +0x40 0x01 cleared. Else run_counter -1; flags86 0x2000 (at the ropes already):
//   state 4 and step 5. Else +0x80 = the run angle, anim_pick 4 (mode 2 on the apron, else 3), turn_step =
//   the turn to the run angle / anim_frames_left, step 1, and on into step 1.
// - Step 1: flags86 0x8000. With the animation over: facing = the run angle; on the apron anim_pick 5
//   (mode 0), the step vector moved and keep_in_bounds_self; else flags88 0x01; then step 2. Otherwise
//   in the ring or on the floor the turn goes on; run_step (0), then 0x8011E864 with the run angle
//   (turn_step = the run angle when it takes over).
// - Step 2: stand_flags_update -> step 3. Else anim_pick 5 (mode 0 on the apron, else 1); with flags86
//   0x08 (into a corner) the facing to the corner and a new step vector; run_step (1); 0x8011E864 with
//   the facing; run_inputs (0x8014BC98 when it acted and the state is not 8); flags_f0 0x02 -> step 3.
// - Step 3: slide 4, keep_in_bounds_self, anim_pick 6 (mode 1 off the apron, else 0), run_attack_input,
//   else move_event (0).
// - Step 4: 5721 (mode 3), step 5. Step 5: the step vector, slide 4, keep_in_bounds_self (mask 34);
//   frame 11 without L held: 5722 (mode 1) and step 6; at the animation's end step 2.
// - Step 6: slide 4, keep_in_bounds_self (mask 34), move_event (0).
void state_03_running_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->flags40 |= flags40::Running;  // running
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        // 0x801589B0: the slots' run angles (u32 each), written by run_start
        if (!(s8)run_start(ctx, 0x801589B0u + 4u * (u32)(s32)g_cur_slot)) {
            if ((w->flags40 & flags40::OnApron) && w->anim_id != 5684 && w->anim_id != 5649)  // on the apron
                wrestler_set_anim(w, 5649, 2);
            wrestler_set_state(w, state::Standing);
            w->flags40 &= (u16)~flags40::Busy;
            return;
        }
        w->run_counter = -1;
        if (w->flags86 & flags86::StartAtRopes) {  // starts at the ropes
            wrestler_set_state_now(w, state::RunningRopeRebound);
            w->state_step = 5;
            return;
        }
        s32 mode = (w->flags40 & flags40::OnApron) ? 2 : 3;  // apron : (2 | 1)
        w->run_dir_copy = (s32)(mem_u32(0x801589B0u + 4u * (u32)(s32)g_cur_slot));  // the run angle
        s16 anim = anim_pick(ctx, 4, 0);
        wrestler_set_anim(w, anim, mode);
        s32 turn = angle_diff(mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot), w->facing);
        w->turn_step = WM_DIV(turn, (s32)w->anim_frames_left);  // the original traps on 0 frames left
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        w->flags86 |= flags86::StartupTurn;
        if (w->anim_frames_left <= 0) {
            w->facing = mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot);  // the run angle
            if (w->flags40 & flags40::OnApron) {  // on the apron
                s16 anim = anim_pick(ctx, 5, 0);
                wrestler_set_anim(w, anim, 0);
                wrestler_translate_xz(w, &w->step_vec);
                keep_in_bounds_self(w, 1.0f, 0, 2);
            } else {
                w->flags88 |= flags88::RunAgain;
            }
            w->state_step++;
            return;
        }
        if (w->flags40 & (flags40::InRing | flags40::OnFloor))  // in the ring or on the floor: keep turning
            w->facing = angle_add(w->facing, w->turn_step);
        if ((s8)run_step(ctx, 0))
            return;
        if ((s8)run_exit_check(ctx, mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot)))
            w->turn_step = mem_s32(0x801589B0u + 4u * (u32)(s32)g_cur_slot);
        return;
    case 2: {
        if ((s8)stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        s16 anim;
        if (w->flags40 & flags40::OnApron) {  // on the apron
            anim = anim_pick(ctx, 5, 0);
            wrestler_set_anim(w, anim, 0);
        } else {
            anim = anim_pick(ctx, 5, 0);
            wrestler_set_anim(w, anim, 1);
        }
        if (w->flags86 & flags86::ToCorner) {  // into a corner
            w->facing = angle_to_corner(w, w->dir);
            f32 speed = walk_speed(w, nullptr, 2);
            vec_from_angle(w->facing, speed, &w->step_vec);
        }
        if ((s8)run_step(ctx, 1))
            return;
        if ((s8)run_exit_check(ctx, w->facing)) {
            w->turn_step = w->facing;
            return;
        }
        // ? the asm also loads ctx +0x30 (the distance to the opponent) into a1; run_inputs reads it itself
        if ((s8)run_inputs(ctx) && w->state != state::RunningWeaponStrike)
            weapon_release(w);
        if (w->flags_f0 & 0x2)
            w->state_step++;
        return;
    }
    case 3: {
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        s32 mode = (w->flags40 & flags40::OnApron) == 0;  // 1 off the apron
        s16 anim = anim_pick(ctx, 6, 0);
        wrestler_set_anim(w, anim, mode);
        if ((s8)run_attack_input(ctx))
            return;
        move_event(ctx, 0);
        return;
    }
    case 4:
        wrestler_set_anim(w, 5721, 3);
        w->state_step++;
        [[fallthrough]];
    case 5:
        wrestler_translate_xz(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        if (w->anim_frame == 11 && !(g_cur_buttons & btn::L)) {  // ctx +0x1C
            wrestler_set_anim(w, 5722, 1);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0)
            w->state_step = 2;
        return;
    case 6:
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011D2BC: the rope rebound's worker, given the handler context block (0x801588F0): off the ropes
// at the side in w->dir and back the other way, with a reversal-style press on the first rebound and a
// second rope run when the turn meets the ropes again. Every frame +0x41C = -1 and the running bit.
// - Step 0: 0x8014BC98, 5807 (mode 1), +0x1A (the rebound count) + 1, run_counter - 1, facing = the
//   side's angle (A_SIDE_ANGLES), step 1, and on into step 1.
// - Step 1: 0x8012E9DC(w, 65, 2048), rope_rebound_slide. Without flags_e9 0x01, with attrs +0x30 0x1000,
//   flags86 0x20 (whipped) and not 0x280, the first rebound, not both flags_ee 0x04, anim_frame below 3,
//   A / B / L / R pressed and chance_roll(w, 0, 3): stats 77, 0x800F6964; without A 5809 and step 3, with A
//   flags86 0x200. At the animation's end facing = the side's back angle (0x8014E600), 5808, step 2.
// - Step 2: rope_rebound_slide; at the end dir ^= 2, a new step vector, flags86 0x80 cleared; whipped
//   (flags86 0x20 without 0x200): two rebounds or more -> state 1, else state 3 step 2; otherwise flags86
//   = old & 0xFF5B | 3, run_counter kept at -1 or above, at 0 state 3 step 3, else state 3 step 2 (flags_f0
//   0x02 cleared).
// - Step 3: rope_rebound_slide; at the end 5810, facing the back angle, step 4. Step 4: rope_rebound_slide
//   and move_event (65).
// - Step 5: 5812 (mode 3), the step vector along the side's angle, count_timer 0, turn_step = the turn
//   to the back angle / 6, step 6. Step 6: count_timer + 1, the turn for the first 6 frames, the step,
//   keep_in_bounds_self; on the side's rope (0x8014E630 bits) 5811, facing the back angle, +0x1A + 1, step 7.
// - Step 7: 0x8012E9DC(w, 65, 2048); at the end dir ^= 2, a new step vector, flags_f0 0x02 cleared,
//   flags86 = & 0xFF7F | 3, state 3 step 2.
void state_04_running_rope_rebound_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->runner_slot = -1;
    w->flags40 |= flags40::Running;  // running
    switch (w->state_step) {
    case 0:
        weapon_release(w);
        wrestler_set_anim(w, 5807, 1);
        w->rebound_count++;  // the rebound count
        w->run_counter--;
        w->state_step++;
        w->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        [[fallthrough]];
    case 1:
        wrestlers_knock_off_apron(w, (flags40::Busy | flags40::AtCornerPost), hit_flags::OffApronByRunner);
        rope_rebound_slide(w);
        if (!(w->flags_e9 & flags_e9::RingsideAlly) && (mem_u32(w->attrs + 0x30) & 0x1000)) {
            u16 run_flags = w->flags86;
            if ((run_flags & flags86::Whipped) && !(run_flags & (flags86::AfterHop | flags86::RopeReversal)) && w->rebound_count == 1 &&
                (!(w->flags_ee & flags_ee::FinisherMode) || !(g_cur_opponent->flags_ee & flags_ee::FinisherMode)) &&  // ctx +0x0C
                w->anim_frame < 3 && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R)) &&  // A / B / L / R (ctx +0x1E)
                (s8)chance_roll(w, nullptr, 3)) {
                stats_slot_count(w, 77);
                stats_count_landed(w);
                if (!(g_cur_pressed & btn::A)) {
                    wrestler_set_anim(w, 5809, 1);
                    w->state_step = 3;
                    return;
                }
                w->flags86 |= flags86::RopeReversal;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        // 0x8014E600: the sides' back angles
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
        wrestler_set_anim(w, 5808, 1);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 0x2);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        u16 old_flags = w->flags86;
        w->flags86 = old_flags & (u16)~flags86::AfterHop;
        // ? the asm reads the word at +0x3C (state_counter : flags86); the mask covers flags86 only
        if ((w->flags86 & (flags86::Whipped | flags86::RopeReversal)) == flags86::Whipped) {  // whipped without 0x200
            if (w->rebound_count >= 2) {
                wrestler_set_state_now(w, state::Standing);
                return;
            }
        } else {
            w->flags86 = (u16)((old_flags & (u16)~(flags86::AtOpponent | flags86::Whipped | flags86::AfterHop)) | (flags86::Directed | flags86::ToSide));
            if (w->run_counter < 0)
                w->run_counter = -1;
            if (w->run_counter == 0) {
                wrestler_set_state_now(w, state::Running);
                w->state_step = 3;
                return;
            }
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->flags_f0 &= 0xFD;
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5810, 1);
        w->state_step++;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the side's back angle
        return;
    case 4:
        rope_rebound_slide(w);
        move_event(ctx, 65);
        return;
    case 5: {
        wrestler_set_anim(w, 5812, 3);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), speed, &w->step_vec);
        s32 turn = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing);
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = turn / 6;
    }
        [[fallthrough]];
    case 6: {
        w->count_timer++;
        if ((s16)w->count_timer < 7)  // lh after the increment
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate_xz(w, &w->step_vec);
        u32 bounds_hit = keep_in_bounds_self(w, 1.0f, 0, 2);
        if ((bounds_hit & 0xFFFF) == 0)
            return;
        // 0x8014E630: the sides' d-pad / bounds bits (u16)
        if (!((u32)mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & bounds_hit))
            return;
        wrestler_set_anim(w, 5811, 3);
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
        w->rebound_count++;
        w->state_step++;
        return;
    }
    case 7: {
        wrestlers_knock_off_apron(w, (flags40::Busy | flags40::AtCornerPost), hit_flags::OffApronByRunner);
        if (w->anim_frames_left > 0)
            return;
        w->dir = (s16)((u16)w->dir ^ 0x2);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, speed, &w->step_vec);
        w->flags_f0 &= 0xFD;
        w->flags86 = (u16)((w->flags86 & (u16)~flags86::AfterHop) | (flags86::Directed | flags86::ToSide));
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D7A8: a worker given the handler context block (0x801588F0): a stumble off the ropes or apron.
// keep_in_bounds_self (2.0, mask 0, 0xFFFFE) every frame.
// - Step 0: on the apron facing the zone's back angle (0x8014E600 by ring_zone) and 6581; with flags8a
//   0x02, 5728; else a 30% chance: then 50%: hit_flags 0x40000, strike_reaction_anim (mode 3), step 2;
//   or hit_flags 0x64000 and state 56. Without the 30%: 5728 with attrs +0x30 0x400, else 5727. The plain
//   animations (mode 3) go to step 1.
// - Step 1: slide 4; at the end state 1. Step 2: flags8a 0x2000, slide 4, move_event (512).
void state_05_hit_by_runner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    s32 anim;
    switch (w->state_step) {
    case 0:
        if (w->flags40 & flags40::OnApron) {  // on the apron
            anim = 6581;
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);  // the zone's back angle
        } else if (w->flags8a & flags8a::FromBehind) {
            anim = 5728;
        } else if ((s8)chance_check(300)) {
            if ((s8)chance_check(500)) {
                g_cur_wrestler->hit_flags = hit_flags::Reaction0;
                // ? a1 (the fallback) is whatever chance_check leaves; hit_flags 0x40000 always picks
                // strike_reaction_anim's own animation, so it is never used
                s16 reaction = strike_reaction_anim(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, reaction, 3);
                g_cur_wrestler->state_step = 2;
                return;
            }
            g_cur_wrestler->hit_flags = (hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0);
            wrestler_set_state_now(g_cur_wrestler, state::KnockedBack);
            return;
        } else {
            anim = (mem_u32(g_cur_wrestler->attrs + 0x30) & 0x400) ? 5728 : 5727;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        wrestler_slide(w, 4.0f);
        if (g_cur_wrestler->anim_frames_left <= 0)
            wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    case 2:
        w->flags8a |= flags8a::InMove;
        wrestler_slide(g_cur_wrestler, 4.0f);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8011D964: a worker given the handler context block (0x801588F0): step 0 sets move 208
// (0x800F653C with the slot), plays anim_style (w, 0) (mode 1), stats 0 and 0x800F6964; step 1
// keep_in_bounds_self (1.0, 0, 0xFFFFE) and move_event (0).
void state_06_running_r_button_move_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, 208);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        stats_slot_count(g_cur_wrestler, 0);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011E864: a running wrestler's rope / apron / turnbuckle exits, given the handler context block
// (0x801588F0) and the run angle; returns 1 when it changed the state. flags86 0x4000 is cleared first.
// - Match type 0x20000, in the ring, not whipped (flags86 0x20), C-right held: the side point along the
//   angle; 60 < its distance < 75: dir = that side, state 171.
// - flags86 0x28: 0. In the ring: C-up held and flags86 0x01: with match type 0x20000 the coordinate
//   across the side in dir within 158..173 (sides 0 / 1) or -173..-158 (2 / 3): state 121; without it
//   185..200 / -200..-185: flags86 0x4000, 0x8014BC98, state 158. Then (match type without 0x20000) C-down
//   held, 0x8012D588, the opponent on the apron or floor, the side point's distance 80..95: state 158.
// - On the floor: C-up held, illegal_check or match type 0x200, flags86 0x01 without 0x10, facing the ring
//   zone's opposite side (dir), 280 < |the coordinate across| < 335 and |the one along| < 230: flags86
//   0x4000, 0x8014BC98, state 159. Then C-down held and illegal_check: the side the wrestler is beside
//   (|along| < 230 and 280 < |across| < 335), within 682 of the angle (0x8014E600): dir = that side,
//   state 159.
s32 run_exit_check(u32 ctx, s32 angle) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    u16 old_flags = w->flags86;
    w->flags86 = old_flags & (u16)~flags86::RunToApron;
    f32 dist = 0.0f;  // f20 (callee-saved); every path that compares it sets it first
    if ((g_match_type & match_type::Cage) && (w->flags40 & flags40::InRing) && !(old_flags & flags86::Whipped) && (g_cur_buttons & btn::CRight)) {
        Vec3 point;
        s32 side = side_point(&w->point_120, angle, &point);
        dist = vec_xz_offset(&w->point_120, &point, nullptr);
        if (60.0 < (f64)dist && (f64)dist < 75.0) {
            w->dir = (s16)side;
            wrestler_set_state_now(w, state::CageClimbStart);
            return 1;
        }
    }
    u16 run_flags = w->flags86;
    if (run_flags & (flags86::Whipped | flags86::ToCorner))
        return 0;
    u16 location = w->flags40;
    if (location & flags40::InRing) {  // in the ring
        if ((g_cur_buttons & btn::CUp) && (run_flags & flags86::Directed)) {
            switch (w->dir) {
            case ring_side::Far: case ring_side::Near: dist = w->point_120.z; break;
            case ring_side::Right: case ring_side::Left: dist = w->point_120.x; break;
            default: break;
            }
            s32 dir = w->dir;
            bool at_edge = false;
            if (g_match_type & match_type::Cage) {
                if (dir >= 0) {
                    if (dir < 2)
                        at_edge = 158.0 <= (f64)dist && (f64)dist <= 173.0;
                    else if (dir < 4)
                        at_edge = (f64)dist <= -158.0 && -173.0 <= (f64)dist;
                }
                if (at_edge) {
                    wrestler_set_state_now(g_cur_wrestler, state::DropDown);
                    return 1;
                }
            } else {
                if (dir >= 0) {
                    if (dir < 2)
                        at_edge = 185.0 <= (f64)dist && (f64)dist <= 200.0;
                    else if (dir < 4)
                        at_edge = (f64)dist <= -185.0 && -200.0 <= (f64)dist;
                }
                if (at_edge) {
                    w->flags86 |= flags86::RunToApron;
                    weapon_release(w);
                    wrestler_set_state_now(w, state::ThroughRopesOutOfRing);
                    return 1;
                }
            }
        }
        if (g_match_type & match_type::Cage)
            return 0;
        if (!(g_cur_buttons & btn::CDown))
            return 0;
        if (!(s8)may_leave_ring(w))
            return 0;
        if (!(g_cur_opponent->flags40 & (flags40::OnApron | flags40::OnFloor)))  // the opponent on the apron or the floor (ctx +0x0C)
            return 0;
        Vec3 point;
        side_point(&w->point_120, angle, &point);
        f32 to_side = vec_xz_offset(&w->point_120, &point, nullptr);
        if (80.0 <= (f64)to_side && (f64)to_side <= 95.0) {
            wrestler_set_state_now(w, state::ThroughRopesOutOfRing);
            return 1;
        }
        return 0;
    }
    if (!(location & flags40::OnFloor))  // not on the floor
        return 0;
    if ((g_cur_buttons & btn::CUp) && ((s8)illegal_check(w) || (g_match_type & match_type::Tag))) {
        run_flags = w->flags86;
        if ((run_flags & flags86::Directed) && !(run_flags & flags86::OutsideDiagonal)) {
            s32 zone = (ring_zone_of(&w->point_120) + 2) & 3;  // the side facing the ring
            if (zone == w->dir) {
                switch (zone) {
                case ring_side::Far: case ring_side::Near: dist = absf(w->point_120.z); break;
                case ring_side::Right: case ring_side::Left: dist = absf(w->point_120.x); break;
                default: break;
                }
                if ((f64)dist < 335.0 && 280.0 < (f64)dist) {
                    switch (w->dir) {
                    case ring_side::Far: case ring_side::Near: dist = absf(w->point_120.x); break;
                    case ring_side::Right: case ring_side::Left: dist = absf(w->point_120.z); break;
                    default: break;
                    }
                    if ((f64)dist < 230.0) {
                        w->flags86 |= flags86::RunToApron;
                        weapon_release(w);
                        wrestler_set_state_now(w, state::ThroughRopesIntoRing);
                        return 1;
                    }
                }
            }
        }
    }
    if (!(g_cur_buttons & btn::CDown))
        return 0;
    if (!(s8)illegal_check(w))
        return 0;
    s32 side = ring_side::None;
    f64 x = (f64)w->point_120.x;
    if (-230.0 < x && x < 230.0) {
        f64 z = (f64)w->point_120.z;
        if (z < 335.0 && 280.0 < z)
            side = ring_side::Far;
        z = (f64)w->point_120.z;
        if (-335.0 < z && z < -280.0)
            side = ring_side::Near;
    }
    f64 z = (f64)w->point_120.z;
    if (-230.0 < z && z < 230.0) {
        x = (f64)w->point_120.x;
        if (x < 335.0 && 280.0 < x)
            side = ring_side::Right;
        x = (f64)w->point_120.x;
        if (-335.0 < x && x < -280.0)
            side = ring_side::Left;
    }
    if ((s16)side == ring_side::None)
        return 0;
    // 0x8014E600: the sides' back angles
    if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(s16)side))) >= 682)
        return 0;
    w->dir = (s16)side;
    wrestler_set_state_now(w, state::ThroughRopesIntoRing);
    return 1;
}

// N64 0x8011FA68: tests the wrestler's distance out along the side in w->dir (0: +z, 1: +x, 2: -z,
// 3: -x).
// - With `push` 0: 1 when it is in 130..180 (180 excluded).
// - Otherwise: 0 below 180, else the wrestler is moved back by the excess along that axis
//   (wrestler_translate_xz) and 1.
s32 run_corner_stop(Wrestler *w, s32 push) {
    f32 out = 0.0f;  // ? f4 is left unset when dir is not 0..3 (the original then compares garbage)
    switch (w->dir) {
    case ring_side::Far: out = w->point_120.z; break;
    case ring_side::Right: out = w->point_120.x; break;
    case ring_side::Near: out = -w->point_120.z; break;
    case ring_side::Left: out = -w->point_120.x; break;
    default: break;
    }
    if ((s16)push == 0) {
        f64 out_dist = (f64)out;
        if (!(130.0 <= out_dist))
            return 0;
        if (!(out_dist < 180.0))
            return 0;
        return 1;
    }
    f64 out_dist = (f64)out;
    if (!(180.0 <= out_dist))
        return 0;
    Vec3 back;
    back.x = 0.0f;
    back.y = 0.0f;  // ? the original leaves +4 unset (stack); wrestler_translate_xz reads only x and z
    back.z = 0.0f;
    switch (w->dir) {
    case ring_side::Far: back.z = (f32)(180.0 - out_dist); break;
    case ring_side::Right: back.x = (f32)(180.0 - out_dist); break;
    case ring_side::Near: back.z = (f32)(out_dist - 180.0); break;
    case ring_side::Left: back.x = (f32)(out_dist - 180.0); break;
    default: break;
    }
    wrestler_translate_xz(w, &back);
    return 1;
}

// N64 0x8011FE78: a worker given the handler context block (0x801588F0): waits for the opponent's
// state_flags 0x01 and follows its animation.
// - Step 0: 0x8013C1E4, step 1, and on. Step 1: +0x40 0x201; when the opponent's state_flags has 0x01,
//   its anim_id + 1 (mode 6) and step 2.
// - Step 2: +0x40 0x01, state_bounds (opponent); with fewer than 3 frames left anim_end_apply, state 52,
//   step 1.
void state_3A_flip_downed_opponent_defender_body(u32 ctx) {
    (void)ctx;
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->flags40 |= (flags40::Busy | flags40::Down);
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (!(o->state_flags & 0x1))
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        w->flags40 |= flags40::Busy;
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // result unused
        if (g_cur_wrestler->anim_frames_left >= 3)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        g_cur_wrestler->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x8011FF90: clears the wrestler's 30-entry ring of byte pairs at +0x455 and its index at +0x454.
void damage_history_init(Wrestler *w) {
    w->damage_hist_pos = 0;
    for (s16 i = 0; i < 30; i++) {
        wf<u8>(w, 0x455 + 2u * (u32)(s32)i) = 0;
        wf<u8>(w, 0x456 + 2u * (u32)(s32)i) = 0;
    }
}

// N64 0x8011FFCC: for each of the four wrestlers, advances the ring index at +0x454 (back to 0 at 30) and
// clears the new entry's two bytes (+0x455 / +0x456 + 2 x index).
void damage_history_tick() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u8 index = (u8)((u8)w->damage_hist_pos + 1);
        w->damage_hist_pos = (s8)index;
        if (!((s8)index < 30))
            w->damage_hist_pos = 0;
        wf<u8>(w, (u32)(0x455 + 2 * (s32)w->damage_hist_pos)) = 0;
        wf<u8>(w, (u32)(0x456 + 2 * (s32)w->damage_hist_pos)) = 0;
    }
}

// N64 0x80120098: with `skip` 0 and `amount` non-zero, counts one into the current ring entry (+0x455 +
// 2 x the index at +0x454) and adds `amount` to its second byte.
void damage_history_add(Wrestler *w, s32 amount, s32 skip) {
    if ((s16)skip != 0 || (s16)amount == 0)
        return;
    u32 entry = (u32)(0x455 + 2 * (s32)w->damage_hist_pos);
    wf<u8>(w, entry) = (u8)(wf<u8>(w, entry) + 1);
    entry = (u32)(0x455 + 2 * (s32)w->damage_hist_pos);
    wf<u8>(w, entry + 1) = (u8)(amount + wf<u8>(w, entry + 1));
}

// N64 0x801200E8: sums w's damage history, 30 (hits, damage) byte pairs from +0x455: *hits gets the hit total
// and *ratio the damage per hit (s16 division; 0 with no hits).
// - No Mercy's damage_history_ratio does the same (not paired here).
// - escape_time (escape_time) kind 1 repeats this loop inline instead of calling it.
// - No jal to it was found in the overlay: the original leaves v0 as the quotient (or the damage total << 16
//   with no hits), which no known caller reads, so it is written as void.
void damage_history_ratio(Wrestler *w, u16 *hits, s16 *ratio) {
    *hits = 0;
    s32 damage = 0;  // t1
    for (s16 i = 0; i < 30; i++) {
        *hits = (u16)(*hits + wf<u8>(w, 0x455 + 2 * i));  // the hit count of entry i
        damage += wf<u8>(w, 0x456 + 2 * i);               // the damage of entry i
    }
    if ((s16)*hits == 0) {
        *ratio = 0;
        return;
    }
    *ratio = (s16)WM_DIV((s16)damage, (s16)*hits);
}

// N64 0x8012062C: how long w stays down, pinned or held, by `kind` (No Mercy's escape_time); never below 0.
// - Kind 0 (down; 0 in finisher mode, flags_ee 0x04): 180 + 3 x the slot's heat (s16 table 0x8016F080) -
//   (health + spirit) / 2 - 80 x down_count (down_count - 2 when other's flags8c 0x04 is set); x 1.5 for
//   match type 0x200 with w at flags40 0x20, then x 0.65 at flags40 0x10.
// - Kind 1 (pin): 95 + the heat band's bonus (s16 pairs at 0x8014DFE4) + other.spirit / 5 + 2 x +0x1E -
//   (spirit / 3 + health / 2) + the damage history's damage per hit - 15 (not below 0); a time of 90 or more
//   with spirit 90 or more becomes 87.
// - Kind 2: 100 - (spirit / 2 + health / 4).
// - Kind 3: 60 in finisher mode, else kind 6.
// - Kind 4: 180 - (spirit / 2 + health / 4), 0 with count-outs on and fewer than 6 counts left (0x8016ECC0).
// - Kinds 5 / 6: (200 / 300 + other.spirit / 2 - (health + spirit / 4)) / 2.
// - Kind 7: 100 - (spirit / 2 + health / 4), x 8 with w's flags78 0x04, else x 4.
// - Kind 8: (100 - (spirit / 2 + health / 4)) x 4.
// Kinds 2 and 4-8 give 0 in finisher mode. The arithmetic is kept to 16 bits as the asm keeps it (sh / lhu
// through the stack), and the result is the s16 of the time.
s16 escape_time(Wrestler *w, Wrestler *other, s32 kind) {
    s32 time = 0;  // v1
    switch ((s16)kind) {
    case 0: {
        if (w->flags_ee & flags_ee::FinisherMode)  // finisher mode
            return 0;
        s16 heat = mem_s16(A_LAST_HIT_AMOUNT + 2 * (s32)w->slot);  // the slot's heat (No Mercy's finisher_heat)
        u16 base = (u16)(heat * 3 + 180);
        u16 condition = (u16)((w->health + w->spirit) / 2);
        s32 downs = (other->flags8c & flags8c::GrappleFinisher) ? w->down_count - 2 : w->down_count;
        u16 downs_part = (u16)(downs * 80);
        time = (s32)base - condition - downs_part;
        if ((g_match_type & match_type::Tag) && (w->flags40 & flags40::OnFloor))
            time = (s32)((f64)(s16)time * 1.5);
        if (!(w->flags40 & flags40::OnApron))
            break;
        time = (s32)((f64)(s16)time * 0.65);
        break;
    }
    case 1: {
        s16 heat = mem_s16(A_LAST_HIT_AMOUNT + 2 * (s32)w->slot);  // the slot's heat
        s32 band = 0;  // a2
        // 0x8014DFE4: (limit, bonus) s16 pairs; the band is the first whose limit is not below the heat.
        if (mem_s16(0x8014DFE4) < heat) {
            do {
                band++;
            } while (mem_s16(0x8014DFE4 + 4 * (s16)band) < heat);
        }
        u16 pinner = (u16)(other->spirit / 5 + mem_u16(0x8014DFE6 + 4 * (s16)band) + 95);  // sp+0
        u16 pins = (u16)(w->pin_count * 2);                                             // sp+2 (No Mercy's pin_count)
        u16 resist = (u16)(w->spirit / 3 + w->health / 2);                                  // sp+4
        // The damage history (damage_history_ratio's loop, inline).
        u16 hits = 0;  // sp+8
        s32 damage = 0;  // t0
        for (s16 i = 0; i < 30; i++) {
            hits = (u16)(hits + wf<u8>(w, 0x455 + 2 * i));
            damage += wf<u8>(w, 0x456 + 2 * i);
        }
        u16 ratio;  // sp+10
        if ((s16)hits == 0)
            ratio = 0;
        else
            ratio = (u16)WM_DIV((s16)damage, (s16)hits);
        u16 history = (u16)(ratio - 15);  // sp+6
        if ((s16)history < 0)
            history = 0;
        time = (s32)history + ((s32)pinner + pins - resist);
        if ((s16)time < 90)
            break;
        if (w->spirit < 90)
            break;
        time = 87;
        break;
    }
    case 2:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold: a fixed 60 in finisher mode, else kind 6's time.
        if (w->flags_ee & flags_ee::FinisherMode) {
            time = 60;
            break;
        }
        {
            s32 base = other->spirit / 2 + 300;  // sp+0
            s16 resist = (s16)(w->health + w->spirit / 4);
            time = ((s16)base - resist) / 2;
        }
        break;
    case 4:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        time = 180 - (w->spirit / 2 + w->health / 4);
        // With count-outs on, only while 6 or more counts are left (0x8016ECC0, No Mercy's A_COUNTOUT_LEFT).
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 6)
            time = 0;
        break;
    case 5:
    case 6:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        {
            s32 base = other->spirit / 2 + ((s16)kind == 5 ? 200 : 300);  // sp+0
            s16 resist = (s16)(w->health + w->spirit / 4);                // sp+2
            time = ((s16)base - resist) / 2;  // ? srl, not sra: same low 16 bits
        }
        break;
    case 7:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        time = 100 - (w->spirit / 2 + w->health / 4);
        time = (w->flags78 & flags78::Strong) ? time * 8 : time * 4;  // (u16)time << 3 / << 2
        break;
    case 8:
        if (w->flags_ee & flags_ee::FinisherMode)
            return 0;
        time = (100 - (w->spirit / 2 + w->health / 4)) * 4;
        break;
    default:
        // Kinds 9 and up (and negative, sltiu): the original jumps straight to the exit and returns max(0, v1)
        // with v1 never written here, the caller's leftover. Every known call passes 0, 1, 2, 5 or 7.
        WM_UNDECOMPILED("escape_time: kind above 8");
    }
    s16 result = (s16)time;
    if (result < 0)
        result = 0;
    return result;
}

// N64 0x80122180: sets up a match.
// - Seeds the match random numbers and clears some match globals.
// - Settles the match type's 0x40000 bit (set only for type 0x400 with 0x8009029C non-zero).
// - Type 0x20000: clears entrants 3 / 4 and the count-out option.
// - Copies the four entrants (0x8009B0C0 words) to A_SLOT_ROSTER.
// - Loads files 940, 942 and 944-949, then the wrestlers.
// - Sets each slot's flags_e9 / flags_f1: for type 0x100 without 0x20000, slots 2 and 3 get 1 when the
//   roster id matches the s16 at A_ATTRS + 0x2E + 60 x (slot & 1), else 2 / 2.
// - Copies A_SLOT_PAD_IN to 0x8016F160 as halfwords.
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
        w->flags_e9 = 0;
        w->flags_f1 = 0;
        if ((g_match_type & (match_type::Singles | match_type::Cage)) != match_type::Singles)
            continue;
        if (i < 2)
            continue;
        // ? A_ATTRS + 0x2E with a 60-byte stride by (slot & 1): taken as the asm reads it.
        if (mem_s16(A_ATTRS + 0x2E + 60 * (i & 1)) == mem_s16(A_SLOT_ROSTER + 2 * i)) {
            w->flags_e9 = flags_e9::RingsideAlly;
        } else {
            w->flags_e9 = flags_e9::RunIn;
            w->flags_f1 = flags_f1::FreshRunIn;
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

// N64 0x80122E34: a bit per loaded slot (+0x02 not -1) whose flags_e9 has 0x08 and not 0x04: bit i for slot i.
u8 cpu_slot_mask() {
    s32 bits = 0;  // a1
    for (s16 i = 3; i >= 0; i--) {
        bits <<= 1;
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not loaded (No Mercy's roster_id)
            continue;
        u8 flags = w->flags_e9;
        if (flags & flags_e9::CpuControlled)
            continue;
        if (flags & flags_e9::Legal)
            bits |= 1;
    }
    return (u8)bits;
}

// N64 0x80122F2C: decides a match's result without it being played (a simulated match) and records it.
// - Types 0x20300: type 0x200 plays slot 0 against 1 and 2 against 3 by their s16 scores at 0x80090290 (a
//   tie goes to chance_check(500)), then the two winners; else slot 0 against 1.
// - Else type 0x10000: groups the loaded slots by team (match_simulate_rank_slots), picks a winner from the last
//   non-empty group (match_simulate_draw_top) and a loser from the first (match_simulate_draw_bottom), drawn again until they differ.
// - Else type 0x400: each slot with end_flags 0x01 clears it and takes the next entry of the list (index
//   0x801589E6, length 0x801589E4): +0x76 from the u16 table 0x800B0FC0, its team from the byte table
//   0x8009EDE8, the index into 0x80099BC8 + 28 x slot; then the list's remaining entries go to random slots
//   (a team byte of 3 or more becomes a random 0-2), then winner and loser as for 0x10000.
// - The result code: 0x200000 for type 0x20000; for types 0x10300 0x10000 by chance_check(50) with
//   count-outs on, else 0x2000 by chance_check(600), else 0x1000; for type 0x400 0x10000. With a code, adds a
//   random 0-29 to the s16 at 0x8016F0AC and a random 0-59 to the s16 at 0x8016F0AE (each mod 60) and calls
//   match_record_fall(winner, loser, code | 0x100000, 1).
void match_simulate_result() {
    u32 code = 0;  // s6
    s8 winners[8] = {-1, -1};  // sp+16: bytes 0-1 set to -1 (? the rest is not written by the original)
    s8 losers[8] = {-1, -1, -1};  // sp+24: bytes 0-2 set to -1 (? the rest is not written by the original)
    s8 groups[16] = {};  // sp+32: three groups of four slots and a count (match_simulate_rank_slots fills it)
    u32 type = g_match_type;
    if (type & (match_type::Singles | match_type::Tag | match_type::Cage)) {
        if (type & match_type::Tag) {
            // Slots 0 / 1: s4 the higher score, s5 the other.
            s32 top_a, low_a;  // s4, s5
            if (mem_s16(A_CPU_LEVEL) == mem_s16(0x80090292)) {
                // ? a tie gives 0 / 0 or 1 / 1: the asm sets both to the same slot.
                if ((s8)chance_check(500) != 0) {
                    top_a = 0;
                    low_a = 0;
                } else {
                    top_a = 1;
                    low_a = 1;
                }
            } else if (mem_s16(0x80090292) < mem_s16(A_CPU_LEVEL)) {
                top_a = 0;
                low_a = 1;
            } else {
                top_a = 1;
                low_a = 0;
            }
            // Slots 2 / 3: s0 the higher score, s1 the other.
            s32 top_b, low_b;  // s0, s1
            if (mem_s16(0x80090294) == mem_s16(0x80090296)) {
                // ? the same tie quirk: 2 / 2 or 3 / 3.
                if ((s8)chance_check(500) != 0) {
                    top_b = 2;
                    low_b = 2;
                } else {
                    top_b = 3;
                    low_b = 3;
                }
            } else if (mem_s16(0x80090296) < mem_s16(0x80090294)) {
                top_b = 2;
                low_b = 3;
            } else {
                top_b = 3;
                low_b = 2;
            }
            u32 score_a = A_CPU_LEVEL + 2 * top_a;  // s3
            u32 score_b = A_CPU_LEVEL + 2 * top_b;  // s2
            if (mem_s16(score_a) == mem_s16(score_b) && (s8)chance_check(500) != 0) {
                winners[0] = (s8)top_a;
                losers[0] = (s8)low_b;
            } else if (mem_s16(score_b) < mem_s16(score_a)) {
                winners[0] = (s8)top_a;
                losers[0] = (s8)low_b;
            } else {
                winners[0] = (s8)top_b;
                losers[0] = (s8)low_a;
            }
        } else {
            if (mem_s16(A_CPU_LEVEL) == mem_s16(0x80090292) && (s8)chance_check(500) != 0) {
                winners[0] = 0;
                losers[0] = 1;
            } else if (mem_s16(0x80090292) < mem_s16(A_CPU_LEVEL)) {
                winners[0] = 0;
                losers[0] = 1;
            } else {
                winners[0] = 1;
                losers[0] = 0;
            }
        }
    } else if (type & match_type::TripleThreat) {
        match_simulate_rank_slots(groups);
        winners[0] = match_simulate_draw_top(groups);
        do {
            losers[0] = match_simulate_draw_bottom(groups);
        } while (winners[0] == losers[0]);
    } else if (type & match_type::Elimination) {
        s16 count = mem_s16(A_ENTRANT_COUNT);  // t2: the list's length
        for (s16 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            u16 end_bits = w->end_flags;
            if (!(end_bits & end_flags::Out))
                continue;
            s16 next = mem_s16(A_ENTRANT_NEXT);  // the list's next entry
            if (!(next < count))
                continue;
            w->end_flags = end_bits & (u16)~end_flags::Out;
            w->ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2 * next));
            u8 team = mem_u8(A_ENTRANT_CPU_LEVEL + next);
            mem_w16(A_ENTRANT_NEXT, (u16)(next + 1));
            mem_w16(A_CPU_LEVEL + 2 * i, team);
            mem_w32(A_FALL_TALLY_ENTRANT + 28 * i, (u32)(s32)next);
        }
        if (mem_s16(A_ENTRANT_NEXT) < mem_s16(A_ENTRANT_COUNT)) {
            s16 next;
            do {
                match_simulate_rank_slots(groups);
                s8 slot = match_simulate_draw_bottom(groups);  // s0
                s16 entry = mem_s16(A_ENTRANT_NEXT);
                if ((u32)slot >= 4)
                    WM_UNDECOMPILED("match_simulate_result: slot from match_simulate_draw_bottom out of range");  // the original does not check
                g_wrestlers[slot].ally_id = (s16)(mem_u16(A_ENTRANT_ALLY_IDS + 2 * entry));
                u8 team_byte = mem_u8(A_ENTRANT_CPU_LEVEL + entry);
                s8 team;
                if (team_byte < 3) {
                    team = (s8)team_byte;
                } else {
                    s16 roll = (s16)rand_pool_next();
                    team = (s8)(roll - (roll / 3) * 3);  // a random 0-2
                }
                mem_w16(A_CPU_LEVEL + 2 * slot, (u16)(s16)team);
                s16 current_entry = mem_s16(A_ENTRANT_NEXT);
                mem_w32(A_FALL_TALLY_ENTRANT + 28 * slot, (u32)(s32)current_entry);
                next = (s16)(current_entry + 1);
                mem_w16(A_ENTRANT_NEXT, (u16)next);
            } while (next < mem_s16(A_ENTRANT_COUNT));
        }
        match_simulate_rank_slots(groups);
        winners[0] = match_simulate_draw_top(groups);
        do {
            losers[0] = match_simulate_draw_bottom(groups);
        } while (winners[0] == losers[0]);
    }
    // The result code.
    u32 type_now = g_match_type;
    if (type_now & match_type::Cage) {
        code = result_cause::CageEscape;
    } else if (type_now & (match_type::Singles | match_type::Tag | match_type::TripleThreat)) {
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && (s8)chance_check(50) != 0)
            code = result_cause::CountOut;
        else if ((s8)chance_check(600) != 0)
            code = result_cause::Pinfall;
        else
            code = result_cause::Submission;
    } else if (type_now & match_type::Elimination) {
        code = result_cause::CountOut;
    }
    if (code == 0)
        return;
    // The match clock (No Mercy's g_match_minutes, read here as two s16: +0 and +2).
    s16 roll = (s16)rand_pool_next();
    s32 clock_value = mem_s16(A_MATCH_CLOCK) + (s16)(roll % 30);
    mem_w16(A_MATCH_CLOCK, (u16)(clock_value % 60));
    roll = (s16)rand_pool_next();
    clock_value = mem_s16(A_MATCH_CLOCK + 2) + (s16)(roll % 60);
    mem_w16(A_MATCH_CLOCK + 2, (u16)(clock_value % 60));
    match_record_fall(winners, losers, code | result_cause::MatchOver, 1);
}

// N64 0x8012353C: groups the loaded slots (+0x02 not -1) without end_flags 0x01 by their team (the s16 at
// 0x80090290 + 2 x slot): three groups of 5 bytes, four slots and a count at +4.
void match_simulate_rank_slots(s8 *groups) {
    for (s16 group_index = 0; group_index < 3; group_index++) {
        for (s16 j = 0; j < 4; j++)
            groups[group_index * 5 + j] = 0;
        groups[group_index * 5 + 4] = 0;
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->end_flags & end_flags::Out)
            continue;
        s16 team = mem_s16(A_CPU_LEVEL + 2 * i);
        if ((u32)team >= 3)
            WM_UNDECOMPILED("match_simulate_rank_slots: team out of range");  // the original does not check
        s8 *group = groups + team * 5;
        group[group[4]] = (s8)i;
        group = groups + mem_s16(A_CPU_LEVEL + 2 * i) * 5;
        group[4] = (s8)((u8)group[4] + 1);
    }
}

// N64 0x80123680: a random slot of the last non-empty group of match_simulate_rank_slots's record (groups 2, 1, 0); 0
// if all are empty.
s8 match_simulate_draw_top(s8 *groups) {
    for (s16 group_index = 2; group_index >= 0; group_index--) {
        s8 *group = groups + group_index * 5;
        if (group[4] == 0)
            continue;
        s16 roll = (s16)rand_pool_next();
        s32 pick = WM_REM(roll, group[4]);
        if (pick < 0)
            WM_UNDECOMPILED("match_simulate_draw_top: negative pick");  // the original does not check
        return group[pick];
    }
    return 0;
}

// N64 0x80123720: a random slot of the first non-empty group of match_simulate_rank_slots's record (groups 0, 1, 2); 1
// if all are empty.
s8 match_simulate_draw_bottom(s8 *groups) {
    for (s16 group_index = 0; group_index < 3; group_index++) {
        s8 *group = groups + group_index * 5;
        if (group[4] == 0)
            continue;
        s16 roll = (s16)rand_pool_next();
        s32 pick = WM_REM(roll, group[4]);
        if (pick < 0)
            WM_UNDECOMPILED("match_simulate_draw_bottom: negative pick");  // the original does not check
        return group[pick];
    }
    return 1;
}

// N64 0x80123AFC: starts the count-out: shows its HUD, resets its clock (0x801589D8) and sets the counts left
// (0x8016ECC0) from the option's start (u8 table 0x8014E198 by A_COUNTOUT_OPTION).
void countout_restart() {
    hud_countout_show();
    clock_init(A_COUNTOUT_CLOCK, 0, 0);
    mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION)));
}

// N64 0x80123B48: the count-out tick; returns match_result(0x10000)'s result when the count runs out, else
// 0. Nothing with count-outs off, rule 0x04, or a pin on (A_PIN_SLOT not -1).
// - No loaded slot at flags40 0x20 with flags_e9 0x08: restarts the count (as countout_restart) and returns 0.
// - match_can_interrupt non-zero: returns 0.
// - With counts left: ticks the clock at 30 frames a second; when its +2 (seconds) reaches 4 (under 3 counts
//   left), 3 (under 6) or 2, takes a count, resets the clock and shows the count (start - left); at 0 left
//   falls to match_result.
// - With no counts left: match_result(0x10000).
s8 countout_tick() {
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)
        return 0;
    if (g_match_rules & match_rules::InRingOnly)
        return 0;
    if (mem_s8(A_PIN_SLOT) != -1)  // lb: a byte here
        return 0;
    s16 i;
    for (i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (!(w->flags40 & flags40::OnFloor))
            continue;
        if (w->flags_e9 & flags_e9::Legal)
            break;
    }
    if (i == 4) {
        hud_countout_show();
        clock_init(A_COUNTOUT_CLOCK, 0, 0);
        mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION)));
        return 0;
    }
    if ((s8)match_can_interrupt() != 0)
        return 0;
    if (mem_s8(A_COUNTOUT_LEFT) != 0) {
        clock_tick(A_COUNTOUT_CLOCK, 30);
        s8 left = mem_s8(A_COUNTOUT_LEFT);
        s16 seconds;
        if (left < 3)
            seconds = 4;
        else
            seconds = (left < 6) ? 3 : 2;
        if (mem_s16(0x801589DA) != seconds)  // the clock's seconds
            return 0;
        mem_w8(A_COUNTOUT_LEFT, (u8)(mem_u8(A_COUNTOUT_LEFT) - 1));
        clock_init(A_COUNTOUT_CLOCK, 0, 0);
        s8 start = (s8)mem_u8(A_COUNTOUT_COUNTS + mem_s8(A_COUNTOUT_OPTION));
        hud_countout_number((s16)(start - (s8)mem_u8(A_COUNTOUT_LEFT)));
        if (mem_s8(A_COUNTOUT_LEFT) != 0)
            return 0;
    }
    return (s8)match_result(result_cause::CountOut);
}

// N64 0x80124668: decides the result of a count-out (`code` 0x10000) or a time limit (0x4000) and records it
// (match_record_fall).
// - Returns 1 when it acted or nothing is left to decide, 0 when play goes on (an outside wrestler still
//   settling).
// - Lists of up to four slots, -1 ended: side_a and side_b (the two sides) and `none` (always empty: a draw
//   records it as both winners and losers).
// No Mercy: match_result (0x80117438), not paired by the group file (the callers in wm_frame.cpp name it).
// - Much smaller here: no guest-referee path, no `at_once`, no health / statistic / falls scores, no rule
//   0x80000; the time limit is always a draw (0x104800).
// The counting by match type:
// - types 0x10400: each legal man (flags_e9 0x08) in play inside (flags40 0x20 clear) to side_a, outside to
//   side_b; an outside one with flags_f1 0x01 or in state 0xA9 (run-in) stops it (0).
// - type 0x100: the first such slot is side_a, the next side_b; the count of each that is outside; the slot's
//   move-use total is read (stats_landed_total) and dropped.
// - type 0x200: by the side bit (0x8014E19C by slot, against g_match_type) to side_a or side_b, counting the
//   outside ones; stats_landed_total again.
// Count-out (0x10000):
// - types 0x10000, then 0x400: nobody inside a draw (0x110800); one inside wins over side_b (0x110000); more
//   inside only side_b loses (0x10000, `none` as winners) and play goes on (0);
// - type 0x100: equal numbers outside a draw (0x120800, tallied), else the side with fewer outside wins
//   (0x110000, tallied);
// - type 0x200: both sides with someone outside a draw (0x120800); else side_a over side_b when side_a has
//   nobody outside, then side_b over side_a when side_b has nobody outside (both, when neither has: as the
//   asm does).
// Time limit (0x4000): a draw (0x104800, tallied).
s8 match_result(u32 code) {
    s8 side_a[4], side_b[4], none[4];  // the original's three stack lists (8 bytes apart)
    for (s16 i = 0; i < 4; i++) {
        side_a[i] = -1;
        side_b[i] = -1;
        none[i] = -1;
    }
    s16 count_a = 0;  // s1: side_a's count (inside under 0x10400; outside under 0x100 / 0x200)
    s16 count_b = 0;  // s2: side_b's count
    s16 fill_a = 0;   // s4: side_a's fill index under 0x200
    s16 fill_b = 0;   // s3: side_b's fill index under 0x200
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in the match (No Mercy's roster_id)
            continue;
        if (!(w->flags_e9 & flags_e9::Legal))  // not a legal man
            continue;
        if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
            if (w->flags40 & flags40::OnFloor) {  // outside the ring
                if (w->flags_f1 & flags_f1::NextEntrantPending)
                    return 0;
                if (w->state == state::RunIn)
                    return 0;
                side_b[count_b] = (s8)i;
                count_b++;
            } else {
                side_a[count_a] = (s8)i;
                count_a++;
            }
        }
        if (g_match_type & match_type::Singles) {
            if (side_a[0] == -1) {
                side_a[0] = (s8)i;
                if (g_wrestlers[i].flags40 & flags40::OnFloor)
                    count_a++;
            } else {
                side_b[0] = (s8)i;
                if (g_wrestlers[i].flags40 & flags40::OnFloor)
                    count_b++;
            }
            stats_landed_total((s8)i);  // ? the slot's move-use total; the result is not used
        }
        u32 type = g_match_type;
        if (type & match_type::Tag) {
            if (type & mem_u32(A_TEAM_A_TYPE_BITS + 4u * (u32)(s32)i)) {  // the slot's side bit (No Mercy 0x8014636C)
                side_a[fill_a] = (s8)i;
                fill_a++;
                if (g_wrestlers[i].flags40 & flags40::OnFloor)
                    count_a++;
            } else {
                side_b[fill_b] = (s8)i;
                fill_b++;
                if (g_wrestlers[i].flags40 & flags40::OnFloor)
                    count_b++;
            }
            stats_landed_total((s8)i);  // ? the result is not used
        }
    }
    if (code == result_cause::CountOut) {
        u32 type = g_match_type;
        if ((type & code) || (type & match_type::Elimination)) {
            if (count_a == 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::CountOut | result_cause::Draw), 0);
                return 1;
            }
            if (count_a == 1) {
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 0);
                return 1;
            }
            match_record_fall(none, side_b, code, 0);
            return 0;
        }
        if (type & match_type::Singles) {
            if (count_a == count_b)
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
            else if (count_a < count_b)
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 1);
            else
                match_record_fall(side_b, side_a, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
        if (type & match_type::Tag) {
            if (count_a != 0 && count_b != 0) {
                match_record_fall(none, none, (result_cause::MatchOver | result_cause::DoubleCountOut | result_cause::Draw), 1);
                return 1;
            }
            if (count_a == 0)
                match_record_fall(side_a, side_b, (result_cause::MatchOver | result_cause::CountOut), 1);
            if (count_b != 0)
                return 1;
            match_record_fall(side_b, side_a, (result_cause::MatchOver | result_cause::CountOut), 1);
            return 1;
        }
    }
    if (code != result_cause::TimeUp)
        return 1;
    match_record_fall(none, none, (result_cause::MatchOver | result_cause::TimeUp | result_cause::Draw), 1);
    return 1;
}

// N64 0x80127580: the hold from behind, the holder (state 0x8A's worker; the one held is in 0x8B). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent, +0x00 the slot, +0x1C / +0x1E
// the buttons held / pressed.
// - Step 0: flags40 0x01 (busy), the grab 6358 (6352 from the apron, flags78 0x20), mode 2.
// - Step 1: when it ends, the hold distance (0x801589F0 by slot) and the hold idle 6360 (6354 from the apron).
// - Step 2: off the apron the byte +0x58 gets 0x11; when the opponent is no longer held (0x8B), unpaired and
//   on. While it is, the walk (hold_for_partner_walk); R or match_can_interrupt lets go (state_flags 0x01); with
//   0x01 or 0x02, 0x04 and the next step at once (wrestler_set_step -1).
// - Step 3: the end: 6356 from the apron; else 6362 with the opponent still held and state_flags 0x01, 6364
//   otherwise; then step 4.
// - Step 4: flags40 0x01, kept in bounds (2.0), the events.
// No Mercy: state_7F_rear_lift (0x80119E00), not paired by the group file (the handler state_8A_rear_lift_attacker
// names it). No slide into place (flags78 0x180) at steps 0 / 1; the flags80 bits are flags40 0x01 and the
// byte +0x58 0x11 (No Mercy flags80 0x240); the interruption test is match_can_interrupt.
void state_8A_rear_lift_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08, read once
    switch (w->state_step) {
    case 0:
        w->flags40 |= flags40::Busy;  // busy (No Mercy flags80 0x01)
        wrestler_set_anim(w, (w->flags78 & flags78::FromApron) ? 6352 : 6358, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        // the hold distance, by slot (No Mercy 0x80159240)
        mem_wf32(0x801589F0 + 4u * (u32)(s32)g_cur_slot, vec_xz_offset(&w->pos, &g_cur_opponent->pos, nullptr));
        wrestler_set_anim(w, (w->flags78 & flags78::FromApron) ? 6354 : 6360, 0);
        w->state_step++;
        return;
    case 2:
        if (!(w->flags78 & flags78::FromApron))
            w->flags_58 |= (flags_58::Holding | flags_58::RearLift);  // No Mercy flags80 0x240 (holding, rear lift)
        if (g_cur_opponent->state != state::RearLiftDefender) {  // the one held
            wrestler_unpair(w);
            w->state_step++;
            return;
        }
        hold_for_partner_walk(w, g_cur_opponent, g_cur_buttons, mem_f32(0x801589F0 + 4u * (u32)(s32)g_cur_slot));
        if ((g_cur_pressed & btn::R) || (s8)match_can_interrupt())
            w->state_flags |= 0x1;
        if (w->state_flags & 0x3) {
            w->state_flags |= 0x4;
            wrestler_set_step(w, -1);
        }
        return;
    case 3: {
        s32 anim = 6356;
        if (!(w->flags78 & flags78::FromApron)) {
            anim = 6364;
            if (g_cur_opponent->state == state::RearLiftDefender && (w->state_flags & 0x1))  // still held
                anim = 6362;
        }
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 4:
        w->flags40 |= flags40::Busy;  // busy
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80127CA0: the Irish whip, the whipper (state 0x0B's worker; the opponent runs in 0x0C). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent (re-read at every use in the
// original; nothing here changes them), +0x00 the slot, +0x20 the input word g_cur_in_0a.
// - Step 0: the set-up: flags_f0 0x04 off, flags8a 0x02 off on both; flags78 0x1000000 / 0x2000000 when the
//   whipper / the whipped lacks attrs +0x30 0x1000, both dropped for flags78 0x01 on an opponent without
//   flags_ee 0x04; the opponent's flags86 0x22, 0x40 with flags78 0x04; the distance kept (0x80158A00 by
//   slot); 5819 (5829 on an opponent in the corner, flags78 0x100). The direction: from the corner, the
//   opponent's dir + 2 as a corner (odd); else the side nearest behind the whipper (s4) and the corner
//   nearest (s5), then the d-pad (g_cur_in_0a: with flags78 0x20000000 d-pad 8 gives 0 and the rest their
//   even direction; else the d-pad - 1), none the nearest side; within 768 of the facing the nearest side
//   / corner of the same kind.
//   - whip_target (No Mercy whip_target) taking it: with the opponent's state_flags 0x01, stats_count 80,
//     the use count and the pair 0x0D / 0x0E; with 0x02 the pair 0x0F / 0x10; else step 4.
//   - Else stats_slot_count 75; with 0x2000000 the resisted whip 5827 (5831 in the corner), step 7.
//   - A corner from inside the ring (flags40 0x08): the opponent's flags86 0x02 off, 0x08 on. Else with
//     flags78 0x20000000 and no flags86 0x08 the cage whip (dir, the pair 0xB6 / 0xB7). Else the turn
//     toward the direction over the animation (frame count +0x42C).
//   - The opponent's dir the direction / 2, step 1.
// - Step 1: unless 0x1000000, turning together (toward the corner over the frames left, for flags86 0x08)
//   and the whipper put back at the kept distance in front of the opponent. When the animation ends: from the
//   corner whip_place_runner; the runner reversing (flags_f0 0x04) 5824 (step kept); else 5821 (5825 for
//   0x1000000), the use count, step 2. Kept in bounds unless 0x100.
// - Step 2: kept in bounds unless 0x100, the events.
// - Step 3: the reversed whip: when the animation ends move 4, apply_damage, both turned round,
//   whip_place_runner, 5821 (move 5 and 5825 for the opponent's 0x1000000), back to step 2; kept in bounds.
// - Steps 4-5: the distance kept; while count_timer runs the slide (wrestler_translate_xz by step_vec, the turn) with
//   the runner placed the kept distance in front; the follow while the opponent has state_flags 0x18; at
//   +0x438's frame with 0x10 and the opponent's flags_f0 0x04 the reversal (the opponent's state_flags
//   0x20, anim + 2, step 6); the events.
// - Step 6: the follow, event 2649. Step 7: the follow, event 70.
// No Mercy: state_0B_irish_whip_attacker (0x8011A580), not paired by the group file (the handler names it). The
// direction search and the d-pad are inline here (No Mercy whip_direction); step 0 tallies stats; the
// targets' outcomes pick the pairs 0x0D / 0x0E and 0x0F / 0x10 here; the reversed whip uses apply_damage (No
// Mercy hit_move_copy + spirit_exchange); steps 4-5 are a timed slide (count_timer, step_vec) instead of
// pair_scripted_place / pair_slide_step, the follow mask 768 / 3072 by dir and the reversal at the
// impact frame; step 6 is No Mercy's step 7 part.
void state_0B_irish_whip_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 hold_at = 0x80158A00 + 4u * (u32)(s32)g_cur_slot;  // the kept distance, by slot (No Mercy hold_dist)
    switch (w->state_step) {
    case 0: {
        w->flags_f0 &= (u8)~flags_f0::LockupReversal;
        w->flags8a &= (u16)~flags8a::FromBehind;
        o->flags8a &= (u16)~flags8a::FromBehind;
        if (!(mem_u32(w->attrs + 0x30) & 0x1000))
            w->flags78 |= flags78::WhipTrip;  // the whipper trips the runner (No Mercy WhipTrip)
        if (!(mem_u32(o->attrs + 0x30) & 0x1000))
            w->flags78 |= flags78::WhipResisted;  // the opponent resists (No Mercy WhipResisted)
        if ((w->flags78 & flags78::FinisherMode) && !(o->flags_ee & flags_ee::FinisherMode)) {
            w->flags78 &= (u32)~flags78::WhipTrip;
            w->flags78 &= (u32)~flags78::WhipResisted;
        }
        o->flags86 = (flags86::ToSide | flags86::Whipped);  // 0x22
        if (w->flags78 & flags78::Strong)
            o->flags86 |= flags86::StrongWhip;
        mem_wf32(hold_at, vec_xz_offset(&w->pos, &o->pos, nullptr));
        wrestler_set_anim(w, (w->flags78 & flags78::CornerSlumped) ? 5829 : 5819, 2);
        s32 whip_dir;      // s1
        s32 best_diff = 2048;   // s3
        s32 side = 0;      // s4: ? left as the caller's register in the original when the corner path skips the search
        s32 corner = 0;    // s5: ? likewise
        if (w->flags78 & flags78::CornerSlumped) {  // in the corner: the opponent's dir + 2, as a corner
            whip_dir = ((o->dir + 2) & 0x3) << 1 | 1;
        } else {
            // the side (even direction) nearest behind the whipper
            for (s16 i = 0; i < 8; i += 2) {
                s32 behind = angle_add(w->facing, 2048);  // angle_add
                s32 diff = abs_i(angle_diff(behind, mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)i)));  // the dir8 angles
                if (diff < best_diff) {
                    best_diff = diff;
                    side = i;
                }
            }
            // the corner (odd direction) nearest behind the whipper
            best_diff = 2048;
            for (s16 i = 1; i < 8; i += 2) {
                s32 behind = angle_add(w->facing, 2048);
                s32 diff = abs_i(angle_diff(behind, angle_to_corner(w, i / 2)));  // the corner's angle
                if (diff < best_diff) {
                    best_diff = diff;
                    corner = i;
                }
            }
            if (w->flags78 & flags78::CageWhip) {
                whip_dir = dpad_dir8(g_cur_in_0a);
                if ((s16)whip_dir == 0) {
                    whip_dir = side;
                } else {
                    if (!(whip_dir & 1)) {
                        whip_dir++;
                        if ((s16)whip_dir >= 9)
                            whip_dir = 1;
                    }
                    if ((s16)whip_dir != 0)
                        whip_dir--;
                    else
                        whip_dir = side;
                }
            } else {
                whip_dir = dpad_dir8(g_cur_in_0a);
                if ((s16)whip_dir != 0)
                    whip_dir--;
                else
                    whip_dir = side;
            }
        }
        if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)whip_dir), w->facing)) < 768)
            whip_dir = (whip_dir & 1) ? corner : side;
        if ((s8)whip_target(ctx, (s16)whip_dir)) {  // No Mercy whip_target
            u16 flags = o->state_flags;
            if (flags & 0x1) {
                stats_slot_count(w, 80);
                stats_count_landed(w);  // the move's use count
                wrestler_pair_set_state_move(w, state::ShoveAtWallAttacker, o, state::ShoveAtWallDefender);
                return;
            }
            if (flags & 0x2) {
                wrestler_pair_set_state_move(w, state::PutIntoRingAttacker, o, state::PutIntoRingDefender);
                return;
            }
            w->state_step = 4;
            return;
        }
        stats_slot_count(w, 75);
        if (w->flags78 & flags78::WhipResisted) {  // resisted
            wrestler_set_anim(w, (w->flags78 & flags78::CornerSlumped) ? 5831 : 5827, 2);
            w->state_step = 7;
            return;
        }
        if ((whip_dir & 1) && (w->flags40 & flags40::InRing)) {  // a corner, from inside the ring
            o->flags86 &= (u16)~flags86::ToSide;
            o->flags86 |= flags86::ToCorner;  // to the corner
        } else if ((w->flags78 & flags78::CageWhip) && !(o->flags86 & flags86::ToCorner)) {
            w->dir = (s16)((s16)whip_dir / 2);
            wrestler_pair_set_state_move(w, state::CageWhipAttacker, o, state::CageWhipDefender);
            return;
        } else {
            s32 target_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)whip_dir);
            s32 turn = angle_diff(target_angle, angle_add(w->facing, 2048));
            // ? the original divides by the anim player's frame count (+0x42C) and traps (break) when it is 0
            w->turn_step = WM_DIV(turn, (s32)w->anim_player[4]);
        }
        o->dir = (s16)((s16)whip_dir / 2);
        w->state_step++;
        return;
    }
    case 1:
        if (!(w->flags78 & flags78::WhipTrip)) {
            if (o->flags86 & flags86::ToCorner) {  // to the corner
                s32 turn = angle_diff(angle_to_corner(o, o->dir), o->facing);
                s16 frames = w->anim_frames_left;
                if (frames == 0)
                    frames = 1;
                w->turn_step = WM_DIV(turn, (s32)frames);
            }
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(o->facing, w->turn_step);
            // ? the offset's y is an unset stack word in the original; point_at_offset does not read it
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(hold_at);
            point_at_offset(&o->pos, &offset, o->facing, &w->pos);
        }
        if (w->anim_frames_left <= 0) {
            if (w->flags78 & flags78::CornerSlumped)
                whip_place_runner(w, o);
            if (o->flags_f0 & flags_f0::LockupReversal) {  // the runner reverses
                wrestler_set_anim(w, 5824, 0);
                return;
            }
            wrestler_set_anim(w, (w->flags78 & flags78::WhipTrip) ? 5825 : 5821, 0);
            stats_count_landed(w);
            w->state_step++;
        }
        if (!(w->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 2:
        if (!(w->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        move_event(ctx, 0);
        return;
    case 3:
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 4);  // the reversal's move
            apply_damage(w, w, o);
            w->facing = angle_add(w->facing, 2048);
            o->facing = angle_add(o->facing, 2048);
            whip_place_runner(w, o);
            s32 anim = 5825;
            if (o->flags78 & flags78::WhipTrip)
                wrestler_set_generic_move(w, 5);
            else
                anim = 5821;
            wrestler_set_anim(w, anim, 0);
            w->state_step--;
        }
        if (!(w->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 4:
        mem_wf32(hold_at, vec_xz_offset(&w->pos, &o->pos, nullptr));
        w->state_step++;
        [[fallthrough]];
    case 5: {
        w->count_timer--;
        if ((s16)w->count_timer >= 0) {  // ? lhu / addiu / sh then lh: the field read signed
            wrestler_translate_xz(w, &w->step_vec);  // No Mercy's wrestler_translate
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            // ? the offset's y is an unset stack word in the original; point_at_offset does not read it
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(hold_at);
            point_at_offset(&w->pos, &offset, w->facing, &o->pos);
        }
        if (o->state_flags & 0x18)
            pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        u16 flags = o->state_flags;
        if ((flags & 0x10) && w->anim_frame == (s16)w->anim_player[16] && (o->flags_f0 & flags_f0::LockupReversal)) {
            o->state_flags = flags | 0x20;
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
            w->state_step++;
        }
        move_event(ctx, 0);
        return;
    }
    case 6:
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 2649);
        return;
    case 7:
        pair_follow(w, o, nullptr, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 70);
        return;
    default:
        return;
    }
}

// N64 0x801286FC: the Irish whip, the one whipped (state 0x0C's worker; the whipper is in 0x0B). Takes the
// context block (0x801588F0): +0x08 / +0x0C are g_cur_wrestler / g_cur_opponent.
// - Step 0: into a corner, the ropes or a wall (state_flags 0x1C) the whipper's animation + 1 and step 4;
//   a resisted whip (the whipper's flags78 0x2000000) 5828 (5832 from the corner) and step 6; else 5820
//   (5830 from the corner), step 1.
// - Step 1: kept in bounds unless the whipper's 0x100; when it ends, the reversed whip (flags_f0 0x04: 5823,
//   the pair 0x0B / 0x0C, both at step 3, flags78 the whipper's 0x100, flags86 and dir to the new whipper)
//   or 5822 (5826 for the whipper's 0x1000000), step 2.
// - Step 2: kept in bounds; tripped (5826) the events 591; else when it ends the run: +0x1A 0, step_vec at
//   walk speed along the facing, state 0x03 at step 2.
// - Step 3: the reversed whip's wait: kept in bounds unless its own 0x100; then 5822 (5826 for its own
//   0x1000000), back to step 2.
// - Step 4: the follow while state_flags 0x18 (mask 768 / 3072 by dir); with 0x20 anim + 2 and step 5; the
//   events 0xA52 (0xA58 with 0x10).
// - Step 5: the follow, the events. Step 6: the follow (1.0), the events.
// No Mercy: state_0C_irish_whip_runner (0x8011AC94), not paired by the group file (the handler names it). Steps 0 / 1
// pick this game's own animations by the whipper's 0x100 and 0x1000000; the trip's event is 591 with no
// 4.0 follow; the run keeps the walk_speed mode 2 and sets +0x1A before; the impact step 4 has no
// reversal, no sound and events 0xA52 / 0xA58; steps 5 and 6 are plain follows.
void state_0C_irish_whip_runner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    switch (w->state_step) {
    case 0:
        if (w->state_flags & 0x1C) {  // into a corner, the ropes or a wall
            s16 anim = (s16)(o->anim_id + 1);
            w->state_step = 4;
            wrestler_set_anim(w, anim, 2);
            return;
        }
        if (o->flags78 & flags78::WhipResisted) {  // resisted
            wrestler_set_anim(w, (o->flags78 & flags78::CornerSlumped) ? 5832 : 5828, 2);
            w->state_step = 6;
            return;
        }
        {
            s32 anim = (o->flags78 & flags78::CornerSlumped) ? 5830 : 5820;
            w->state_step++;
            wrestler_set_anim(w, anim, 2);
        }
        return;
    case 1:
        if (!(o->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        if (w->flags_f0 & flags_f0::LockupReversal) {  // the reversed whip
            wrestler_set_anim(w, 5823, 0);
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            w->state_step = 3;
            o->state_step = 3;
            w->flags78 = o->flags78 & flags78::CornerSlumped;
            o->flags86 = w->flags86;
            o->dir = w->dir;
            return;
        }
        wrestler_set_anim(w, (o->flags78 & flags78::WhipTrip) ? 5826 : 5822, 0);
        w->state_step++;
        return;
    case 2:
        if (!(o->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_id == 5826) {  // tripped
            move_event(ctx, 591);
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        w->rebound_count = 0;  // ? No Mercy's rebound_count
        vec_from_angle(w->facing, walk_speed(w, nullptr, 2), &w->step_vec);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    case 3:
        if (!(w->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->flags78 & flags78::WhipTrip) ? 5826 : 5822, 0);
        w->state_step--;
        return;
    case 4:
        if (w->state_flags & 0x18)
            pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        if (w->state_flags & 0x20) {
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
            w->state_step++;
        }
        move_event(ctx, ((w->state_flags & 0x10) ? 88 : 82) | 0xA00);
        return;
    case 5:
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 6:
        pair_follow(w, o, nullptr, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80128AFC: the whip's throw check for one side (side2: rope side x 2, + 1 for that side's corner): when the
// attacker (ctx +0x08) stands where the throw fits and faces that way, marks the opponent's state_flags with the
// kind of throw, aims the attacker's 15-frame step (step_vec, turn_step, count_timer) at the spot and returns 1;
// else 0. Called by the whip attacker worker 0x80127CA0 with the context block (0x801588F0).
// - Nothing unless flags78 & 0x20000004.
// - In the ring (flags40 0x08), a corner (side2 odd, flags78 0x04 needed): facing within 768 of the corner's
//   angle (s32 table 0x8014E620) and point_120 past 150 on both axes toward the corner: spot (+-190, +-190),
//   opponent state_flags 0x04, stats_slot_count(83), animation 5837, stats_count_landed.
// - In the ring, a rope side (side2 even; not under g_match_rules 0x400): facing within 1536 of the side's
//   angle (s32 table 0x8014E600) and point_120 past 130 toward it: spot 190 out on that axis. Then with
//   flags78 0x20000000: opponent 0x10, spot 180 out, animation 6501; else none under g_match_type 0x20000;
//   else opponent 0x01.
// - On the apron (flags40 0x20, side2 even): facing within 1536 of the side's angle and point_120 in the
//   side's 280-380 band, within 230 along it: spot 320 out, opponent 0x02. Otherwise far out (z past 528:
//   sides 1 / 3 with x past +-40, spot x +-100; else past 428, spot 488 out; side 0 needs |x| past 140, side 3
//   tests x < -380): opponent 0x08, stats_slot_count(81), animation 5837, stats_count_landed.
// - On a throw: vec_xz_step(pos -> spot, 15, step_vec), dir of both = side, turn_step = the angle to the
//   side's facing / 15, count_timer 15, and the animation when the opponent's state_flags has any of 0x1C.
s32 whip_target(u32 ctx, s16 side2) {
    (void)ctx;  // read through g_cur_wrestler (+0x08) / g_cur_opponent (+0x0C)
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // ? The spot is a 16-byte stack record (x, y, z, facing). The corner path writes only x and z (y and the
    // fourth word stay uninitialised); vec_xz_step reads only x and z, so zero here is not observable.
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 target_facing = 0;  // s4: always set when a throw is found
    // ? s6: the animation is set only on the 0x04 / 0x08 / 0x10 paths. On the 0x01 / 0x02 paths the original passes
    // the caller's s6 to wrestler_set_anim if the opponent's state_flags already had 0x04 / 0x08 / 0x10 set.
    s16 anim = 0;
    s16 frames = 0;  // s3: 15 on every throw path
    s32 found = 0;   // s2
    s32 side = side2 / 2;  // (s16)side2 + sign bit, >> 1 (arithmetic)
    u32 flags = w->flags78;
    if (!(flags & (flags78::Strong | flags78::CageWhip)))
        return 0;
    if (w->flags40 & flags40::InRing) {
        if (side2 & 1) {
            // A corner.
            if (!(flags & flags78::Strong))
                return 0;
            // s32[4] corner facings at 0x8014E620 (0x8014E600 + 8 words)
            if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side), w->facing)) >= 768)
                return 0;
            if (side == 1) {
                if (!(150.0 < (f64)w->point_120.x))
                    return 0;
                if (!((f64)w->point_120.z < -150.0))
                    return 0;
                found = 1;
                target.x = 190.0f;
                target.z = -190.0f;
            } else if (side == 0) {
                if (!(150.0 < (f64)w->point_120.x))
                    return 0;
                if (!(150.0 < (f64)w->point_120.z))
                    return 0;
                found = 1;
                target.x = 190.0f;
                target.z = 190.0f;
            } else if (side == 2) {
                if (!((f64)w->point_120.x < -150.0))
                    return 0;
                if (!((f64)w->point_120.z < -150.0))
                    return 0;
                found = 1;
                target.x = -190.0f;
                target.z = -190.0f;
            } else if (side == 3) {
                if (!((f64)w->point_120.x < -150.0))
                    return 0;
                if (!(150.0 < (f64)w->point_120.z))
                    return 0;
                found = 1;
                target.x = -190.0f;
                target.z = 190.0f;
            }
            if (!found)
                return 0;
            o->state_flags |= 0x4;
            target_facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            stats_slot_count(w, 83);
            frames = 15;
            anim = 5837;
            stats_count_landed(w);
        } else {
            // A rope side.
            if (g_match_rules & match_rules::OverTheTop)
                return 0;
            // s32[4] rope-side facings at 0x8014E600
            if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
                return 0;
            target = w->pos;  // the record's fourth word is the facing (+0x98), not used
            if (side == 1) {
                if (130.0 < (f64)w->point_120.x) {
                    found = 1;
                    target.x = 190.0f;
                }
            } else if (side == 0) {
                if (130.0 < (f64)w->point_120.z) {
                    found = 1;
                    target.z = 190.0f;
                }
            } else if (side == 2) {
                if ((f64)w->point_120.z < -130.0) {
                    found = 1;
                    target.z = -190.0f;
                }
            } else if (side == 3) {
                if ((f64)w->point_120.x < -130.0) {
                    found = 1;
                    target.x = -190.0f;
                }
            }
            if (!found)
                return 0;
            if (w->flags78 & flags78::CageWhip) {
                o->state_flags |= 0x10;
                s32 throw_side = side2 / 2;
                if (throw_side == 1)
                    target.x = 180.0f;
                else if (throw_side == 0)
                    target.z = 180.0f;
                else if (throw_side == 2)
                    target.z = -180.0f;
                else if (throw_side == 3)
                    target.x = -180.0f;
                frames = 15;
                target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
                anim = 6501;
            } else if (g_match_type & match_type::Cage) {
                return 0;
            } else {
                frames = 15;
                o->state_flags |= 0x1;
                target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            }
        }
    } else if (w->flags40 & flags40::OnFloor) {
        // On the apron.
        if (side2 & 1)
            return 0;
        if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
            return 0;
        target = w->pos;
        if (side == 1) {
            f64 x = (f64)w->point_120.x;
            if (-380.0 < x && x < -280.0) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    found = 1;
                    target.x = -320.0f;
                }
            }
        } else if (side == 0) {
            f64 z = (f64)w->point_120.z;
            if (-380.0 < z && z < -280.0) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    found = 1;
                    target.z = -320.0f;
                }
            }
        } else if (side == 2) {
            f64 z = (f64)w->point_120.z;
            if (z < 380.0 && 280.0 < z) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    found = 1;
                    target.z = 320.0f;
                }
            }
        } else if (side == 3) {
            f64 x = (f64)w->point_120.x;
            if (x < 380.0 && 280.0 < x) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    found = 1;
                    target.x = 320.0f;
                }
            }
        }
        frames = 15;
        if (found) {
            o->state_flags |= 0x2;
            target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
        } else {
            // Further out from the apron.
            f64 z = (f64)w->point_120.z;
            s32 throw_side = side2 / 2;
            if (528.0 < z) {
                if (throw_side == 1) {
                    if (40.0 < (f64)w->point_120.x) {
                        found = 1;
                        target.x = 100.0f;
                    }
                } else if (throw_side == 3) {
                    if ((f64)w->point_120.x < -40.0) {
                        found = 1;
                        target.x = -100.0f;
                    }
                }
            } else if (throw_side == 1) {
                if (428.0 < (f64)w->point_120.x) {
                    found = 1;
                    target.x = 488.0f;
                }
            } else if (throw_side == 0) {
                if (428.0 < z) {
                    f64 x = (f64)w->point_120.x;
                    if (x < -140.0 || 140.0 < x) {
                        found = 1;
                        target.z = 488.0f;
                    }
                }
            } else if (throw_side == 2) {
                if (z < -428.0) {
                    found = 1;
                    target.z = -488.0f;
                }
            } else if (throw_side == 3) {
                if ((f64)w->point_120.x < -380.0) {  // -380 here, not -428 (0x80151B20)
                    found = 1;
                    target.x = -488.0f;
                }
            }
            if (!found)
                return 0;
            o->state_flags |= 0x8;
            target_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(side2 / 2));
            stats_slot_count(w, 81);
            anim = 5837;
            frames = 15;
            stats_count_landed(w);
        }
    } else {
        return 0;
    }
    // The throw: a straight 15-frame step to the spot, turning to the side's facing on the way.
    vec_xz_step(&w->pos, &target, frames, &w->step_vec);
    // (s16)side2 + sign bit, then a logical >> 1 of the 32-bit value; the low half is stored
    u16 dir = (u16)((u32)((s32)side2 + (side2 < 0 ? 1 : 0)) >> 1);
    o->dir = (s16)dir;
    w->dir = (s16)dir;
    w->turn_step = WM_DIV(angle_diff(target_facing, w->facing), (s32)frames);
    w->count_timer = (u16)frames;
    if (o->state_flags & 0x1C)
        wrestler_set_anim(w, anim, 2);
    return 1;
}

// N64 0x801297B0: the body of state 0x0D's handler (0x800EF524), which passes the context block (0x801588F0):
// the attacker carries the opponent along its 15-frame step, keeping it at the distance it had at the start.
// No Mercy's state_0D_shove_at_wall_attacker has this shape (hold_dist, the other turned to face, pair_follow,
// move_event 0); the group pairs none.
// - Step 0: the distance to the opponent (vec_xz_offset) to the slot's f32 at 0x80158A10; animation 5833 in
//   state 0x0D, else 5835.
// - Step 1 (and on from 0): while count_timer, counted down, stays >= 0: step by step_vec, turn by turn_step, the
//   opponent turned to face (facing + 2048) and put the distance ahead (point_at_offset, x / z only).
// - Then (still step 1): pair_follow (scale 2.0, mask 3072 for an odd dir else 768, joints 0xFFFFE) and
//   move_event(ctx, 0).
void state_0D_shove_at_wall_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 hold_dist_at = 0x80158A10 + 4u * (u32)(s32)g_cur_slot;  // f32[4] per slot: the hold distance (ctx +0x00 slot)
    switch (w->state_step) {
    case 0: {
        f32 dist = vec_xz_offset(&w->pos, &o->pos, nullptr);
        mem_wf32(hold_dist_at, dist);
        wrestler_set_anim(w, w->state != state::ShoveAtWallAttacker ? 5835 : 5833, 2);  // 0x16CB / 0x16C9
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->count_timer--;
        if ((s16)w->count_timer >= 0) {
            wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
            w->facing = angle_add(w->facing, w->turn_step);  // angle_add
            o->facing = angle_add(w->facing, 2048);
            // ? The offset's y (sp+28) is never written; point_at_offset reads only x and z.
            Vec3 offset = {0.0f, 0.0f, mem_f32(hold_dist_at)};
            point_at_offset(&w->pos, &offset, w->facing, &o->pos);
        }
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80129924: the body of state 0x0E's handler (state_0E_shove_at_wall_defender, 0x800EF544), which passes
// the context block: the shoved wrestler plays the opponent's animation + 1 and follows it.
// No Mercy's state_0E_shove_at_wall_defender has this shape (the place by state_counter, flags40 0x1000, the
// event by place); the group pairs none.
// - Step 0: in state 0x10, flags40 loses 0x20 and gains 0x08 (apron to ring); animation opponent's + 1, mode 2.
// - Step 1: flags40 0x100, pair_follow (2.0, 3072 / 768 by dir, 0xFFFFE), move_event 2641 in state 0x10, else 2640.
void state_0E_shove_at_wall_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        if (w->state == state::PutIntoRingDefender) {
            w->flags40 &= (u16)~flags40::OnFloor;
            w->flags40 |= flags40::InRing;
        }
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 2);
        w->state_step++;
        return;
    case 1:
        w->flags40 |= flags40::BetweenPlaces;
        pair_follow(w, o, nullptr, 2.0f, (w->dir & 1) ? 3072 : 768, 0xFFFFE);
        move_event(ctx, w->state == state::PutIntoRingDefender ? 2641 : 2640);  // 0xA51 / 0xA50
        return;
    default:
        return;
    }
}

// N64 0x80129A30: the body of states 0x11 / 0x13's handlers (0x800EF564 / 0x800EF5A4), which pass the context
// block: C-down in a lock-up across the ropes, the grab and the walk along them.
// No Mercy's state_11_ropes_lockup_push_from_ring_attacker (0x8011BAC4) has this shape; the group pairs none.
// Differences from it:
// - the d-pad word is at 0x80158A20 (No Mercy 0x80159250);
// - walk_speed(w, 0, 5);
// - animations 5844 / 5860;
// - step 3 calls move_event(ctx, 0) and on a nonzero result stats_count(83) and stats_count_landed (No Mercy:
//   move_event 128).
// The steps:
// - Step 0: dir = the opponent's ring_zone in state 0x11, else its own; the slot's d-pad word = g_cur_in_0a;
//   whip_ctx_steer sets state_flags 0x01 (the other way); animation 5844 (0x11) or 5860, + 8 the other way;
//   pair_scripted_place with the d-pad word.
// - Step 1: pair_slide_step; once the animation ends, a quarter turn (1024 with 0x01, else -1024), animation + 2,
//   step_vec = walk_speed along the d-pad's side angle.
// - Step 2: both step; whip_ctx_dpad 1 -> 0x02, other nonzero -> 0x04; whip_push_check -> 0x04. 0x02: with the
//   opponent's flags_f0 0x04 it becomes 0x04, else animation + 2 and step 3; 0x04: animation + 4 and step 4.
// - Step 3: move_event 0 (see above). Step 4: move_event 512.
void state_11_ropes_lockup_push_from_ring_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    u32 dpad_at = 0x80158A20 + 2u * (u32)(s32)g_cur_slot;  // u16[4] per slot: the d-pad word (ctx +0x00 slot)
    switch (w->state_step) {
    case 0: {
        if (w->state == state::RopesLockupPushFromRingAttacker)
            w->dir = (s16)(u16)o->ring_zone;
        else
            w->dir = (s16)(u16)w->ring_zone;
        mem_w16(dpad_at, g_cur_in_0a);  // ctx +0x20
        if ((u8)whip_ctx_steer(w, o, dpad_at))
            w->state_flags |= 0x1;
        s32 anim = w->state == state::RopesLockupPushFromRingAttacker ? 5844 : 5860;
        if (w->state_flags & 0x1)
            anim += 8;
        wrestler_set_anim(w, (s16)anim, 2);
        pair_scripted_place(w, nullptr, mem_u16(dpad_at));
        w->state_step++;
        return;
    }
    case 1:
        pair_slide_step(w, o);
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (w->state_flags & 0x1) ? 1024 : -1024);  // angle_add
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 1);
        {
            s32 side = (s16)dpad_to_side(mem_u16(dpad_at));
            u32 angle_at = A_SIDE_ANGLES + 4u * (u32)side;
            f32 speed = walk_speed(w, nullptr, 5);
            vec_from_angle(mem_s32(angle_at), speed, &w->step_vec);
        }
        w->state_step++;
        return;
    case 2: {
        wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
        wrestler_translate_xz(o, &w->step_vec);
        s16 push_end = (s16)whip_ctx_dpad(w, o, mem_u16(dpad_at));
        if (push_end != 0) {
            if (push_end == 1)
                w->state_flags |= 0x2;
            else
                w->state_flags |= 0x4;
        }
        if ((u8)whip_push_check(w, o))
            w->state_flags |= 0x4;
        if (w->state_flags & 0x2) {
            if (!(o->flags_f0 & flags_f0::LockupReversal)) {
                wrestler_set_anim(w, (s16)(w->anim_id + 2), 3);
                w->state_step++;
                return;
            }
            w->state_flags &= 0xFFFD;
            w->state_flags |= 0x4;
        }
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, (s16)(w->anim_id + 4), 3);
            w->state_step += 2;
        }
        return;
    }
    case 3:
        if ((u8)move_event(ctx, 0)) {
            stats_slot_count(w, 83);
            stats_count_landed(w);
        }
        return;
    case 4:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x80129D9C: the body of states 0x12 / 0x14's handlers (0x800EF584 / 0x800EF5C4), which pass the context
// block: the defender walked along the ropes in the lock-up, playing the attacker's animation + 1 each step.
// No Mercy's state_12_ropes_lockup_push_from_ring_defender (0x8011BDD8) has this shape; the group pairs none.
// Differences from it: state 0x12 (No Mercy's RopesLockupPushFromRingDefender test) sets flags40 0x100 and
// flags8a 0x2000 with move_event 2643, else 2644 (No Mercy 2647 / 2648).
// - Step 0: opponent's animation + 1, mode 3.
// - Step 1: once it ends, a quarter turn (-1024 with the opponent's state_flags 0x01, else 1024), animation + 1,
//   mode 1.
// - Step 2: the opponent's 0x02: animation + 1, step 3; 0x04: animation + 1, step 4; else whip_push_check marks
//   the opponent's 0x04.
// - Step 3: the end event (above). Step 4: move_event 0.
void state_12_ropes_lockup_push_from_ring_defender_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;   // ctx +0x08
    Wrestler *o = g_cur_opponent;   // ctx +0x0C
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (o->state_flags & 0x1) ? -1024 : 1024);  // angle_add
        wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
        w->state_step++;
        return;
    case 2:
        if (o->state_flags & 0x2) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
            w->state_step++;
        } else if (o->state_flags & 0x4) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 3);
            w->state_step += 2;
        } else if ((u8)whip_push_check(w, o)) {  // a1 is still the opponent from the step's first load
            o->state_flags |= 0x4;
        }
        return;
    case 3:
        if (w->state == state::RopesLockupPushFromRingDefender) {
            w->flags40 |= flags40::BetweenPlaces;
            w->flags8a |= flags8a::InMove;
        }
        move_event(ctx, w->state == state::RopesLockupPushFromRingDefender ? 2643 : 2644);
        return;
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012A6A4: clears the slot's s16 at 0x80158A60 (s16[4]).
void hit_flash_clear(s32 slot) {
    mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)slot, 0);
}

// N64 0x8012AA8C: the spirit meter, by mode (No Mercy's spirit_update, 0x8011D100, in shape; the group pairs
// none). The timers are s16[4] per slot in RDRAM, not in the record: drift 0x80158A38, the empty mode
// (flags_ee 0x01) 0x80158A40, the special (0x02) 0x80158A48, the finisher mode (0x04) 0x80158A50, or with 0x08
// 0x80158A58. Returns 0 except mode 4.
// - 0: drift 120, empty 300, special 600, finisher 600, finisher-0x08 300.
// - 1: (none of flags_ee 0x0F) the mode timers re-armed (300 / 600 / 600 / 300); unless flags40 0x80, the drift
//   counts down; at 0 it restarts at 120 and the spirit moves: -8 (to at least 1) while w is on the apron
//   (flags40 0x20) and `other` is not, else toward 50 (-1 above 50; +2 from 31 to 49; +3 below 31).
// - 2: each mode set counts down its timer, the others re-armed: special ends at 0 (spirit 70) or below 100
//   spirit; finisher (0x04, by 0x08 its timer) ends at 0 with spirit 60, clearing 0x0C / 0x04; empty ends at 0
//   with spirit 40.
// - 3: 60 off the special's timer, and the finisher's.
// - 4: returns the finisher's timer (0x08: 0x80158A58, else 0x80158A50).
// - 5: spirit 0, flags_ee 0x01, its timer 300.
s32 spirit_update(Wrestler *w, Wrestler *other, s32 mode) {
    u32 slot_offset = 2u * (u32)(s32)(s8)w->slot;  // lbu, then (s8) x 2
    const u32 drift = 0x80158A38 + slot_offset, empty = 0x80158A40 + slot_offset,
              special = 0x80158A48 + slot_offset, finisher = 0x80158A50 + slot_offset,
              finisher_boost = 0x80158A58 + slot_offset;
    s16 op = (s16)mode;
    if ((u32)(s32)op >= 6)
        return 0;
    switch (op) {
    case 0:
        mem_w16(drift, 120);
        mem_w16(empty, 300);
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        return 0;
    case 1: {
        if (w->flags_ee & (flags_ee::SpiritEmpty | flags_ee::Special | flags_ee::FinisherMode | flags_ee::FinisherTauntBoost))
            return 0;
        mem_w16(empty, 300);
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        if (w->flags40 & flags40::CageWall)
            return 0;
        u16 left = (u16)(mem_u16(drift) - 1);
        mem_w16(drift, left);
        if ((s16)left > 0)
            return 0;
        mem_w16(drift, 120);
        if ((w->flags40 & flags40::OnFloor) && !(other->flags40 & flags40::OnFloor)) {
            w->spirit = (s16)(w->spirit - 8);
            if (w->spirit > 0)
                return 0;
            w->spirit = 1;
            return 0;
        }
        s16 spirit = w->spirit;
        if (spirit >= 51)
            w->spirit = (s16)(spirit - 1);
        else if (spirit != 50)
            w->spirit = (s16)(spirit < 31 ? spirit + 3 : spirit + 2);
        return 0;
    }
    case 2: {
        if (w->flags_ee & flags_ee::Special) {
            mem_w16(finisher, 600);
            mem_w16(empty, 300);
            mem_w16(finisher_boost, 300);
            u16 left = (u16)(mem_u16(special) - 1);
            mem_w16(special, left);
            if ((s16)left <= 0) {
                w->spirit = 70;
                w->flags_ee &= (u8)~flags_ee::Special;
            } else if (w->spirit < 100) {
                w->flags_ee &= (u8)~flags_ee::Special;
            }
        }
        u8 modes = w->flags_ee;
        if (modes & flags_ee::FinisherMode) {
            if (modes & flags_ee::FinisherTauntBoost) {
                mem_w16(empty, 300);
                mem_w16(special, 600);
                mem_w16(finisher, 600);
                u16 left = (u16)(mem_u16(finisher_boost) - 1);
                mem_w16(finisher_boost, left);
                if ((s16)left <= 0) {
                    w->spirit = 60;
                    w->flags_ee &= (u8)~(flags_ee::FinisherMode | flags_ee::FinisherTauntBoost);
                }
            } else {
                mem_w16(special, 600);
                mem_w16(empty, 300);
                mem_w16(finisher_boost, 300);
                u16 left = (u16)(mem_u16(finisher) - 1);
                mem_w16(finisher, left);
                if ((s16)left <= 0) {
                    w->spirit = 60;
                    w->flags_ee &= (u8)~flags_ee::FinisherMode;
                }
            }
        }
        if (!(w->flags_ee & flags_ee::SpiritEmpty))
            return 0;
        mem_w16(special, 600);
        mem_w16(finisher, 600);
        mem_w16(finisher_boost, 300);
        u16 left = (u16)(mem_u16(empty) - 1);
        mem_w16(empty, left);
        if ((s16)left > 0)
            return 0;
        w->spirit = 40;
        w->flags_ee &= (u8)~flags_ee::SpiritEmpty;
        return 0;
    }
    case 3: {
        if (w->flags_ee & flags_ee::Special)
            mem_w16(special, (u16)(mem_u16(special) - 60));
        u8 modes = w->flags_ee;
        if (!(modes & flags_ee::FinisherMode))
            return 0;
        if (modes & flags_ee::FinisherTauntBoost)
            mem_w16(finisher_boost, (u16)(mem_u16(finisher_boost) - 60));
        else
            mem_w16(finisher, (u16)(mem_u16(finisher) - 60));
        return 0;
    }
    case 4:
        if (w->flags_ee & flags_ee::FinisherTauntBoost)
            return mem_s16(finisher_boost);
        return mem_s16(finisher);
    case 5:
        w->spirit = 0;
        w->flags_ee |= flags_ee::SpiritEmpty;
        mem_w16(empty, 300);
        return 0;
    default:
        return 0;
    }
}

// N64 0x8012AEF4: the spirit meter for hud_panels_draw: the s16 at `value` and the s16 at `timer` (N64 addresses,
// the caller's HUD slot record +4 / +6). No Mercy's hud_spirit_value (0x8011D328) in shape; the group pairs none.
// - Finisher mode (flags_ee 0x04): 100, and the finisher's timer from spirit_update mode 4.
// - Otherwise the spirit, shown as 99 at 100 or more, as 1 at 0 or below unless flags_ee 0x01; the timer 0.
// - Returns whether flags_ee 0x10 is set.
s32 hud_spirit_value(s32 slot, u32 value, u32 timer) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("hud_spirit_value: slot out of range");
    Wrestler *w = &g_wrestlers[slot_index];
    if (w->flags_ee & flags_ee::FinisherMode) {
        mem_w16(value, 100);
        mem_w16(timer, (u16)spirit_update(w, nullptr, 4));
    } else {
        mem_w16(value, (u16)w->spirit);
        s32 spirit = (s16)w->spirit;  // lhu, then sll / sra 16
        if (spirit >= 100) {
            mem_w16(value, 99);
            mem_w16(timer, 0);
        } else if (spirit > 0) {
            mem_w16(timer, 0);
        } else if (w->flags_ee & flags_ee::SpiritEmpty) {
            mem_w16(timer, 0);
        } else {
            mem_w16(value, 1);
            mem_w16(timer, 0);
        }
    }
    return (g_wrestlers[slot_index].flags_ee & flags_ee::DamageExchanged) != 0 ? 1 : 0;
}

// N64 0x8012B008: 1 when wrestler `slot` has a stored special (flags_ee 0x02), for hud_panels_draw. No Mercy's
// is_special (0x8011D3C0) in shape; the group pairs none.
s32 is_special(s32 slot) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("is_special: slot out of range");
    return (g_wrestlers[slot_index].flags_ee & flags_ee::Special) != 0 ? 1 : 0;
}

// N64 0x8012B044: 1 when wrestler `slot` has flags_ee 0x08 (the finisher mode's second timer), for hud_panels_draw.
s32 is_finisher_mode_short(s32 slot) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("is_finisher_mode_short: slot out of range");
    return (g_wrestlers[slot_index].flags_ee & flags_ee::FinisherTauntBoost) != 0 ? 1 : 0;
}

// N64 0x8012B23C: tries to bring in a run-in wrestler at `slot` (2 or 3, from run_in_check).
// - It goes ahead when: the byte at 0x8016ED2A has no 0x40; the slot's +0x02 word is -1; its flags_e9 has 0x02;
//   the side's run-in bit (0x8014E2F0 by slot & 1) is set in A_RUNIN_FLAGS; and wrestler `slot & 1` is standing
//   (0x01) or down (0x34).
// - Then it clears run-in bits 0x30, takes the slot's roster entry into +0x02, marks the partner (flags_f1 0x08)
//   and starts state 0xA9 (run in) at step 3.
// - Returns 1 when it did, otherwise 0.
s32 run_in_try(s32 slot) {
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)  // ? an unnamed match flag byte
        return 0;
    s32 slot_index = (s8)slot;
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("run_in_try: slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot_index];
    if (w->roster_id != -1)
        return 0;
    if (!(w->flags_e9 & flags_e9::RunIn))
        return 0;
    s32 side = slot & 1;
    u16 runin_bits = mem_u16(A_RUNIN_FLAGS);
    if (!(mem_u16(0x8014E2F0 + 2u * (u32)side) & runin_bits))  // ? u16[2]: the run-in bit of each side
        return 0;
    Wrestler *partner = &g_wrestlers[side];
    s16 partner_state = partner->state;
    if (!(partner_state == state::Standing || partner_state == state::LyingDown))
        return 0;
    u16 roster_entry = mem_u16(A_SLOT_ROSTER + 2u * (u32)slot_index);
    mem_w16(A_RUNIN_FLAGS, (u16)(runin_bits & (u16)~(runin_flags::Side0Armed | runin_flags::Side1Armed)));
    w->roster_id = (s16)roster_entry;
    partner->flags_f1 |= flags_f1::AllyRanIn;
    wrestler_set_state_now(w, state::RunIn);
    w->state_step = 3;
    return 1;
}

// N64 0x8012B390: clears flags_f1 0x02 when flags_e9 has 0x02, flags_f1 has 0x02 and health_max (+0x12) is
// below 248 (wrestler_update calls it on the wrestler being updated; No Mercy's run_in_fresh_clear).
void run_in_fresh_clear(Wrestler *w) {
    if (!(w->flags_e9 & flags_e9::RunIn))
        return;
    u8 flags = w->flags_f1;
    if (!(flags & flags_f1::FreshRunIn))
        return;
    if (w->health_max < 248)
        w->flags_f1 = (u8)(flags & (u8)~flags_f1::FreshRunIn);
}

// N64 0x8012BEF4: the worker of state 0x79 (drop down off the apron), given the context block (0x801588F0).
// - Always: flags40 0x100 unless flags40 has 0x80.
// - Step 0: on the apron (flags40 0x10): animation 5961, dir = ring_zone, straight to step 3. Otherwise
//   state_counter 0x01 for a legal drop (end_flags 0x01, may_leave_ring, or not illegal with flags_e9 0x03),
//   weapon_release for the rest; animation 6481 with flags40 bits reset to 0x80 in match type 0x20000, else
//   anim_pick; placed against the opponent, on into step 1.
// - Step 1: flags40 0x01, slide; when done: to step 3 if flags40 0x80; animation 6242 to step 3 with
//   flags_ef 0x01 and state_counter 0x01; otherwise the landing by attrs +0x30 (5948, 5962, 5942 / 5945).
// - Step 2: hold in bounds (2.0); when the animation ends, the next animation (+1 or +2) mode 0.
// - Step 3: hold in bounds (2.0), the move's events; at the end with flags40 0x80, spirit -10.
void state_79_drop_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->flags40 & flags40::CageWall))
        w->flags40 |= flags40::BetweenPlaces;
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->flags40 & flags40::OnApron) {
            wrestler_set_anim(w, 5961, 2);
            g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
            g_cur_wrestler->state_step = 3;
            return;
        }
        if ((w->end_flags & end_flags::Out) || (u8)may_leave_ring(w)) {
            g_cur_wrestler->state_counter |= 0x1;
        } else if (!(u8)illegal_check(g_cur_wrestler) && (g_cur_wrestler->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn))) {
            g_cur_wrestler->state_counter |= 0x1;
        } else {
            weapon_release(g_cur_wrestler);
        }
        s32 anim = 6481;
        if (g_match_type & match_type::Cage) {
            g_cur_wrestler->flags40 &= (u16)~flags40::AnyPlace;
            g_cur_wrestler->flags40 |= flags40::CageWall;
        } else {
            anim = anim_pick(ctx, 1, 0);
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);  // ctx +0x0C
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        g_cur_wrestler->flags40 |= flags40::Busy;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->flags40 & flags40::CageWall) {
            w->state_step = 3;
            return;
        }
        if ((w->flags_ef & flags_ef::HoldingWeapon) && (w->state_counter & 0x1)) {
            wrestler_set_anim(w, 6242, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w = g_cur_wrestler;
        u32 attr = mem_u32(w->attrs + 0x30);
        s32 anim;
        if (attr & 0x8000) {
            anim = 5948;
        } else if (attr & 0x40000) {
            anim = 5962;
        } else {
            anim = 5942;
            if (!((s16)wrestler_health_eff(w) < 128) && (mem_u32(g_cur_wrestler->attrs + 0x30) & 0x1C000))
                anim = 5945;
            w = g_cur_wrestler;
        }
        wrestler_set_anim(w, (s16)anim, 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        apron_keep_in_bounds(ctx, 2.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step;
        if (w->end_flags & end_flags::Out) {
            anim_step = 2;
        } else if ((u8)may_leave_ring(w) && (g_cur_buttons & btn::CUp)) {  // ctx +0x1C
            anim_step = 2;
        } else if ((u8)illegal_check(g_cur_wrestler)) {
            anim_step = 1;
        } else {
            anim_step = (g_cur_wrestler->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) ? 2 : 1;
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, (s16)((u16)w->anim_id + anim_step), 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        apron_keep_in_bounds(ctx, 2.0f);
        if ((u8)move_event(ctx, 0) && (g_cur_wrestler->flags40 & flags40::CageWall))
            wrestler_add_spirit(g_cur_wrestler, -10);
        return;
    default:
        return;
    }
}

// N64 0x8012C270: the worker of state 0x7A (climb onto the apron or into the ring), given the context block
// (0x801588F0).
// - Step 0: from the apron (flags40 0x10): flags40 0x10 -> 0x08 and the climb-in animation by attrs +0x30
//   (5957, 5960, 5955, or 5956 / 5958 / 5959 when healthy), to step 3. With flags40 0x80: bits reset to 0x08,
//   animation 6483 mode 14, to step 3. Otherwise onto the apron (flags40 0x20 -> 0x10), weapon_release unless
//   illegal, anim_pick, placed, on into step 1.
// - Step 1: flags40 0x01, slide; when done: animation 6241 to step 3 with flags_ef 0x01 when illegal,
//   otherwise 5965 (attrs +0x30 bit 0x40000) or 5952, to step 2.
// - Step 2: hold in bounds (6.0); when the animation ends: the next animation (+1, or with C-up held and
//   illegal: +2, or -1 with attrs 0x8000, and flags40 0x10 -> 0x08) mode 0.
// - Step 3: hold in bounds (6.0), the move's events.
void state_7A_climb_onto_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        u16 place = w->flags40;
        if (place & flags40::OnApron) {
            w->flags40 = (u16)(place & (u16)~flags40::OnApron);
            g_cur_wrestler->flags40 |= flags40::InRing;
            w = g_cur_wrestler;
            u32 attr = mem_u32(w->attrs + 0x30);
            s32 anim = 0;  // ? s1 keeps the caller's value when none of 0x4000 / 0x10000 / 0x20000 is set on the
                           // second read (cannot happen while attrs +0x30 is unchanged across the call)
            if (attr & 0x8000) {
                anim = 5957;
            } else {
                if (attr & 0x40000) {
                    anim = 5960;
                } else if (!(attr & 0x3C000)) {
                    anim = 5955;
                } else if ((s16)wrestler_health_eff(w) < 128) {
                    anim = 5955;
                } else {
                    u32 attr_again = mem_u32(g_cur_wrestler->attrs + 0x30);
                    if (attr_again & 0x4000)
                        anim = 5956;
                    if (attr_again & 0x10000)
                        anim = 5958;
                    if (attr_again & 0x20000)
                        anim = 5959;
                }
                w = g_cur_wrestler;
            }
            wrestler_set_anim(w, (s16)anim, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        if (place & flags40::CageWall) {
            w->flags40 = (u16)(place & (u16)~flags40::AnyPlace);
            g_cur_wrestler->flags40 |= flags40::InRing;
            wrestler_set_anim(g_cur_wrestler, 6483, 14);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w->flags40 = (u16)(place & (u16)~flags40::OnFloor);
        g_cur_wrestler->flags40 |= flags40::OnApron;
        if (!(u8)illegal_check(g_cur_wrestler))
            weapon_release(g_cur_wrestler);
        s16 anim = anim_pick(ctx, 1, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        g_cur_wrestler->flags40 |= flags40::Busy;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->flags_ef & flags_ef::HoldingWeapon) {
            if ((u8)illegal_check(w)) {
                wrestler_set_anim(g_cur_wrestler, 6241, 2);
                g_cur_wrestler->state_step = 3;
                return;
            }
            w = g_cur_wrestler;
        }
        // 0x174D with attrs +0x30 bit 0x40000, else 0x1740 (the asm's -(bit) & 0x174D | 0x1740)
        u32 bit = (mem_u32(w->attrs + 0x30) >> 18) & 0x1;
        s32 anim = (s32)(((0u - bit) & 0x174D) | 0x1740);
        wrestler_set_anim(w, anim, 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        apron_keep_in_bounds(ctx, 6.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step = 1;
        if (g_cur_buttons & btn::CUp) {  // ctx +0x1C
            if ((u8)illegal_check(w)) {
                g_cur_wrestler->flags40 &= (u16)~flags40::OnApron;
                g_cur_wrestler->flags40 |= flags40::InRing;
                anim_step = (mem_u32(g_cur_wrestler->attrs + 0x30) & 0x8000) ? -1 : 2;  // (0 - (bit != 0)) | 2
            }
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, (s16)((u16)w->anim_id + anim_step), 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        apron_keep_in_bounds(ctx, 6.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012C6A4: the worker of state 0x9A (leave after a fall), given the context block (0x801588F0).
// - Always: flags40 0x01.
// - Step 0: takes dir from ring_zone_of(point_120).
// - Step 1: turns toward that side's angle (341 a frame) and walks with that side's d-pad bits, and drops down
//   (state 0x79) once walk_step reports a move.
void state_9A_leave_after_fall_body(u32 ctx) {
    g_cur_wrestler->flags40 |= flags40::Busy;  // ctx +0x08
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        // 0x8014E630: the side d-pad bits by ring zone (u16). The asm also loads ctx +0x30 into a3; walk_step
        // does not read it.
        if ((u16)walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir), 0))
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x8012C774: the worker of state 0xAA (leave the ring for an illegal partner), given the context block
// (0x801588F0).
// - Step 0: takes the zone from ring_zone_of(point_120) and maps it by the slot into dir (slot 2: zone 0 -> 3,
//   1 -> 2; other slots: 2 -> 1, 3 -> 0; anything else kept).
// - Step 1: turns toward that side's angle (341 a frame), walks with that side's d-pad bits, and drops down
//   (state 0x79) once the walk's result has them.
void state_AA_illegal_man_leave_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 zone = ring_zone_of(&w->point_120);
        s32 side = zone;
        if (g_cur_slot == 2) {  // ctx +0x00
            if ((s16)zone == ring_side::Far)
                side = ring_side::Left;
            else if ((s16)zone == ring_side::Right)
                side = ring_side::Near;
        } else {
            if ((s16)zone == ring_side::Near)
                side = ring_side::Right;
            else if ((s16)zone == ring_side::Left)
                side = ring_side::Far;
        }
        g_cur_wrestler->dir = (s16)side;
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        // 0x8014E630: the side d-pad bits by ring zone (u16). The asm also loads ctx +0x30 into a3; walk_step
        // does not read it.
        u32 moved = walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir), 0);
        w = g_cur_wrestler;
        if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & moved)
            wrestler_set_state_now(w, state::DropDown);
        return;
    }
    default:
        return;
    }
}

// N64 0x8012D0D0: the worker of states 0x9E and 0x9F, given the context block (0x801588F0).
// - Step 0: with flags40 0x08: paired (flags86 0x4000): placed, flags40 0x08 -> 0x10, animation 5725 mode 2,
//   to step 1 and stop; otherwise a turn of a sixth of the way to turn_step each frame, flags40 0x08 -> 0x30,
//   animation 5723. Without flags40 0x08: paired: placed, flags40 0x20 cleared, 0x10 set, animation 5726;
//   otherwise the turn, flags40 0x20 cleared, 0x18 set, animation 5724. Mode 3, on into step 1.
// - Step 1: flags40 0x01; paired: slide, to step 2 when done; otherwise turn by turn_step until aux_timer
//   reaches 6, then step 2.
// - Step 2: hold in bounds (2.0), the move's events.
void state_9E_through_ropes_out_of_ring_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->flags40 & flags40::InRing) {
            if (w->flags86 & flags86::RunToApron) {
                pair_scripted_place(w, nullptr, 0);
                g_cur_wrestler->flags40 &= (u16)~flags40::InRing;
                g_cur_wrestler->flags40 |= flags40::OnApron;
                wrestler_set_anim(g_cur_wrestler, 5725, 2);
                g_cur_wrestler->state_step++;
                return;
            }
            s32 diff = angle_diff(w->turn_step, w->facing);  // angle_diff
            g_cur_wrestler->turn_step = diff / 6;
            g_cur_wrestler->aux_timer = 0;
            g_cur_wrestler->flags40 &= (u16)~flags40::InRing;
            g_cur_wrestler->flags40 |= (flags40::OnApron | flags40::OnFloor);
            anim = 5723;
        } else if (w->flags86 & flags86::RunToApron) {
            pair_scripted_place(w, nullptr, 0);
            g_cur_wrestler->flags40 &= (u16)~flags40::OnFloor;
            g_cur_wrestler->flags40 |= flags40::OnApron;
            anim = 5726;
        } else {
            s32 diff = angle_diff(w->turn_step, w->facing);  // angle_diff
            g_cur_wrestler->turn_step = diff / 6;
            g_cur_wrestler->aux_timer = 0;
            g_cur_wrestler->flags40 &= (u16)~flags40::OnFloor;
            g_cur_wrestler->flags40 |= (flags40::InRing | flags40::OnApron);
            anim = 5724;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1:
        g_cur_wrestler->flags40 |= flags40::Busy;
        w = g_cur_wrestler;
        if (w->flags86 & flags86::RunToApron) {
            if (!(u8)pair_slide_step(w, nullptr))
                return;
        } else {
            g_cur_wrestler->facing = angle_add(w->facing, w->turn_step);  // angle_add
            g_cur_wrestler->aux_timer++;
            if (g_cur_wrestler->aux_timer < 6)
                return;
        }
        g_cur_wrestler->state_step++;
        return;
    case 2:
        apron_keep_in_bounds(ctx, 2.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012D340: picks the ring side for a d-pad press `sides` against w's facing.
// - A diagonal (by dpad_diagonal_quadrant) gives side 0..3 (up-right, down-right, down-left, up-left), moved on
//   by one when the side's angle is 513..1535 off the facing.
// - A straight press gives 0..3 (up, right, down, left).
// - With hit_flags bit 0x200000 the side counts when its angle is within 226 of the facing, otherwise when it is
//   1821 or more away.
// - When it counts, dir = side and 1 is returned, else 0.
s32 knockdown_dir_from_zone(Wrestler *w, u16 sides) {
    u16 held = sides;
    s32 side = 0;  // ? s1 is not set on entry: when `held` matches none of the values below the original keeps
                   // the caller's s1 (state_38_knocked_back: 0x20000, same as 0 in every use; run_step and
                   // state_30_knocked_down_body: the context block pointer). Only a keep_in_bounds result outside the
                   // single sides and the four diagonal pairs (e.g. 0x300, or extra low bits) gets there.
    if ((s16)dpad_diagonal_quadrant(held) != -1) {
        if (held == (btn::DUp | btn::DRight))
            side = 0;
        if (held == (btn::DDown | btn::DRight))
            side = 1;
        if (held == (btn::DDown | btn::DLeft))
            side = 2;
        if (held == (btn::DUp | btn::DLeft))
            side = 3;
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side), w->facing);  // angle_diff
        if ((u32)(abs_i(diff) - 513) < 1023)
            side = (side + 1) & 0x3;
    } else {
        if (held == btn::DUp)
            side = ring_side::Far;
        if (held == btn::DRight)
            side = ring_side::Right;
        if (held == btn::DDown)
            side = ring_side::Near;
        if (held == btn::DLeft)
            side = ring_side::Left;
    }
    s32 angle_off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side), w->facing));
    u32 near_bit = (w->hit_flags >> 21) & 0x1;  // hit_flags 0x200000
    if (near_bit & (u32)(angle_off < 227)) {
        w->dir = (s16)side;
        return 1;
    }
    if ((near_bit ^ 0x1) & (u32)!(angle_off < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x8012D498: keeps the current wrestler in bounds during the apron / ring-edge states, given the context
// block (0x801588F0) and a scale. The side mask is 3072 for an odd dir, else 768.
// - With flags40 0x80 (outside): ring_zone = dir, pushed apart (768, 4.0) when the opponent also has flags40
//   0x80, kept in bounds (1.0, mask | 0x2000, 0) and +0x88 = mask & the result.
// - Otherwise: pushed apart (mask, 4.0) and kept in bounds with flags40 0x08 set for the call (scale, mask,
//   0xFFFFE), location restored after.
void apron_keep_in_bounds(u32 ctx, f32 scale) {
    (void)ctx;  // read through the context globals: self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;
    u16 dir = (u16)w->dir;
    u32 side_mask = (dir & 0x1) ? 3072 : 768;
    if (w->flags40 & flags40::CageWall) {
        w->ring_zone = (s16)dir;
        if (g_cur_opponent->flags40 & flags40::CageWall)
            wrestler_move_step_b(g_cur_wrestler, 768, 4.0f);
        u32 kept = keep_in_bounds_self(g_cur_wrestler, 1.0f, (s32)(side_mask | 0x2000), 0);
        g_cur_wrestler->dpad_held = side_mask & kept;  // No Mercy's dpad_held word
        return;
    }
    wrestler_move_step_b(w, side_mask, 4.0f);
    u16 saved_place = g_cur_wrestler->flags40;
    g_cur_wrestler->flags40 = (u16)(saved_place | flags40::InRing);
    keep_in_bounds_self(g_cur_wrestler, scale, (s32)side_mask, 0xFFFFE);
    g_cur_wrestler->flags40 = saved_place;
}

// N64 0x8012D588: 1 when w's flags_e9 has 0x03, otherwise 1 when the match rules have neither 0x400 nor 0x04
// (a drop to the floor counts as legal).
s32 may_leave_ring(Wrestler *w) {
    if (w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn))
        return 1;
    return (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0;
}

// No N64 address: accessors for strike_hit_test. A wrestler's body points are 16-byte entries from +0x9C (entry 1
// is point_120 at +0xAC, entry 5 at +0xEC); each slot's point radii are an f32 row of 25 at 0x8016EEF0 + 100 x slot.
static const Vec3 *body_point_8012D8E0(Wrestler *w, s32 point) {
    return (const Vec3 *)((u8 *)w + 0x9C + 16 * point);
}
static f32 body_radius_8012D8E0(s32 slot, s32 point) {
    return mem_f32(A_JOINT_RADIUS + 100 * slot + 4 * point);
}

// N64 0x8012D8E0: the wrestler a strike of kind `kind` reaches this frame: a slot, or -1.
// - Only inside the hit window (anim_frame from +0x430 to +0x431).
// - The candidates come from hit_candidates(w, kind, list) (-1 ended, the current opponent first).
// - Kind 2: the current opponent sharing place bit 0x28. Kinds 4 / 20: the first candidate.
// - Kind 3 (a held weapon): the two places line up, the bodies within 350, then the weapon's centre and
//   half-length (weapon_tip_point) against the target's points 1 and 5.
// - Kinds 5-16 / 26: places line up, bodies within 180, then each attacking point of the move's three joint
//   lists (0x8014E3D8 by the move's bytes +13..+15) against the target's points 1 and 5 (summed radii); for
//   kinds 5 / 8 / 9 / 12 / 26 also within the radius in height unless on the last hit frame against a
//   target with flags40 0x200.
// - Kinds 1 / 17 / 18 / 19 / 21 / 22: places line up, bodies within 180, then per move byte a pair of points
//   (a limb's two ends for some bytes) against the target's points 1 and 5.
// - Kind 27: bodies within 180, then the move's three points against point 1 with 2/3 of its radius.
// - Kinds 23 / 24 / 25: the move's three points against the target points of lists 0x8014E430 (1 entry),
//   0x8014E434 (3) and 0x8014E438 (7), each also within the radius in height.
s32 strike_hit_test(Wrestler *w, s16 kind) {
    if (w->anim_frame < w->anim_player[8])  // before the hit window
        return -1;
    if (w->anim_player[9] < w->anim_frame)  // after it
        return -1;
    s8 list[8];  // sp+16
    hit_candidates(w, kind, list);
    if (list[0] == -1)
        return -1;
    // sp+24 / sp+40: the attacking pair of points (16 bytes each). ? The original does not set them before the
    // first row whose move byte falls outside 1-19 (kinds 1 / 17-22) and reads its stack there; zeroed here.
    Vec4 a = {}, b = {};
    s16 n = 0;
    do {
        s32 target_slot = list[n];
        // The original does not check the slot.
        if ((u32)target_slot >= 4) WM_UNDECOMPILED("strike_hit_test: candidate slot out of range");
        Wrestler *o = &g_wrestlers[target_slot];
        switch (kind) {
        case 2:  // the current opponent in the ring or on the floor with us
            if (o->slot == w->opponent && ((w->flags40 & o->flags40) & (flags40::InRing | flags40::OnFloor)))
                return o->slot;
            break;
        case 4:
        case 20:
            return o->slot;
        case 3: {  // the held weapon
            u16 place = w->flags40;
            if (!((place & flags40::InRing) && (o->flags40 & (flags40::InRing | flags40::OnApron)))) {
                if (!(place & flags40::OnFloor))
                    break;
                if (!(o->flags40 & (flags40::OnApron | flags40::OnFloor)))
                    break;
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 350.0f, nullptr))
                break;
            f32 reach = weapon_tip_point(w, (Vec3 *)&a) + body_radius_8012D8E0(o->slot, 1);
            if ((u8)vec_xz_within((const Vec3 *)&a, &o->point_120, reach, nullptr))
                return o->slot;
            reach = weapon_tip_point(w, (Vec3 *)&a) + body_radius_8012D8E0(o->slot, 5);
            if ((u8)vec_xz_within((const Vec3 *)&a, body_point_8012D8E0(o, 5), reach, nullptr))
                return o->slot;
            break;
        }
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        case 26: {  // the move's joint lists
            u16 place = w->flags40;
            if (!((place & flags40::InRing) && (o->flags40 & (flags40::InRing | flags40::OnApron)))) {
                if (!((place & flags40::OnApron) && (o->flags40 & (flags40::InRing | flags40::OnApron | flags40::OnFloor)))) {
                    if (!(place & flags40::OnFloor))
                        break;
                    if (!(o->flags40 & flags40::OnFloor))
                        break;
                }
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            s16 kind_index = (s16)(kind - 5);
            bool in_table = (u32)(s32)kind_index < 22;  // always so for the kinds that come here
            // What a touch does by kind - 5 (the two tables 0x80151CC0 / 0x80151D18 agree): 0 check the height,
            // 1 hit, 2 no hit.
            s32 rule = 2;
            switch (kind_index) {
            case 0: case 3: case 4: case 7: case 21: rule = 0; break;
            case 1: case 2: case 5: case 6: case 8: case 9: case 10: case 11: rule = 1; break;
            default: rule = 2; break;
            }
            for (s16 row = 0; row < 3; row++) {
                u32 joints = mem_u32(0x8014E3D8 + 4 * mem_s8(w->move + 13 + row));  // the row's point list
                for (u32 entry_at = joints; mem_s8(entry_at) != -1; entry_at++) {
                    s32 point = mem_s8(entry_at);
                    f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 1);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), &o->point_120, reach, nullptr) && in_table) {
                        if (rule == 1)
                            return o->slot;
                        if (rule == 0) {
                            if (w->anim_frame == w->anim_player[9] && (o->flags40 & flags40::Down))
                                return o->slot;
                            if (absf(body_point_8012D8E0(w, point)->y - o->point_120.y) < reach)
                                return o->slot;
                        }
                    }
                    reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 5);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), body_point_8012D8E0(o, 5), reach, nullptr)
                        && in_table) {
                        if (rule == 1)
                            return o->slot;
                        if (rule == 0) {
                            if (w->anim_frame == w->anim_player[9] && (o->flags40 & flags40::Down))
                                return o->slot;
                            if (absf(body_point_8012D8E0(w, point)->y - body_point_8012D8E0(o, 5)->y) < reach)
                                return o->slot;
                        }
                    }
                }
            }
            break;
        }
        case 1: case 17: case 18: case 19: case 21: case 22: {  // a pair of points per move byte
            u16 place = w->flags40;
            if (!((place & flags40::InRing) && (o->flags40 & (flags40::InRing | flags40::OnApron)))) {
                if (!((place & flags40::OnApron) && (o->flags40 & (flags40::InRing | flags40::OnApron | flags40::OnFloor)))) {
                    if (!(place & flags40::OnFloor))
                        break;
                    if (!(o->flags40 & flags40::OnFloor))
                        break;
                }
            }
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                switch (point) {
                case 1: case 2: case 3: case 4: case 5: case 8: case 9: case 10: case 15: case 17: case 18:
                    a = wf<Vec4>(w, 0x9C + 16 * point);
                    b = wf<Vec4>(w, 0x9C + 16 * point);
                    break;
                case 6: a = w->joint_pts2[6]; b = w->joint_pts2[8]; break;   // points 31 / 33
                case 7: a = w->joint_pts2[7]; b = w->joint_pts2[6]; break;   // points 32 / 31
                case 11: a = w->joint_pts2[11]; b = w->joint_pts2[9]; break;  // points 36 / 34
                case 12: a = w->joint_pts2[12]; b = w->joint_pts2[11]; break;  // points 37 / 36
                case 13: a = w->joint_pts2[13]; b = w->joint_pts2[15]; break;  // points 38 / 40
                case 14: a = w->joint_pts2[14]; b = w->joint_pts2[13]; break;  // points 39 / 38
                case 16: a = w->joint_pts2[16]; b = w->joint_pts2[17]; break;  // points 41 / 42
                case 19: a = w->joint_pts2[19]; b = w->joint_pts2[16]; break;  // points 44 / 41
                default: break;  // ? a / b keep the previous row's (or stale stack) points
                }
                f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 1);
                if ((u8)vec_xz_within((const Vec3 *)&a, &o->point_120, reach, nullptr))
                    return o->slot;
                if ((u8)vec_xz_within((const Vec3 *)&b, &o->point_120, reach, nullptr))
                    return o->slot;
                reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, 5);
                if ((u8)vec_xz_within((const Vec3 *)&a, body_point_8012D8E0(o, 5), reach, nullptr))
                    return o->slot;
                if ((u8)vec_xz_within((const Vec3 *)&b, body_point_8012D8E0(o, 5), reach, nullptr))
                    return o->slot;
            }
            break;
        }
        case 27: {  // the move's points against point 1 with 2/3 of its radius; no place test
            if (!(u8)vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                break;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                f64 part = (f64)body_radius_8012D8E0(o->slot, 1) * 0.6666666666666666;
                f32 reach = (f32)((f64)body_radius_8012D8E0(w->slot, point) + part);
                if ((u8)vec_xz_within(body_point_8012D8E0(w, point), &o->point_120, reach, nullptr))
                    return o->slot;
            }
            break;
        }
        case 23:
        case 24:
        case 25: {  // the move's points against a list of target points, also within the radius in height
            u32 targets = kind == 23 ? 0x8014E430u : kind == 24 ? 0x8014E434u : A_HIT_TARGET_JOINTS_25;
            // Kind 23's loop runs once (the asm's blez on (k + 1) << 16), 24's three times, 25's seven.
            s16 count = kind == 23 ? 1 : kind == 24 ? 3 : 7;
            for (s16 row = 0; row < 3; row++) {
                s32 point = mem_s8(w->move + 13 + row);
                for (s16 k = 0; k < count; k++) {
                    s32 target_point = mem_s8(targets + k);
                    f32 reach = body_radius_8012D8E0(w->slot, point) + body_radius_8012D8E0(o->slot, target_point);
                    if ((u8)vec_xz_within(body_point_8012D8E0(w, point), body_point_8012D8E0(o, target_point), reach,
                                          nullptr)) {
                        if (absf(body_point_8012D8E0(w, point)->y - body_point_8012D8E0(o, target_point)->y) < reach)
                            return o->slot;
                    }
                }
            }
            break;
        }
        default:
            break;
        }
        n++;
    } while (list[n] != -1);
    return -1;
}

// N64 0x8012E710: who a strike / grab of kind `kind` (0-27) could reach, into out[] (-1 ended, up to three).
// - By kind: an exclude mask and an include mask over flags40 | +0x58 << 16, and one state always accepted.
// - The loaded wrestlers other than itself (kind 0 also skips the partner).
// - The current opponent is moved to the front.
void hit_candidates(Wrestler *w, s32 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 exclude = 0;          // t0
    u32 include = 0xFFFFFFFFu;  // t3
    s32 accept_state = -1;    // a0
    switch ((s16)kind) {
    case 0:  // a grab
        if (w->flags78 & flags78::Grab) {
            exclude = 0x30013;
            include = 0x800;
        } else if (w->flags78 & flags78::FromApron) {
            exclude = 51;
        } else {
            exclude = (w->flags40 & flags40::InRing) ? 35 : 3;
            accept_state = state::LockupDefender;
        }
        break;
    case 1: case 3: case 10: case 13: case 21: case 22: case 23: case 24: case 25:
        exclude = 517;
        break;
    case 2: case 4: case 6: case 7: case 11: case 14:
        exclude = 5;
        include = 512;
        break;
    case 5: case 8: case 9: case 12: case 26: {
        s16 frame = w->anim_frame;
        if (!(frame < w->anim_player[8]) && frame < w->anim_player[9]) {
            exclude = 517;
            accept_state = state::CarryDefender;
            break;
        }
        if (frame != w->anim_player[9])
            return;  // the list stays empty
        if ((s16)kind == 9 || (s16)kind == 26 || w->anim_player[6] == 2) {
            exclude = 5;
            include = 512;
        } else {
            exclude = 517;
        }
        accept_state = state::CarryDefender;
        break;
    }
    case 15: case 16:
        exclude = 5;
        accept_state = state::CarryDefender;
        break;
    case 17: exclude = 565; break;
    case 18: exclude = 45; break;
    case 19: exclude = 541; break;
    case 20:
        exclude = 0x100005;
        include = 0x40000;
        break;
    case 27:
        exclude = 525;
        accept_state = state::ApronDodge;
        break;
    default:
        // ? The original leaves t0 (the exclude mask) unset for a kind outside 0-27.
        WM_UNDECOMPILED("hit_candidates: kind outside 0-27 reads an unset exclude mask");
    }
    s8 n = 0;  // t1
    for (s8 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // not loaded
            continue;
        u32 place = (u32)o->flags40 | ((u32)o->flags_58 << 16);
        if (o->state != (s16)accept_state) {
            if (place & exclude)
                continue;
            if (!(place & include))
                continue;
        }
        if ((s16)kind == 0 && i == w->partner)
            continue;
        out[n] = i;
        n++;
    }
    if (out[0] == -1)
        return;
    for (s8 i = 0;;) {
        if (out[i] == w->opponent) {
            if (i != 0) {
                s8 first = out[0];
                out[0] = out[i];
                out[i] = first;
            }
            return;
        }
        i++;
        if (out[i] == -1)
            return;
    }
}

// N64 0x8012E9DC: knocks over the ropes (state 0x7B) every loaded wrestler with flags40 0x10 (OnApron) and none
// of `loc_mask` whose point_120 is within 66 of w's, with hit_flags `flags | 0x20000` and w as pair_other.
void wrestlers_knock_off_apron(Wrestler *w, u32 loc_mask, u32 flags) {
    u32 hit_bits = flags | hit_flags::NoDamage;
    for (s16 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded
            continue;
        u16 place = other->flags40;
        if (!(place & flags40::OnApron))
            continue;
        if (loc_mask & place)
            continue;
        if (!(u8)vec_xz_within(&w->point_120, &other->point_120, 66.0f, nullptr))
            continue;
        wrestler_set_state_free(other, state::KnockedOverTopRope);
        other->hit_flags = hit_bits;
        other->pair_other = w->slot;
    }
}

// N64 0x8012FE34: a strike from a corner: move 207 placed at the corner's spot, a turn, the hit test and the
// strike.
// - Step 0: pos x / z from the corner spot table 0x8014E5D0 by dir, move 207 for its own slot, the style's
//   animation, stats_slot_count, stats_count_landed; next step.
// - Step 1: turn (341 a frame) to the corner angle (0x8014E610 by dir with the move's flag 0x100000, else
//   0x8014E620); next step once facing it.
// - Step 2: clears its frame bit; a kind-1 hit lands with flags 0x8000 (next step).
// - Steps 2 / 3: with the move's flag 0x4000, up to the last hit frame flags8a |= 0x40; move_event(1024).
void state_1A_corner_rebound_strike_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        Wrestler *w = g_cur_wrestler;
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8 * w->dir);  // the corner spots, x / z by dir
        w->pos.z = mem_f32(0x8014E5D4 + 8 * w->dir);
        wrestler_start_move(w, w->slot, 207);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        stats_slot_count(w, 0);
        stats_count_landed(w);
        w->state_step++;
        break;
    }
    case 1: {
        Wrestler *w = g_cur_wrestler;
        s32 angle;
        if (mem_u32(w->move + 0x1C) & 0x100000)
            angle = mem_s32(A_CORNER_OUT_ANGLES + 4 * w->dir);
        else
            angle = mem_s32(A_CORNER_IN_ANGLES + 4 * w->dir);  // No Mercy's A_CORNER_IN_ANGLES
        if ((u8)wrestler_turn_toward(w, angle, 341, 0))
            w->state_step++;
        break;
    }
    case 2:
    case 3: {
        if (g_cur_wrestler->state_step == 2) {
            // 0x8016EA7C: the frame bits (No Mercy's g_frame_bits); 0x8014EE38: each slot's bit
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
            s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 1);
            if (hit_slot != -1) {
                g_cur_wrestler->state_step++;
                // The original does not check the slot.
                if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_1A_corner_rebound_strike_body: hit slot out of range");
                strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], strike_flags::CornerRebound);
            }
        }
        Wrestler *w = g_cur_wrestler;
        if ((mem_u32(w->move + 0x1C) & 0x4000) && !(w->anim_player[9] < w->anim_frame))
            w->flags8a |= flags8a::Airborne;
        move_event(ctx, 1024);
        break;
    }
    default:
        break;
    }
}

// N64 0x8013005C: a strike handler: the move by place and input, the turn to the opponent, the hit test, the
// strike, the slide and keeping in bounds.
// - Step 0: move 200 (opponent in the ring with flags40 0x800 and flags86 0x28 both set, or in state 24),
//   204 (its frame_flags 0x8), else 196 (192 with own flags86 0x4); +2 unless 204 with input word 0x8000;
//   step 2.
// - Step 1: the move from the move record's +4, facing the opponent (ctx +0x38); next step and on into 2.
// - Step 2: the style's animation, stats_slot_count; with no wrestler having flags8c 0x10, the places line up,
//   both flags_e9 0x08, the opponent without flags40 0x200 and within 200 and 114 of facing: flags8c 0x10.
//   Next step and on into 3.
// - Step 3: clears its frame bit; a kind-1 hit lands with flags by move (200 / 202: 0x10; 204: 0x4000; else 8).
// - Steps 3 / 4: strike_slide, keep_in_bounds_self by place and state, move_event(0).
void state_07_running_shoulder_block_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        s32 move;
        bool chosen = false;
        if ((w->flags40 & o->flags40) & flags40::InRing) {  // both in the ring
            // ? lw of the word at +0x3C: its low half is flags86 (+0x3E)
            if ((o->flags40 & flags40::Running) && (o->flags86 & (flags86::ToCorner | flags86::Whipped)) == (flags86::ToCorner | flags86::Whipped)) {
                move = 200;
                chosen = true;
            } else if (o->state == state::SlumpedInCorner) {
                move = 200;
                chosen = true;
            } else if (o->frame_flags & frame_flags::HeldUpsideDown) {
                move = 204;
                chosen = true;
            }
        }
        if (!chosen)
            move = (w->flags86 & flags86::AtOpponent) ? 192 : 196;
        if ((s16)move != 204 && (g_cur_in_0a & btn::A))  // ctx +0x20
            move += 2;
        wrestler_start_move(w, g_cur_slot, (s16)move);
        wrestler_set_step(w, 2);
        break;
    }
    case 1:
    case 2:
    case 3:
    case 4: {
        s32 step = g_cur_wrestler->state_step;
        if (step == 1) {
            Wrestler *w = g_cur_wrestler;
            wrestler_start_move(w, g_cur_slot, mem_s16(w->move + 4));
            w->facing = mem_s32(ctx + 0x38);  // ctx +0x38: the facing to the opponent
            w->state_step++;
        }
        if (step <= 2) {
            Wrestler *w = g_cur_wrestler;
            wrestler_set_anim(w, anim_style(w, 0), 1);
            stats_slot_count(w, 0);
            s16 i;
            for (i = 0; i < 4; i++) {
                if (g_wrestlers[i].roster_id != -1 && (g_wrestlers[i].flags8c & flags8c::RunStrikeCamera))
                    break;
            }
            if (i == 4) {
                Wrestler *o = g_cur_opponent;
                u16 place = g_cur_wrestler->flags40;
                bool placed = (place & flags40::InRing) && (o->flags40 & (flags40::InRing | flags40::OnApron));
                if (!placed)
                    placed = (place & flags40::OnFloor) && (g_cur_opponent->flags40 & flags40::OnFloor);
                if (placed) {
                    Wrestler *a = g_cur_wrestler;
                    Wrestler *d = g_cur_opponent;
                    if (((a->flags_e9 & d->flags_e9) & flags_e9::Legal) && !(d->flags40 & flags40::Down)) {
                        f32 rec[4];  // sp+16: vec_xz_within's record, the angle in word 3
                        if ((u8)vec_xz_within(&a->point_120, &d->point_120, 200.0f, rec)) {
                            s32 angle;
                            std::memcpy(&angle, &rec[3], 4);
                            if (abs_i(angle_diff(g_cur_wrestler->facing, angle)) < 114)
                                g_cur_wrestler->flags8c |= flags8c::RunStrikeCamera;
                        }
                    }
                }
            }
            g_cur_wrestler->state_step++;
        }
        if (step <= 3) {
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
            s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 1);
            if (hit_slot != -1) {
                g_cur_wrestler->state_step++;
                s16 move = g_cur_wrestler->move_num;
                u32 flags;
                if (move == 202)
                    flags = strike_flags::RunningAtWhippedOrSlumped;
                else if (move < 203)
                    flags = move == 200 ? strike_flags::RunningAtWhippedOrSlumped : strike_flags::ShoulderBlock;
                else
                    flags = move == 204 ? strike_flags::RunningAtUpsideDown : strike_flags::ShoulderBlock;
                // The original does not check the slot.
                if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_07_running_shoulder_block_body: hit slot out of range");
                strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
            }
        }
        Wrestler *w = g_cur_wrestler;
        strike_slide(w);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // By state (jump table 0x80151F38): 0 none, 1 after the last hit frame wide, 2 always narrow.
            s32 rule;
            switch (w->state) {
            case state::RunningShoulderBlock:
            case state::StrongStrike:
            case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack:
            case state::WeaponGroundAttack:
            case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold:
            case state::BareHandedGroundAttack:
            case state::RunningGroundAttack:
                rule = 1;
                break;
            case state::RunningWeaponStrike:
            case state::Strike:
            case state::WeaponSwingLight:
            case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                rule = 2;
                break;
            case state::CornerReboundStrike: rule = 3; break;
            default: rule = 0; break;
            }
            if (rule == 3) {
                // State 26: narrow only after the last hit frame, else nothing.
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
            } else if (rule == 1) {
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
            } else if (rule == 2) {
                keep_in_bounds_self(w, 2.0f, 0, 14);
            }
        }
        move_event(ctx, 0);
        break;
    }
    default:
        break;
    }
}

// N64 0x801304B0: a strike handler for states 31 / 32 / 33: the move by state, the hit test of the state's
// kind, the strike, the slide and keeping in bounds.
// - Step 0: move 218 (state 31), 219 (32), 220 / 221 (33, with flags8a 0x4); the style's animation,
//   stats_slot_count; next step and on into 1.
// - Step 1: clears its frame bit; a hit of kind 17 / 19 / 18 (states 31 / 32 / 33) lands with flags 32 / 64 /
//   128 (next step).
// - Steps 1 / 2: wrestler_slide(2), keep_in_bounds_self(2, 0, 14), move_event(0).
void state_1F_apron_strike_into_ring_body(u32 ctx) {
    s32 step = g_cur_wrestler->state_step;  // ctx +0x08
    if (step < 0 || step > 2)
        return;
    if (step == 0) {
        Wrestler *w = g_cur_wrestler;
        s16 cur_state = w->state;
        s32 move = 0;
        if (cur_state == state::ApronStrikeDownToFloor) {
            move = 219;
        } else if (cur_state < state::ApronStrikeAlongApron) {
            if (cur_state == state::ApronStrikeIntoRing)
                move = 218;
            else
                WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale a2 as the move");
        } else if (cur_state == state::ApronStrikeAlongApron) {
            move = (w->flags8a & flags8a::CounterClockwise) ? 221 : 220;
        } else {
            WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale a2 as the move");
        }
        wrestler_start_move(w, g_cur_slot, (s16)move);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        stats_slot_count(w, 0);
        w->state_step++;
    }
    if (step <= 1) {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s16 cur_state = g_cur_wrestler->state;
        s32 kind = 0;
        if (cur_state == state::ApronStrikeDownToFloor)
            kind = 19;
        else if (cur_state == state::ApronStrikeIntoRing)
            kind = 17;
        else if (cur_state == state::ApronStrikeAlongApron)
            kind = 18;
        else
            WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale s1 as the hit kind");
        s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, (s16)kind);
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            s16 state_at_hit = g_cur_wrestler->state;
            u32 flags = 0;
            if (state_at_hit == state::ApronStrikeDownToFloor)
                flags = strike_flags::ApronToFloor;
            else if (state_at_hit == state::ApronStrikeIntoRing)
                flags = strike_flags::ApronIntoRing;
            else if (state_at_hit == state::ApronStrikeAlongApron)
                flags = strike_flags::ApronAlong;
            else
                WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: state other than 31-33 passes a stale s2 as the strike flags");
            // The original does not check the slot.
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_1F_apron_strike_into_ring_body: hit slot out of range");
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
        }
    }
    wrestler_slide(g_cur_wrestler, 2.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
    move_event(ctx, 0);
}

// N64 0x8013854C: a defender's side of a turning grapple (takes the context block: +0x08 the wrestler, +0x0C the
// opponent).
// - In short: step 0 takes the defender animation and the opponent's style animation; step 1 turns the facing
//   by turn_step (moving by step_vec while the opponent has flags78 0x400) for slide_frames frames, then snaps
//   to lockup_facing; step 2 runs the move's events up to 0x1A00.
// - Step 0: grapple_defender_anim, count_timer 0, anim_style(opponent, 1) with mode 2, step 1, and on into step 1.
// - Step 1: count_timer + 1; past slide_frames the facing becomes lockup_facing and step 2; else (opponent
//   flags78 0x400: wrestler_translate_xz with step_vec) the facing turns by turn_step (angle_add: angle add).
// - Step 2: move_event(ctx, 0x1A00).
void state_A7_running_corner_grapple_defender_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        grapple_defender_anim(g_cur_wrestler, g_cur_opponent);  // ctx +0x0C
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->count_timer++;
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        s32 done;
        // count_timer is read signed (lh) here.
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            done = 1;
        } else {
            if (o->flags78 & flags78::AttackerOnApron)
                wrestler_translate_xz(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);  // facing + turn_step, wrapped to 12 bits
            done = 0;
        }
        if (done)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x80138B14: on the state steps whose bit is set in step_mask (bit 1 << state_step, low 16 bits). Takes the
// context block.
// - With the opponent in state opp_state and the wrestler's anim_frame not past its +0x439 frame: sets flags8a
//   0x2000 and stops.
// - Otherwise: sets flags8a 0x2000 when pose_lying, then (push_index != -1) pushes the wrestler apart from the
//   others with the scale from the f32 table at 0x8014E680 (mask 0, exclude -1, mode 1).
void state_move_step(u32 ctx, s32 opp_state, s32 push_index, s32 step_mask) {
    (void)ctx;  // only its +0x08 / +0x0C (g_cur_wrestler / g_cur_opponent) are read
    s16 step = g_cur_wrestler->state_step;
    u32 bit = 1;
    for (s16 i = 0; i < step;) {  // bit = 1 << state_step
        i++;
        bit <<= 1;
    }
    if (((u32)step_mask & bit & 0xFFFF) == 0)
        return;
    if (g_cur_opponent->state == (s16)opp_state) {
        Wrestler *w = g_cur_wrestler;
        if (!((s32)w->anim_player[17] < (s32)w->anim_frame)) {  // +0x439: a u8 frame number
            w->flags8a |= flags8a::InMove;
            return;
        }
    }
    if ((s8)pose_lying(g_cur_wrestler) != 0)
        g_cur_wrestler->flags8a |= flags8a::InMove;
    if ((s16)push_index != -1)
        wrestler_push_apart(g_cur_wrestler, mem_f32(A_PUSH_SPEEDS + 4u * (u32)(s32)(s16)push_index), 0, -1, 1);  // push scales, [0] = 1.0
}

// N64 0x80139CCC: the first ring corner (0..3, the (x, z) f32 pairs at 0x8014E5B0) within reach of a point
// (vec_xz_within), or -1.
// - The point is w's point_120 when point is null.
// - The reach by mode: 0 -> 31 x sqrt 2, 1 -> 40 x sqrt 2, 2 -> 52 x sqrt 2, 3 -> 70 x sqrt 2.
s32 nearest_corner(Wrestler *w, Vec3 *point, s32 mode) {
    f32 reach;
    switch ((s16)mode) {
    case 0: reach = 43.84062194824219f; break;  // 0x422F5CCC
    case 1: reach = 56.56854248046875f; break;  // 0x42624630
    case 2: reach = 73.53910827636719f; break;  // 0x42931406
    case 3: reach = 98.99494934082031f; break;  // 0x42C5FD6A
    default:
        // ? the original goes on with f20 (the caller's value) unset
        WM_UNDECOMPILED("mode outside 0-3: the reach register is left unset");
        reach = 0.0f;
        break;
    }
    // sp+16: a 16-byte copy of the point (point_120 plus the word at +0xB8, or 16 bytes from point); only the
    // first 12 reach vec_xz_within, so the fourth word is not copied here.
    Vec3 target;
    if (point == nullptr)
        target = w->point_120;
    else
        target = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+32
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves sp+36 unwritten; vec_xz_within reads x and z only
        corner.z = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i + 4u);
        if ((s8)vec_xz_within(&corner, &target, reach, nullptr) != 0)
            return i;
    }
    return -1;
}

// N64 0x80139EB0: angle add: (a + b) wrapped to a signed 12-bit angle (-2048 .. 2047).
s32 angle_add(s32 a, s32 b) {
    s32 sum = a + b;
    s32 angle = sum & 0xFFF;
    if (sum & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x80139F9C: angle difference: a - b, brought back by 4096 toward zero when its size is over 2048.
s32 angle_diff(s32 a, s32 b) {
    s32 diff = a - b;
    s32 size = diff >= 0 ? diff : -diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    return diff;
}

// N64 0x80139FCC: out = b - a, written x, z, then y.
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x8013A05C: the length (sqrt(dx^2 + dz^2)) and the 12-bit angle (atan2f_n64(dx, dz) x 4096 / 2pi,
// truncated) of an (x, z) offset.
void vec_xz_len_angle(f32 dx, f32 dz, f32 *dist, s32 *angle) {
    *dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    *angle = (s32)((f64)radians * 651.8986469044033);  // 0x80153348
}

// N64 0x8013A150: the (x, z) step from one point to another over a number of frames: out.x / out.z = (to - from)
// divided by frames (not divided when frames is 0). out.y is not written.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if ((s16)frames != 0) {
        f32 count = (f32)(s32)(s16)frames;
        f32 x = out->x / count;
        f32 z = out->z / count;
        out->x = x;
        out->z = z;
    }
}

// N64 0x8013A1A8: the horizontal offset from one point to another: fills a 4-word record { dx, the xz distance,
// dz, the 12-bit angle as an s32 } and copies it to out when out is not null; returns the distance.
f32 vec_xz_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x80153358
    if (out != nullptr) {
        out[0] = dx;
        out[1] = dist;
        out[2] = dz;
        std::memcpy(&out[3], &angle, 4);  // the angle word, stored as an integer
    }
    return dist;
}

// N64 0x8013A258: the 12-bit angle from one point to another in the xz plane (vec_xz_offset's angle without
// the record; the distance is still worked out and dropped).
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);  // stored to the stack record and not used
    (void)dist;
    return (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x80153360
}

// N64 0x8013D9B0: moves a wrestler by a step on x / z only: pos, then entries 1-19 of two 16-byte point
// lists (from +0x9C and from +0x22C; entry 0 of each is skipped). The y of the step is never read.
// (No Mercy's wrestler_translate does the same for pos and its joints, x / y / z.)
void wrestler_translate_xz(Wrestler *w, const Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    for (s16 i = 1; i < 20; i++) {
        // 16-byte stride from +0x9C (entry 1 is point_120 at +0xAC, entries 2-19 joints[0..17]) and joint_pts2 (+0x22C)
        u32 offset = (u32)((s32)i * 16);
        wf<f32>(w, 156 + offset) = wf<f32>(w, 156 + offset) + step->x;
        wf<f32>(w, 164 + offset) = wf<f32>(w, 164 + offset) + step->z;
        wf<f32>(w, 556 + offset) = wf<f32>(w, 556 + offset) + step->x;
        wf<f32>(w, 564 + offset) = wf<f32>(w, 564 + offset) + step->z;
    }
}

// N64 0x8013DA40: moves a wrestler by a step on x / z / y: pos (x, z, then y), then entries 1-19 of the two
// 16-byte point lists at +0x9C and +0x22C (x, z, then y of each). As wrestler_translate_xz with y.
// (No Mercy's wrestler_translate.)
void wrestler_translate(Wrestler *w, Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    w->pos.y = w->pos.y + step->y;
    for (s16 i = 1; i < 20; i++) {
        // ? 16-byte stride, as wrestler_translate_xz
        u32 offset = (u32)((s32)i * 16);
        wf<f32>(w, 156 + offset) = wf<f32>(w, 156 + offset) + step->x;
        wf<f32>(w, 164 + offset) = wf<f32>(w, 164 + offset) + step->z;
        wf<f32>(w, 160 + offset) = wf<f32>(w, 160 + offset) + step->y;
        wf<f32>(w, 556 + offset) = wf<f32>(w, 556 + offset) + step->x;
        wf<f32>(w, 564 + offset) = wf<f32>(w, 564 + offset) + step->z;
        wf<f32>(w, 560 + offset) = wf<f32>(w, 560 + offset) + step->y;
    }
}

// N64 0x8013DCCC: which way along the ring side the held d-pad / stick bits point, by the wrestler's
// ring_zone: 1 when they meet the zone's first mask (u16 table 0x8014EE94), else 2 when they meet its
// second (0x8014EE9C), else 0. (No Mercy's side_input_check, per its callers' notes.)
s32 side_input_check(Wrestler *w, u16 held) {
    s32 zone_offset = (s32)w->ring_zone * 2;
    if (mem_u16((u32)(A_SIDE_LEFT_DPAD + zone_offset)) & held)
        return 1;
    return (mem_u16((u32)(A_SIDE_RIGHT_DPAD + zone_offset)) & held) ? 2 : 0;
}

// N64 0x8013DD0C: the angle from the wrestler's point_120 to a ring corner (the (x, z) f32 pairs at
// 0x8014E5B0), by vec_xz_angle.
s32 angle_to_corner(Wrestler *w, s32 corner) {
    u32 row = (u32)((s32)(s16)corner * 8);
    f32 x = mem_f32(A_RING_CORNERS + row) - w->point_120.x;  // the ring corners, (x, z) f32 pairs
    f32 z = mem_f32(A_RING_CORNERS_Z + row) - w->point_120.z;
    return vec_xz_angle(x, z);
}

// N64 0x8013F0CC: the escape count of one held down: a frame off, a second with a mash step (mash_count
// result 1).
// - Returns 1 once the count is below 0, unless `stay` (low byte) holds it, which sets it to 0.
// - No caller found in the asm. Like recover_tick_ground (0x8013F15C) without its 3-in-4 frame back, and
//   out at < 0 rather than <= 0.
s32 recover_tick_stay(Wrestler *w, u16 pressed, s32 stay) {
    w->escape = (s16)(w->escape - 1);  // lhu / sh
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    if (w->escape >= 0)
        return 0;
    if ((s8)stay != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x8013F620: the body of state 0x91 (grapple from the floor, attacker), passed the context block
// 0x801588F0: the animation and slide, then kept in bounds with the opponent and the move's events.
// (No Mercy's state_86_floor_grapple_attacker, per state_91's notes.)
// - Step 0: floor_grapple_anim, stats_slot_count 84, stats_count_landed, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: state_bounds(self, opponent, none, 0), move_event 0.
void state_91_grapple_from_floor_attacker_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        floor_grapple_anim(ctx);
        stats_slot_count(g_cur_wrestler, 84);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2:
        state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x0C
        move_event(ctx, 0);
        break;
    default:
        break;
    }
}

// N64 0x8013F828: the body of state 0xA0 (grapple from the floor at one on the apron, attacker), passed the
// context block 0x801588F0: the animation and slide, then the move's events.
// (No Mercy's state_9C_floor_to_apron_grapple, per state_A0's notes.)
// - Step 0: floor_grapple_anim, stats_slot_count 84, stats_count_landed, then on to step 1 at once.
// - Step 1: floor_grapple_slide; when it is done, step 2.
// - Step 2: move_event 8192.
void state_A0_grapple_from_floor_to_apron_attacker_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
        floor_grapple_anim(ctx);
        stats_slot_count(g_cur_wrestler, 84);
        stats_count_landed(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            g_cur_wrestler->state_step++;
        break;
    case 2:
        move_event(ctx, 8192);
        break;
    default:
        break;
    }
}

// N64 0x801415E8: the drop-down spot outside the ring side `dir` (pair_scripted_place).
// - First 170 out along the side: dir 0: z = 170; 1: x = 170; 2: z = -170; 3: x = -170 (other values: nothing).
// - When the other is on the cage wall (flags40::CageWall, 0x80) on the same side, below y 400 and within 20 along the side:
//   moved 20 past it (away from it).
// - Then pulled back 40 towards the middle when that puts it more than 185 along the side.
// - Along the side is z for an odd dir, x for an even one.
void cage_drop_down_target(Wrestler *w, Wrestler *other, Vec3 *target) {
    switch (w->dir) {
    case ring_side::Far: target->z = 170.0f; break;
    case ring_side::Right: target->x = 170.0f; break;
    case ring_side::Near: target->z = -170.0f; break;
    case ring_side::Left: target->x = -170.0f; break;
    default: break;
    }
    if (!(other->flags40 & flags40::CageWall))
        return;
    s16 dir = w->dir;
    if (other->ring_zone != dir)
        return;
    if (!((f64)other->point_120.y < 400.0))
        return;
    f32 along;
    if (dir & 1)
        along = other->point_120.z - w->point_120.z;
    else
        along = other->point_120.x - w->point_120.x;
    if (!((f64)absf(along) < 20.0))
        return;
    f64 gap = (f64)along;
    if (w->dir & 1) {  // lhu
        if (gap < 0.0)
            target->z = (f32)((f64)target->z + (gap + 20.0));
        else
            target->z = (f32)((f64)target->z - (20.0 - gap));
    } else {
        if (gap < 0.0)
            target->x = (f32)((f64)target->x + (gap + 20.0));
        else
            target->x = (f32)((f64)target->x - (20.0 - gap));
    }
    if (w->dir & 1) {  // lhu
        if (185.0 < (f64)absf(target->z)) {
            f64 z = (f64)target->z;
            target->z = (z < 0.0) ? (f32)(z + 40.0) : (f32)(z - 40.0);
        }
    } else {
        if (185.0 < (f64)absf(target->x)) {
            f64 x = (f64)target->x;
            target->x = (x < 0.0) ? (f32)(x + 40.0) : (f32)(x - 40.0);
        }
    }
}

// N64 0x80142390: starts a ground grapple's move on both.
// (No Mercy's ground_grapple_start, a static there, without its finisher-mode moves; the answer is
// move_num + 1, not the table's move + 1.)
// - The move from the s16 table 0x8014EF50 by ground_side 0x01 (+8 bytes), the victim's flags40 0x400 (+4) and
//   ground_side 0x02 (+2), under the victim's slot on a reversal (ground_side 0x10), else its own; then
//   stats_slot_count 0.
// - When it escapes (ground_side 0x08) or the victim's state_flags 0x10, the victim takes the answer (the
//   attacker's move_num + 1) and it returns 1.
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side = w->ground_side;
    u32 entry = 0x8014EF50;
    if (side & 0x01)
        entry = 0x8014EF58;
    if (o->flags40 & flags40::Sitting)
        entry += 4;
    if (side & 0x02)
        entry += 2;
    s32 slot;
    if (side & 0x10)  // a reversal: the victim's move
        slot = (s8)o->slot;
    else
        slot = (s8)w->slot;
    wrestler_start_move(w, slot, mem_s16(entry));
    stats_slot_count(w, 0);
    if ((w->ground_side & 0x08) || (o->state_flags & 0x10)) {
        wrestler_start_move(o, (s8)o->slot, (s16)(w->move_num + 1));  // lhu move_num
        return 1;
    }
    return 0;
}

// N64 0x801433AC: the idle clock (wrestler_update, each frame): while idle_flags 0x01, counts the slot's
// frames (u16 at 0x80166D60 + 2 * slot) and sets idle_flags 0x02 once past the limit (s16 table 0x8014EF68 by
// the s8 at 0x800B1360); otherwise clears 0x02 and the count.
void idle_timer(Wrestler *w) {
    u8 flags = w->idle_flags;
    if (flags & idle_flags::OutOfPlace) {
        u32 clock = (u32)(0x80166D60 + (s32)w->slot * 2);  // the slot's idle frames
        u16 frames = (u16)(mem_u16(clock) + 1);
        mem_w16(clock, frames);
        s8 setting = mem_s8(0x800B1360);  // ? a setting byte (indexes the limit table)
        s16 limit = mem_s16((u32)(0x8014EF68 + (s32)setting * 2));
        if (limit < (s16)frames)
            w->idle_flags |= idle_flags::OutOfPlaceTooLong;
    } else {
        w->idle_flags = (u8)(flags & (u8)~idle_flags::OutOfPlaceTooLong);
        mem_w16((u32)(0x80166D60 + (s32)w->slot * 2), 0);
    }
}

// N64 0x80130730: the A / B action start (state 0x22, the body of state_22_strike): reads how A / B was pressed
// and picks the follow-on state by place, or starts the weak strike and lands it.
// No Mercy: state_22_strike (0x80123288). Same shape, except:
// - No turning toward the opponent before the hit window in step 2; walk_step gets flags 0 (No Mercy 2).
// - The held-button branch tests the weapon (flags_ef 0x01, state 39) before the apron-to-floor strike (state 46,
//   from the floor at an opponent on the apron, same ring_zone, within 150 and facing its side), and the tap's
//   raised-place-to-floor test is the same shape (state 45, within 150).
// - The cage-wall strike is state 176 within 100; the strike at a runner is state 36 by flags40 0x800; the
//   corner / upside-down strikes are states 43 / 44 within 180.
// - The bounds are inlined (No Mercy strike_keep_in_bounds) with a per-state rule.
// - Step 0: clears the input history, then on into step 1.
// - Step 1: unless flags8a 0x80 (held while the animation runs) or on the apron (flags40 0x10), walks and turns
//   toward the opponent; then the press kind: A only (press_kind & 0x0C == 0x04) the grapple attempt (83,
//   step 1); held the strong strike (35), a weapon swing (39) or 46; a tap by place 176 / 38 / 45 / 36 / 43 / 44,
//   else move 172 / 174 (+1 with a direction), its style animation and step 2.
// - Step 2: clears its frame bit; a kind-1 hit lands with strike flags 1 (step 3).
// - Steps 2-3: the slide (2.0), the bounds by place and state, move_event(0).
void state_22_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        input_history_clear(g_cur_slot);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        if (w->flags8a & flags8a::FromTaunt) {
            if (!(w->anim_frames_left > 0))
                w->flags8a &= (u16)~flags8a::FromTaunt;
        }
        if (!(w->flags8a & flags8a::FromTaunt) && !(w->flags40 & flags40::OnApron)) {
            // ? the asm also loads the word at ctx +0x30 (the distance) into a3; walk_step takes three
            walk_step(ctx, g_cur_buttons, 0);                     // ctx +0x1C: buttons held
            wrestler_turn_toward(w, mem_s32(ctx + 0x38), 341, 512);  // ctx +0x38: the angle to the opponent
        }
        input_press_kind(g_cur_slot, &w->press_kind);
        u8 press = w->press_kind;
        if (!(press & 0x3))
            return;
        // ? lw of the word at +0x54 masked with 0x0C000000: the top byte is press_kind
        if ((w->press_kind & 0x0C) == 0x04) {  // A without B
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 grapple attempt
            w->state_step = 1;
            return;
        }
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        f32 dist = mem_f32(ctx + 0x30);  // ctx +0x30: the distance to the opponent
        if (press & 0x1) {  // held
            u16 place = w->flags40;
            if (place & flags40::OnApron) {  // on the apron
                apron_strike_start(ctx);
                return;
            }
            if (w->flags_ef & flags_ef::HoldingWeapon) {  // holding a weapon
                wrestler_set_state_now(w, state::WeaponSwingHard);  // 0x27: the hard weapon swing
                return;
            }
            if ((place & flags40::OnFloor) && (o->flags40 & flags40::OnApron) && w->ring_zone == o->ring_zone && (f64)dist < 150.0 &&
                abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
                // 0x8014E600: an s32 angle per ring side (the table after A_SIDE_ANGLES)
                wrestler_set_state_now(w, state::FloorStrongStrikeAtApronOpponent);  // 0x2E
                return;
            }
            wrestler_set_state_now(w, state::StrongStrike);  // 0x23 strong strike
            return;
        }
        u16 place = w->flags40;
        if (place & flags40::OnApron) {  // on the apron
            apron_strike_start(ctx);
            return;
        }
        if ((place & flags40::InRing) && (o->flags40 & flags40::CageWall) && (f64)dist < 100.0 &&
            abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)o->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
            wrestler_set_state_now(w, state::StrikeAtOpponentOnCageWall);  // 0xB0 strike at the cage wall
            return;
        }
        if (w->flags_ef & flags_ef::HoldingWeapon) {  // holding a weapon
            wrestler_set_state_now(w, state::WeaponSwingLight);  // 0x26: the light weapon swing
            return;
        }
        if ((w->flags40 & flags40::OnFloor) && (o->flags40 & flags40::OnApron) && w->ring_zone == o->ring_zone && (f64)dist < 150.0 &&
            abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), mem_s32(ctx + 0x38))) < 1024) {
            wrestler_set_state_now(w, state::FloorStrikeAtApronOpponent);  // 0x2D
            return;
        }
        if ((o->flags40 & flags40::Running) && (w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)) &&
            !(abs_i(angle_diff(w->facing, o->facing)) < 1537)) {
            wrestler_set_state_now(w, state::StrikeAtReturningWhippedRunner);  // 0x24: at a runner coming back head-on
            return;
        }
        if ((o->frame_flags & frame_flags::CornerSlumped) && (w->flags40 & o->flags40 & flags40::InRing) && (f64)dist < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentSlumpedInCorner);  // 0x2B: at one slumped in the corner
            return;
        }
        if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->flags40 & o->flags40 & flags40::InRing) && (f64)dist < 180.0) {
            wrestler_set_state_now(w, state::StrikeAtOpponentHeldUpsideDown);  // 0x2C: at one held upside down
            return;
        }
        s32 move = ((f64)dist < 100.0) ? 172 : 174;
        if (w->press_kind & 0x20)  // with a direction
            move++;
        wrestler_start_move(w, g_cur_slot, (s16)move);  // No Mercy wrestler_start_move
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    }
    case 2: {
        // 0x8016EA7C: the frame bits (No Mercy g_frame_bits); 0x8014EE38: each slot's bit
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s8 hit_slot = (s8)strike_hit_test(w, 1);  // the hit test, kind 1 (No Mercy strike_hit_test)
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_22_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 1);
        }
        [[fallthrough]];
    }
    case 3: {
        wrestler_slide(w, 2.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152108, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80130DAC: the strong strike (state 0x23, the body of state_23_strong_strike): the move by the press, the
// style animation, the hit test and the strike.
// No Mercy: state_23_strong_strike (0x801237A4).
// - No turning toward the opponent before the hit window; step 2 also counts the move (stats_count).
// - Step 4's push is strike_slide as No Mercy's; the bounds inlined.
// - Step 0: move 190 (press_kind 0x10), 188 (0x20), else 186; wrestler_set_step(2).
// - Step 1: the move record's follow-up (+4), then on into 2.
// - Step 2: the style animation (mode 3), stats_slot_count, then on into 3.
// - Step 3: clears its frame bit; a kind-1 hit lands with strike flags 2 (step 4).
// - Steps 3-4: strike_slide, the bounds by place and state, move_event(0).
void state_23_strong_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {  // jump table 0x801522A8
    case 0: {
        s32 move;
        if (w->press_kind & 0x10)
            move = 190;
        else if (w->press_kind & 0x20)
            move = 188;
        else
            move = 186;
        wrestler_start_move(w, g_cur_slot, move);
        wrestler_set_step(w, 2);
        return;
    }
    case 1:
        wrestler_start_move(w, g_cur_slot, mem_s16(w->move + 4));  // the move's follow-up
        w->state_step++;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_23_strong_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 2);
        }
        [[fallthrough]];
    }
    case 4: {
        strike_slide(w);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x801522C0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80130FE8: the strike at a whipped opponent coming back (state 0x24, the body of
// state_24_strike_at_returning_whipped_runner): move 205, flags8a 0x6000 throughout.
// No Mercy: state_24_strike_at_returning_whipped_runner (0x8012394C). Step 0 also counts the move (stats_count);
// the bounds inlined.
// - Step 0: move 205 for its own slot (the record's +0x00), the style animation (mode 3), stats_slot_count,
//   on into 1.
// - Step 1: clears its frame bit; a kind-1 hit lands with strike flags 4 (step 2).
// - Steps 1-2: the slide (4.0), the bounds by place and state, move_event(0).
void state_24_strike_at_returning_whipped_runner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->flags8a |= (flags8a::InMove | flags8a::Sliding);
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, w->slot, 205);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_24_strike_at_returning_whipped_runner_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 4);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 4.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152460, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801311E8: the get-up attack (state 0x25, the body of state_25_get_up_attack): move 217 and its strike.
// No Mercy: state_25_get_up_attack (0x80123A78). No turning toward the opponent before the hit window; step 0
// also counts the move (stats_slot_count); the bounds inlined.
// - Step 0: move 217, the style animation (mode 3), stats_slot_count, on into 1.
// - Step 1: clears its frame bit; a kind-1 hit lands with strike flags 0x100 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_25_get_up_attack_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, 217);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 1);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_25_get_up_attack_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 256);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152600, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801313EC: the ground attack at a downed opponent (states 0x28 / 0x6C / 0x6D, the body of
// state_28_weapon_ground_attack): the move, the hit test, the hit-while-down pairing and the escape count.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4).
// - State 40 takes anim 6251 / 6255 (flags_ef 0x02) with generic move 22 / 25 and stats_slot_count 73 instead
//   of a weapon family animation; no 0x6D weapon branch.
// - The hit copies the move with stats_count_landed(w) only (no weapon sound, DQ check or stats_slot_count).
// - The probe's slot is not range-checked; the bounds inlined.
// - Step 0: state 40 the animation above; else the move from 0x8014E550 (0x8014E558 for 109; +4 with the
//   opponent's flags40 0x400, which also sets state_counter 0x01; +2 with its flags8a 0x01), its style
//   animation and stats_slot_count 0. The opponent's escape grows by the hold frame (+0x431).
// - Step 1: clears its frame bit; a hit (kind 4 in state 40, else 2) copies the move, pairs the hit wrestler
//   with this one and puts it in 110 (0x6E); the opponent's escape shrinks by 30 less the frames to +0x42C (at
//   least 0); hits_taken cleared; step 2.
// - Steps 1-2: the slide by contact (8.0 / 4.0), flags8a 0x6000, the bounds by place and state, move_event(0).
void state_28_weapon_ground_attack_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s16 cur_state = w->state;
        if (cur_state == state::WeaponGroundAttack) {
            s32 anim, generic_move;
            if (w->flags_ef & flags_ef::WeaponKindBelow17) {
                anim = 6255;
                generic_move = 25;
            } else {
                anim = 6251;
                generic_move = 22;
            }
            wrestler_set_anim(w, anim, 3);
            wrestler_set_generic_move(w, generic_move);  // No Mercy wrestler_set_generic_move
            stats_slot_count(w, 73);
        } else {
            u32 entry = (cur_state == state::RunningGroundAttack) ? 0x8014E558u : 0x8014E550u;  // s16 x4: the move by the opponent's lie
            Wrestler *o = g_cur_opponent;  // ctx +0x0C
            if (o->flags40 & flags40::Sitting) {
                w->state_counter |= 0x1;
                entry += 4;
            }
            if (g_cur_opponent->flags8a & flags8a::FaceDown)
                entry += 2;
            wrestler_start_move(w, g_cur_slot, mem_s16(entry));
            wrestler_set_anim(w, anim_style(w, 0), 3);
            stats_slot_count(w, 0);
        }
        Wrestler *o = g_cur_opponent;
        o->escape = (s16)(o->escape + w->anim_player[9]);  // + the hold frame
        w->state_step++;
        return;
    }
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, (w->state == state::WeaponGroundAttack) ? 4 : 2);
        if (hit_slot != -1) {
            stats_count_landed(w);  // the move onto the hit one (No Mercy hit_move_copy)
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_28_weapon_ground_attack_body: hit slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            d->pair_other = (s8)(u8)g_cur_slot;  // lbu of ctx +0x00
            d->opponent = (s8)(u8)g_cur_slot;
            wrestler_set_state_now(d, state::HitWhileDown);  // 0x6E hit while down
            s32 frames_left = (s32)w->anim_player[4] - (s32)(u16)w->anim_frame;  // lbu - lhu
            s32 escape_cut = ((s16)frames_left < 30) ? 30 - frames_left : 0;
            Wrestler *o = g_cur_opponent;
            o->escape = (s16)(o->escape - escape_cut);
            w->hits_taken = 0;
            w->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        s8 contact = (s8)wrestler_probe_contact(w, nullptr, -1);
        if (contact != -1) {
            if ((u32)contact >= 4) WM_UNDECOMPILED("state_28_weapon_ground_attack_body: contact slot out of range");  // the original does not check
            if (g_wrestlers[contact].flags40 & flags40::Down) {  // lying
                if (!(w->anim_frame < (s32)w->anim_player[9]))
                    wrestler_slide(w, 8.0f);
                else if (w->state_counter & 0x1)
                    wrestler_slide(w, 4.0f);
            } else {
                w->flags8a |= (flags8a::InMove | flags8a::Sliding);
                wrestler_slide(w, 4.0f);
            }
        } else if ((s32)w->anim_player[9] < w->anim_frame) {
            wrestler_slide(w, 8.0f);
        }
        w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x801527A0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x801317EC: a swing (states 0x26 / 0x27, the body of state_26_weapon_swing_light): a fixed animation,
// a generic move by the animation, the hit test (kind 3) and the strike.
// No Mercy: state_26_weapon_swing_light (0x80123FDC).
// - The animation is 6249 / 6253 by flags_ef 0x02 (+1 in state 39), not a weapon family.
// - The generic move comes from the animation set (6249 20, 6250 21, 6253 23, 6254 24).
// - stats_slot_count 71 / 72; the slide (2.0) and the bounds after the hit test.
// - Step 0: the animation (mode 3), the generic move, stats_slot_count; step 1; return.
// - Step 1: a kind-3 hit (no frame-bit clear) lands with strike flags 0x200 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_26_weapon_swing_light_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 base_anim = (w->flags_ef & flags_ef::WeaponKindBelow17) ? 6253 : 6249;  // (-(bit != 0) & 0x186D) | 0x1869
        s32 anim = base_anim;
        s32 stats_kind;
        if (w->state == state::WeaponSwingHard) {
            anim = base_anim + 1;
            stats_kind = 72;
        } else {
            stats_kind = 71;
        }
        wrestler_set_anim(w, anim, 3);
        s32 generic_move = 0;  // the original leaves s1 stale on the (unreachable) default path
        switch (w->anim_id) {
        case 6249: generic_move = 20; break;
        case 6250: generic_move = 21; break;
        case 6253: generic_move = 23; break;
        case 6254: generic_move = 24; break;
        default:
            // Unreachable: wrestler_set_anim always stores its a1 at +0x08 (0x8013B780), so anim_id is one
            // of the four above. Were it reached, the caller's s1 would go to wrestler_set_generic_move.
            WM_UNDECOMPILED("state_26_weapon_swing_light_body: anim_id outside 6249/6250/6253/6254 passes a stale s1");
        }
        wrestler_set_generic_move(w, (s16)generic_move);  // No Mercy wrestler_set_generic_move
        stats_slot_count(w, stats_kind);
        w->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 3);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_26_weapon_swing_light_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 512);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152940, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80131A54: state 0x08's body: a fixed animation 6252 / 6256 (flags_ef 0x02) in mode 1 with generic move
// 41 / 42 and stats_slot_count 74, then the hit test (kind 3) and the strike (strike flags 0x400).
// - Step 0: the animation, the generic move, stats_slot_count; on into 1.
// - Step 1: a kind-3 hit (no frame-bit clear) lands with strike flags 0x400 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_08_running_weapon_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim, generic_move;
        if (w->flags_ef & flags_ef::WeaponKindBelow17) {
            anim = 6256;
            generic_move = 42;
        } else {
            anim = 6252;
            generic_move = 41;
        }
        wrestler_set_anim(w, anim, 1);
        wrestler_set_generic_move(w, generic_move);  // No Mercy wrestler_set_generic_move
        stats_slot_count(w, 74);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 3);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_08_running_weapon_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 1024);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152AE0, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80131C40: breaking up a pin or hold (states 0x29 / 0x2A, the body of state_29_break_up_pin_or_hold).
// No Mercy: state_29_break_up_pin_or_hold (0x801241E0).
// - Step 0 drops any weapon (weapon_release) and always takes move 0xDE / 0xDF (no weapon swing branch) with
//   stats_slot_count; no guest-referee branch.
// - A hit copies the move (stats_count_landed) instead of stats_count. No slide, as No Mercy's.
// - Step 0: drop the weapon, move 222 (223 in state 42), the style animation (mode 3), stats_slot_count;
//   step 1; return.
// - Step 1: clears its frame bit; a kind-20 hit frees the victim: a holder (+0x58 0x01) in state 140 (0x8C carry)
//   gets state_flags 0x04 and this one as pair_other, another holder state_flags 0x10; else the hit one's
//   opponent gets state_flags 0x10. hits_taken cleared; step 2.
// - Steps 1-2: the bounds by place and state, move_event(0).
void state_29_break_up_pin_or_hold_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        weapon_release(w);  // drop the weapon (No Mercy weapon_release)
        wrestler_start_move(w, g_cur_slot, (w->state == state::RunningBreakUpPinOrHold) ? 223 : 222);  // (-(state == 42) & 0xDF) | 0xDE
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 20);
        if (hit_slot != -1) {
            stats_count_landed(w);  // the move onto the hit one (No Mercy hit_move_copy)
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_29_break_up_pin_or_hold_body: hit slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            if (d->flags_58 & flags_58::Holding) {  // ? holding (No Mercy flags80 Holding)
                if (d->state == state::CarryAttacker) {  // 0x8C carry
                    d->state_flags |= 0x4;
                    d->pair_other = (s8)(u8)g_cur_wrestler->slot;  // lbu
                } else {
                    d->state_flags |= state_flags::BrokenUp;  // broken up
                }
            } else {
                if ((u32)d->opponent >= 4) WM_UNDECOMPILED("state_29_break_up_pin_or_hold_body: hit one's opponent slot out of range");  // the original does not check
                g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;  // broken up
            }
            g_cur_wrestler->hits_taken = 0;
            g_cur_wrestler->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152C80, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80131F10: the strike at an opponent slumped in the corner (state 0x2B, the body of
// state_2B_strike_at_opponent_slumped_in_corner): move 0xB0 (0xB1 with a direction), a kind-21 hit with strike
// flags 0x1000.
// No Mercy: state_2B_strike_at_opponent_slumped_in_corner (0x801244C0). Step 0 also counts the move
// (stats_count); the bounds inlined.
// - Step 0: the move, the style animation (mode 3), stats_slot_count; on into 1.
// - Step 1: clears its frame bit; a kind-21 hit lands with strike flags 0x1000 (step 2).
// - Steps 1-2: the slide (2.0), the bounds by place and state, move_event(0).
void state_2B_strike_at_opponent_slumped_in_corner_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, (w->press_kind & 0x20) ? 177 : 176);  // (-(bit != 0) & 0xB1) | 0xB0
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));  // its frame bit off
        s8 hit_slot = (s8)strike_hit_test(w, 21);
        if (hit_slot != -1) {
            w->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2B_strike_at_opponent_slumped_in_corner_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], 4096);
        }
        [[fallthrough]];
    }
    case 2: {
        wrestler_slide(w, 2.0f);
        if (w->flags40 & flags40::OnFloor) {  // on the floor
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152E20, by state - 7
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // past the hold frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80132128: the worker of the strike states (state_2C_strike_at_opponent_held_upside_down passes the
// context block 0x801588F0; the handler is shared by states 7, 8, 26, 34-44, 108, 109 by the bounds switch
// here): a strike at an opponent held upside down.
// - Step 0: the move (wrestler_start_move: 0xB3 with press_kind 0x20, else 0xB2), the style animation (mode 3),
//   stats_slot_count kind 0; on to step 1 in the same frame.
// - Step 1: the slot's frame bit off; the hit test (kind 22): a hit moves on and lands the strike
//   (strike_land flags 0x2000).
// - Steps 1-2: the slide (2.0), then the bounds: on the apron (flags40 0x20) scale 2.0 all joints; else by
//   the state: 7, 35-37, 40-42, 108, 109 scale 4.0 all joints past the hit window's last frame (+0x431), else
//   2.0 / joints 14; 8, 34, 38, 39, 43, 44 always 2.0 / 14; 26 2.0 / 14 past the hit window only; other
//   states no bounds. Then move_event 0.
void state_2C_strike_at_opponent_held_upside_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, g_cur_slot, (w->press_kind & 0x20) ? 0xB3 : 0xB2);  // ctx +0x00: the slot
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s8 hit_slot = (s8)strike_hit_test(g_cur_wrestler, 22);  // hit test, kind 22
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2C_strike_at_opponent_held_upside_down_body: hit slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], 0x2000);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        if (w->flags40 & flags40::OnFloor) {  // on the apron
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {  // jump table 0x80152FC0, states 7..109
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtReturningWhippedRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if ((s32)w->anim_player[9] < (s32)w->anim_frame)  // +0x431: the hit window's last frame
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight:
            case state::WeaponSwingHard: case state::StrikeAtOpponentSlumpedInCorner:
            case state::StrikeAtOpponentHeldUpsideDown:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < (s32)w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80132340: the worker of states 0x2D-0x2F (state_2D_floor_strike_at_apron_opponent passes the context
// block 0x801588F0; the three states share the handler): a strike by the state.
// - Step 0: the slot's frame bit off; state 45: animation 6590 and generic move 82; 46: 6591 / 83; 47:
//   6592 / 84 (animation mode 3); step 1.
// - Step 1: the hit test (kind 27): a hit moves on and lands the strike with flags 0x400000 (45), 0x800000
//   (46), 0x1000000 (47).
// - Steps 1-2: the slide (2.0), bounds 2.0 / joints 2, move_event 0.
void state_2D_floor_strike_at_apron_opponent_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s16 cur_state = w->state;
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        s32 anim = 0;  // 0 only so the unreachable path below is defined (the original leaves a1 / s1)
        s32 generic_move = 0;
        if (cur_state == state::FloorStrongStrikeAtApronOpponent) {
            anim = 6591;
            generic_move = 83;
        } else if (cur_state == state::FloorStrikeAtApronOpponent) {
            anim = 6590;
            generic_move = 82;
        } else if (cur_state == state::RunningFloorStrikeAtApronOpponent) {
            anim = 6592;
            generic_move = 84;
        } else {
            // ? the original leaves a1 / s1 as they were (the handler table only sends 45-47 here)
            WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: state not 45-47, animation and move unset");
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        wrestler_set_generic_move(g_cur_wrestler, (s16)generic_move);  // generic move (No Mercy wrestler_set_generic_move)
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, 27);  // hit test, kind 27
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            s16 cur_state = g_cur_wrestler->state;
            u32 flags = 0;  // 0 only so the unreachable path below is defined (the original leaves s2)
            if (cur_state == state::FloorStrongStrikeAtApronOpponent) {
                flags = strike_flags::FloorStrongAtApron;
            } else if (cur_state == state::FloorStrikeAtApronOpponent) {
                flags = strike_flags::FloorAtApron;
            } else if (cur_state == state::RunningFloorStrikeAtApronOpponent) {
                flags = strike_flags::RunningFloorAtApron;
            } else {
                // ? the original passes s2 as it was (the handler table only sends 45-47 here)
                WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: state not 45-47, strike flags unset");
            }
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_2D_floor_strike_at_apron_opponent_body: hit slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[hit_slot], flags);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(g_cur_wrestler, 2.0f);
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801326A4: the worker of state 0xB2 (state_B2_cage_wall_strike passes the context block 0x801588F0):
// a strike whose animation is picked by where the opponent is.
// - Step 0, opponent at the ropes (flags40 0x80): the two side points along w's ring_zone (cage_wall_unfold_point,
//   joint 1, w's then the opponent's), the angle between them (vec_xz_offset's record word 3), animation
//   6513 + angle_dir8(angle); 6513 itself at 114 or more off becomes 6514 (angle > 0) / 6520; 6517 under
//   1934 off becomes 6516 (angle > 0) / 6518; generic move animation - 6448.
// - Step 0, otherwise: state_counter 0x01; the angle from w's side angle (A_SIDE_ANGLES by ring_zone) to
//   the angle to the opponent (ctx +0x38): 1821 or more off 6531, else 6532 (>= 0) / 6530; generic move
//   animation - 6453.
// - Then the slot's frame bit off, the animation (mode 14), step 1.
// - Step 1: the hit test (kind 25, or 24 with state_counter 0x01): a hit moves on and lands the strike
//   (flags 0x200000, or 0x100000 with state_counter 0x01).
// - Steps 1-2: at the animation's last frame flags_f7 loses 0x04, animation 6482 (mode 14) and
//   wrestler_set_state_now(w, 1).
void state_B2_cage_wall_strike_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (g_cur_opponent->flags40 & flags40::CageWall) {  // ctx +0x0C: the opponent at the ropes
            // ? The two points are on the N64 stack (sp+32 / sp+48); 0x807FF000 + 32 / + 48 stand in for them
            // as in cage_wall_corner_clear. cage_wall_unfold_point writes x and z only: y is whatever the stack held.
            cage_wall_unfold_point(w, w->ring_zone, 1, A_STACK + 32);
            cage_wall_unfold_point(g_cur_opponent, g_cur_wrestler->ring_zone, 1, A_STACK + 48);
            Vec3 from = {mem_f32(A_STACK + 32), mem_f32(A_STACK + 36), mem_f32(A_STACK + 40)};
            Vec3 to = {mem_f32(A_STACK + 48), mem_f32(A_STACK + 52), mem_f32(A_STACK + 56)};
            f32 rec[4];  // sp+16: vec_xz_offset's record, the angle in word 3
            vec_xz_offset(&from, &to, rec);
            s32 angle;
            std::memcpy(&angle, &rec[3], 4);
            anim = angle_dir8(angle) + 6513;
            if ((s16)anim == 6513 && abs_i(angle) >= 114)
                anim = (angle > 0) ? 6514 : 6520;
            if ((s16)anim == 6517 && abs_i(angle) < 1934)
                anim = (angle < 1) ? 6518 : 6516;  // ((angle < 1 ? 0x1976 : 0) | 0x1974)
            wrestler_set_generic_move(g_cur_wrestler, (s16)(anim - 6448));  // generic move (No Mercy wrestler_set_generic_move)
        } else {
            w->state_counter |= 0x1;
            s32 side_diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)g_cur_wrestler->ring_zone),
                                    mem_s32(ctx + 0x38));  // ctx +0x38: the angle to the opponent
            if (abs_i(side_diff) >= 1821)
                anim = 6531;
            else
                anim = (side_diff >= 0) ? 6532 : 6530;
            wrestler_set_generic_move(g_cur_wrestler, (s16)(anim - 6453));  // generic move
        }
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 14);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        s8 hit_slot = (s8)strike_hit_test(w, (w->state_counter & 0x1) ? 24 : 25);  // hit test
        if (hit_slot != -1) {
            g_cur_wrestler->state_step++;
            w = g_cur_wrestler;
            u32 flags = (w->state_counter & 0x1) ? strike_flags::FromCage : strike_flags::FromCageAtClimber;
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("state_B2_cage_wall_strike_body: hit slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], flags);
        }
    }
        [[fallthrough]];
    case 2:
        w = g_cur_wrestler;
        if (w->anim_frames_left != 1)
            return;
        w->flags_f7 &= (u16)~flags_f7::WallStrikeHitClimber;
        wrestler_set_anim(g_cur_wrestler, 6482, 14);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x80133E1C: whether a grapple attempt from the apron reaches an opponent in the ring (1, else 0).
// - Needs w on the apron (flags40 0x20) and the opponent in the ring (0x08).
// - Needs the angle to the opponent (ctx +0x38) under 512 from w's facing.
// - Needs w's point_120 inside (-340, 340) in x and z.
// - grapple_attempt_start_anim then plays 5768.
s8 grapple_attempt_from_floor(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->flags40 & flags40::OnFloor))
        return 0;
    if (!(g_cur_opponent->flags40 & flags40::InRing))  // ctx +0x0C
        return 0;
    if (!(abs_i(angle_diff(mem_s32(ctx + 0x38), w->facing)) < 512))  // ctx +0x38: the angle to the opponent
        return 0;
    w = g_cur_wrestler;
    f64 x = (f64)w->point_120.x;
    if (!(-340.0 < x))  // 0x801531F8
        return 0;
    if (!(x < 340.0))  // 0x80153200
        return 0;
    f64 z = (f64)w->point_120.z;
    if (!(-340.0 < z))
        return 0;
    if (z < 340.0)
        return 1;
    return 0;
}

// N64 0x80133EFC: for a wrestler with the attrs word +0x30 bit 0x04: plays 5756 (mode 3) and returns 1 when
// the opponent is within 190 (ctx +0x30) and the angle to it (ctx +0x38) is under 512 from w's facing, and
// either:
// - w is on the apron (0x20) with the opponent on its apron (0x10) on the same ring_zone, or
// - the opponent has frame_flags 0x08 and both are in the ring (flags40 0x08).
// Else 0.
s8 grapple_attempt_plain_reach(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(mem_u32(w->attrs + 0x30) & 0x4))
        return 0;
    s32 facing_diff = abs_i(angle_diff(mem_s32(ctx + 0x38), w->facing));  // ctx +0x38: the angle to the opponent
    w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    if ((w->flags40 & flags40::OnFloor) && (o->flags40 & flags40::OnApron) && w->ring_zone == o->ring_zone &&
        (f64)mem_f32(ctx + 0x30) < 190.0 && facing_diff < 512) {  // ctx +0x30: the distance; 0x80153208
        wrestler_set_anim(w, 5756, 3);
        return 1;
    }
    o = g_cur_opponent;
    if (!(o->frame_flags & frame_flags::HeldUpsideDown))
        return 0;
    w = g_cur_wrestler;
    if (!(w->flags40 & o->flags40 & flags40::InRing))
        return 0;
    if (!((f64)mem_f32(ctx + 0x30) < 190.0))  // 0x80153210
        return 0;
    if (!(facing_diff < 512))
        return 0;
    wrestler_set_anim(w, 5756, 3);
    return 1;
}

// N64 0x80136DF0: the worker of state 0x56 (state_56_lockup_struggle_attacker passes the context block
// 0x801588F0): a lock-up contest by mashing, the attacker's side (state_57_lockup_struggle_defender's worker
// is the defender's).
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_anim_defender), stats_slot_count kind 61; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline): done, facing lockup_facing, count_timer the time
//   limit, step 2.
// - Step 2: at the animation's end 5803 (mode 1), mash_count reset, count_timer 30, step 3.
// - Step 3: mash (g_cur_pressed); count_timer - 1, below 0 state_flags 0x01; at the animation's end: with
//   0x01 set, state_flags 0x02, and the one with less spirit (the opponent on a tie) unless its attrs +0x30
//   has 0x02 gives w state_flags 0x04 (and itself 0x08 when it is w); then 0x04: 5806 with 0x08 / 5805,
//   step 4; else step 5. Without 0x01 the animation restarts (wrestler_restart_anim, mode 1).
// - Step 4: mash; at the animation's end step 5.
// - Step 5: the totals (mash_count op 3) decide: w's below the opponent's: the opponent starts move 153
//   and w plays the opponent's style 1 animation; else w starts move 153, plays its style, the opponent
//   w's style 1, and the pair goes to states 106 / 107.
void state_56_lockup_struggle_attacker_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // jump table 0x80153298, 6 entries
    case 0:
        grapple_anim_defender(w, g_cur_opponent);
        stats_slot_count(g_cur_wrestler, 61);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        w = g_cur_wrestler;
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->flags78 & flags78::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5803, 1);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->count_timer = 30;
        g_cur_wrestler->state_step++;
        return;
    case 3: {
        mash_count(w, g_cur_pressed, 2);  // ctx +0x1E
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0)
            g_cur_wrestler->state_flags |= 0x1;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (!(w->state_flags & 0x1)) {
            wrestler_restart_anim(w, w->anim_id, 1);  // the animation again
            return;
        }
        w->state_flags |= 0x2;
        w = g_cur_wrestler;
        Wrestler *weaker = g_cur_opponent;
        if (w->spirit < weaker->spirit)
            weaker = w;  // the one with less spirit (the opponent on a tie)
        if (!(mem_u32(weaker->attrs + 0x30) & 0x2)) {
            w->state_flags |= 0x4;
            if (weaker == g_cur_wrestler)
                weaker->state_flags |= 0x8;
        }
        w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (flags & 0x4) {
            wrestler_set_anim(w, (flags & 0x8) ? 5806 : 5805, 1);
            g_cur_wrestler->state_step++;
        } else {
            w->state_step = 5;
        }
        return;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5: {
        s32 own_total = mash_count(w, 0, 3);
        s32 opponent_total = mash_count(g_cur_opponent, 0, 3);
        if (!((s16)own_total < (s16)opponent_total)) {
            stats_count_landed(g_cur_wrestler);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 153);  // ctx +0x00
            wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 1);
            wrestler_set_anim(g_cur_opponent, (s16)anim_style(g_cur_wrestler, 1), 1);
            wrestler_pair_set_state_move(g_cur_wrestler, state::CarryMoveAttacker, g_cur_opponent, state::CarryMoveDefender);  // the pair's states
        } else {
            stats_count_landed(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, g_cur_opp_slot, 153);  // ctx +0x01
            // ? w (not the opponent) plays the opponent's style 1 animation
            wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 1);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80137190: the worker of state 0x57 (state_57_lockup_struggle_defender passes the context block
// 0x801588F0): the lock-up mashing contest, the defender's side (state_56_lockup_struggle_attacker's worker is
// the attacker's).
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_defender_anim), stats_slot_count kind 61, count_timer 0; on to step 1.
// - Step 1: count_timer + 1, then the defender's slide (lockup_slide_in_defender's body, inline): past the
//   slide frames facing lockup_facing and step 2.
// - Step 2: at the animation's end 5804 (mode 1), mash_count reset, step 3.
// - Step 3: mash (g_cur_pressed); the attacker's state_flags 0x02 settles it: with 0x04 5805 (0x08) / 5806
//   and step 4, else step 5; without 0x02 the animation restarts at its end (wrestler_restart_anim, mode 1).
// - Step 4: mash; at the animation's end step 5.
// - Step 5: the style animation (mode 1) and the pair's states 106 / 107.
void state_57_lockup_struggle_defender_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // jump table 0x801532B0, 6 entries
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        stats_slot_count(g_cur_wrestler, 61);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        // lockup_slide_in_defender (0x80136454), inline
        w = g_cur_wrestler;
        if (w->slide_frames < (s16)w->count_timer) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->flags78 & flags78::AttackerOnApron)  // the attacker on the apron
            wrestler_translate_xz(w, &w->step_vec);  // translate
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5804, 1);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step++;
        return;
    case 3: {
        mash_count(w, g_cur_pressed, 2);  // ctx +0x1E
        u16 flags = g_cur_opponent->state_flags;
        if (flags & 0x2) {
            if (flags & 0x4) {
                wrestler_set_anim(g_cur_wrestler, (flags & 0x8) ? 5805 : 5806, 1);
                g_cur_wrestler->state_step++;
            } else {
                g_cur_wrestler->state_step = 5;
            }
            return;
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, w->anim_id, 1);  // the animation again
        return;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, (s16)anim_style(w, 0), 1);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CarryMoveAttacker, g_cur_opponent, state::CarryMoveDefender);  // the pair's states
        return;
    default:
        return;
    }
}

// N64 0x801380E4: the worker of state 0xA4 (state_A4_running_grapple_attacker passes the context block
// 0x801588F0, and a1 = 0, which is not read): a lock-up move's attacker.
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_anim_defender), the move (wrestler_start_move: 0x69 with flags78 0x80, else 0x68),
//   the style animation (mode 2), stats_slot_count kind 0; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline); done, step 2.
// - Step 2: move_event 0x2400.
void state_A4_running_grapple_attacker_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_anim_defender(w, g_cur_opponent);
        w = g_cur_wrestler;
        wrestler_start_move(w, g_cur_slot, (w->flags78 & flags78::Rear) ? 0x69 : 0x68);  // ctx +0x00; 0x80: from behind
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->flags78 & flags78::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        move_event(ctx, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x80138280: the worker of state 0xA5 (state_A5_running_grapple_defender passes the context block
// 0x801588F0): the defender's side of the running lock-up move.
// - Every frame first state_bounds(w, opponent).
// - Step 0: the pose (grapple_defender_anim), count_timer 0, the opponent's style 1 animation (mode 2); on
//   to step 1.
// - Step 1: count_timer + 1, the defender's slide (lockup_slide_in_defender's body, inline); done, step 2.
// - Step 2: move_event 0x1A00.
void state_A5_running_grapple_defender_body(u32 ctx) {
    state_bounds(g_cur_wrestler, g_cur_opponent, nullptr, 0);  // ctx +0x08, +0x0C
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        // lockup_slide_in_defender (0x80136454), inline
        w = g_cur_wrestler;
        if (w->slide_frames < (s16)w->count_timer) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->flags78 & flags78::AttackerOnApron)  // the attacker on the apron
            wrestler_translate_xz(w, &w->step_vec);  // translate
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
        return;
    case 2:
        move_event(ctx, 6656);  // 0x1A00
        return;
    default:
        return;
    }
}

// N64 0x801383C4: the worker of state 0xA6 (state_A6_running_corner_grapple_attacker passes the context block
// 0x801588F0): a lock-up move's attacker, as state_A4_running_grapple_attacker_body without the state_bounds
// call and with moves 0x6B / 0x6A.
// - Step 0: the pose (grapple_anim_defender), the move (wrestler_start_move: 0x6B with flags78 0x80, else 0x6A),
//   the style animation (mode 2), stats_slot_count kind 0; on to step 1.
// - Step 1: the slide in (lockup_slide_in's body, inline); done, step 2.
// - Step 2: move_event 0x2400.
void state_A6_running_corner_grapple_attacker_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        grapple_anim_defender(w, g_cur_opponent);  // ctx +0x0C
        w = g_cur_wrestler;
        wrestler_start_move(w, g_cur_slot, (w->flags78 & flags78::Rear) ? 0x6B : 0x6A);  // ctx +0x00; 0x80: from behind
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        [[fallthrough]];
    case 1:
        // lockup_slide_in (0x80135F58), inline
        if (!((s16)w->count_timer < w->slide_frames)) {  // lh
            w->facing = w->lockup_facing;
            g_cur_wrestler->count_timer = (u16)lockup_time_limit(g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->state_step++;
            return;
        }
        wrestler_translate_xz(w, &w->step_vec);  // translate
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
        if (g_cur_wrestler->flags78 & flags78::Lockup)  // lock-up
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, nullptr, 16.0f, 0xFFFFE);
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2:
        move_event(ctx, 9216);  // 0x2400
        return;
    default:
        return;
    }
}

// N64 0x8013A2DC: the x-y twin of vec_xz_offset: from `from` to `to` in the x-y plane, the record
// {dx, dy, distance, angle} (the angle an s32 in 4096ths of a turn: atan2(dx, dy) x 2048 / pi, truncated),
// copied to `out` when it is not null; returns the distance.
f32 vec_xy_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[2] = sqrtf_n64(dx * dx + dy * dy);
    s32 angle = (s32)((f64)atan2f_n64(dx, dy) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);  // swc1 of the truncated word
    if (out != nullptr)
        std::memcpy(out, rec, 16);  // four word copies
    return rec[2];
}

// N64 0x8013A38C: the y-z twin of vec_xz_offset: from `from` to `to` in the y-z plane, the record
// {distance, dy, dz, angle} (atan2(dy, dz) x 2048 / pi, truncated), copied to `out` when it is not null;
// returns the distance. `out` may be `to` itself (wm_anim.cpp): `to` is read before `out` is written.
f32 vec_yz_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 rec[4];
    f32 dz = to->z - from->z;
    rec[2] = dz;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[0] = sqrtf_n64(dy * dy + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dy, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[0];
}

// N64 0x8013A43C: vec_xz_offset's x-z record {dx, distance, dz, angle} from `from` to `to` (copied to `out`
// when it is not null), then 1 when the distance is at most `reach`, else 0.
s32 vec_xz_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dz = to->z - from->z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[1] <= reach ? 1 : 0;
}

// N64 0x8013A510: vec_xy_offset's x-y record {dx, dy, distance, angle} from `from` to `to` (copied to `out`
// when it is not null), then 1 when the distance is at most `reach`, else 0.
s32 vec_xy_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[2] = sqrtf_n64(dx * dx + dy * dy);
    s32 angle = (s32)((f64)atan2f_n64(dx, dy) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[2] <= reach ? 1 : 0;
}

// N64 0x8013A5E4: which way a and b face relative to each other, as bits: 0x01 when a faces b (a's facing
// within 1024 of the angle from a to b, point_120 to point_120 in x-z), else 0x02; 0x04 when b faces a
// (b's facing within 1024 of the reverse angle), else 0x08.
// - The x-z record from a to b is vec_xz_offset's, inlined; only its angle is used.
u16 relative_position(Wrestler *a, Wrestler *b) {
    f32 rec[4];
    f32 dx = b->point_120.x - a->point_120.x;
    rec[0] = dx;
    f32 dz = b->point_120.z - a->point_120.z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    u32 bits = 0;
    // a's facing against the angle to b, folded into -2048 .. 2048
    s32 diff = a->facing - angle;
    s32 size = diff < 0 ? -diff : diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff = diff - 4096;
        else
            diff = diff + 4096;
    }
    size = diff >= 0 ? diff : -diff;
    if (size < 1025)
        bits |= 0x1;
    else
        bits |= 0x2;
    // the reverse angle (angle + 2048, wrapped to a signed 12-bit value; angle_add inlined)
    s32 back = angle + 2048;
    s32 wrapped = back & 0xFFF;
    if (back & 0x800)
        wrapped |= (s32)0xFFFFF000;
    diff = b->facing - wrapped;
    size = diff >= 0 ? diff : -diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff = diff - 4096;
        else
            diff = diff + 4096;
    }
    size = diff >= 0 ? diff : -diff;
    if (size < 1025)
        bits |= 0x4;
    else
        bits |= 0x8;
    return (u16)(bits & 0xFFFF);
}

// static: vec_xz_offset's x-z record ({dx, distance, dz, angle}) inlined in lying_body_axis (eight and two
// copies); no N64 address of its own. Same operations and order as the asm's inline copies.
static void lying_seg_xz(f32 from_x, f32 from_z, f32 to_x, f32 to_z, f32 *rec) {
    f32 dx = to_x - from_x;
    rec[0] = dx;
    f32 dz = to_z - from_z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
}

// static: the 16-byte body-part records at +0x9C (part k at +0x9C + 16k: x +0, y +4, z +8; part 1 is
// point_120), as cage_wall_unfold_point and lying_body_axis index them. No N64 address of its own.
static const Vec3 *lying_part(Wrestler *w, s32 k) {
    return (const Vec3 *)((u8 *)w + 0x9C + 16 * k);
}

// N64 0x8013AA20: the body of a lying wrestler for collision: an ellipse 36 wide (rx), ry 0, rz a quarter
// of the longer pair of part-to-part distances (at least 29.7), along the mean angle of that pair, its centre
// rz along that angle from the midpoint of the pair's two start parts (centre y 0; center_w not written).
// No Mercy: lying_body_axis (0x8012E578), not paired by the group file.
// - The same choice of pairs.
// - The zone argument (s16) is new and only used under flags40 0x80; there the points come from
//   cage_wall_unfold_point (the part turned by the ring zone's side angle, its y over z) instead of swapping
//   y with z / x.
// - Under flags40 0x80 (at the ropes, as cage_wall_corner_clear reads it): parts 17, 9, 15, 8 through
//   cage_wall_unfold_point(w, zone, ...); the pairs are 17 -> 8 and 9 -> 15, the midpoint that of 17 and 9.
// - Otherwise: of the part pairs 15 -> 5 / 8 -> 5, 15 -> 1 / 8 -> 1, 17 -> 15 / 9 -> 8 and 17 -> 5 / 9 -> 5
//   (each the sum of two x-z distances), the longest wins in that order (a later one only when strictly
//   longer); the midpoint is that of the pair's start parts (15 / 8, or 17 / 9).
void lying_body_axis(Wrestler *w, Body *out, s32 zone_arg) {
    f32 far_rec[4];   // sp+144
    f32 near_rec[4];  // sp+160
    f32 mid_x, mid_z;  // sp+272 / sp+280 (also sp+176 / sp+184)
    Vec3 offset;       // sp+192: x 0, z = rz (y unused)
    if (w->flags40 & flags40::CageWall) {  // ? at the ropes (No Mercy tests 0x400 here)
        s16 zone = (s16)zone_arg;
        // ? The four side points are on the N64 stack (sp+208 / 224 / 240 / 256); 0x807FF000 + the same
        // offsets stand in for them as in cage_wall_corner_clear (wm_wrestler.cpp), since cage_wall_unfold_point writes an
        // RDRAM address. Read back x / z (y is never used).
        cage_wall_unfold_point(w, zone, 17, A_STACK + 208);
        cage_wall_unfold_point(w, zone, 9, A_STACK + 224);
        cage_wall_unfold_point(w, zone, 15, A_STACK + 240);
        cage_wall_unfold_point(w, zone, 8, A_STACK + 256);
        Vec3 p17 = {mem_f32(A_STACK + 208), 0.0f, mem_f32(A_STACK + 216)};
        Vec3 p9 = {mem_f32(A_STACK + 224), 0.0f, mem_f32(A_STACK + 232)};
        Vec3 p15 = {mem_f32(A_STACK + 240), 0.0f, mem_f32(A_STACK + 248)};
        Vec3 p8 = {mem_f32(A_STACK + 256), 0.0f, mem_f32(A_STACK + 264)};
        lying_seg_xz(p17.x, p17.z, p8.x, p8.z, far_rec);
        lying_seg_xz(p9.x, p9.z, p15.x, p15.z, near_rec);
        s32 far_angle, near_angle;
        std::memcpy(&far_angle, &far_rec[3], 4);
        std::memcpy(&near_angle, &near_rec[3], 4);
        s32 spread = far_angle - near_angle;
        s32 size = spread >= 0 ? spread : -spread;
        if (!(size < 2049)) {
            if (spread >= 0)
                spread = spread - 4096;
            else
                spread = spread + 4096;
        }
        s32 sum = spread / 2 + near_angle;
        s32 angle = sum & 0xFFF;
        if (sum & 0x800)
            angle |= (s32)0xFFFFF000;
        out->angle = angle;
        out->rx = 36.0f;
        out->rz = (f32)((f64)(far_rec[1] + near_rec[1]) * 0.25);
        out->ry = 0.0f;
        if ((f64)out->rz < 29.7)
            out->rz = 29.7f;  // 0x41ED999A
        mid_x = (f32)((f64)(p9.x - p17.x) * 0.5 + (f64)p17.x);
        mid_z = (f32)((f64)(p9.z - p17.z) * 0.5 + (f64)p17.z);
    } else {
        f32 seg[8][4];  // sp+16 .. sp+140
        lying_seg_xz(lying_part(w, 15)->x, lying_part(w, 15)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[0]);
        lying_seg_xz(lying_part(w, 8)->x, lying_part(w, 8)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[1]);
        lying_seg_xz(lying_part(w, 15)->x, lying_part(w, 15)->z, lying_part(w, 1)->x, lying_part(w, 1)->z, seg[2]);
        lying_seg_xz(lying_part(w, 8)->x, lying_part(w, 8)->z, lying_part(w, 1)->x, lying_part(w, 1)->z, seg[3]);
        lying_seg_xz(lying_part(w, 17)->x, lying_part(w, 17)->z, lying_part(w, 15)->x, lying_part(w, 15)->z, seg[4]);
        lying_seg_xz(lying_part(w, 9)->x, lying_part(w, 9)->z, lying_part(w, 8)->x, lying_part(w, 8)->z, seg[5]);
        lying_seg_xz(lying_part(w, 17)->x, lying_part(w, 17)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[6]);
        lying_seg_xz(lying_part(w, 9)->x, lying_part(w, 9)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[7]);
        s32 far_part = 15, near_part = 8;
        if (seg[2][1] + seg[3][1] < seg[0][1] + seg[1][1]) {
            std::memcpy(far_rec, seg[0], 16);
            std::memcpy(near_rec, seg[1], 16);
        } else {
            std::memcpy(far_rec, seg[2], 16);
            std::memcpy(near_rec, seg[3], 16);
        }
        if (far_rec[1] + near_rec[1] < seg[4][1] + seg[5][1]) {
            std::memcpy(far_rec, seg[4], 16);
            std::memcpy(near_rec, seg[5], 16);
            far_part = 17;
            near_part = 9;
        }
        if (far_rec[1] + near_rec[1] < seg[6][1] + seg[7][1]) {
            std::memcpy(far_rec, seg[6], 16);
            std::memcpy(near_rec, seg[7], 16);
            far_part = 17;
            near_part = 9;
        }
        s32 far_angle, near_angle;
        std::memcpy(&far_angle, &far_rec[3], 4);
        std::memcpy(&near_angle, &near_rec[3], 4);
        s32 spread = far_angle - near_angle;
        s32 size = spread >= 0 ? spread : -spread;
        if (!(size < 2049)) {
            if (spread >= 0)
                spread = spread - 4096;
            else
                spread = spread + 4096;
        }
        s32 sum = spread / 2 + near_angle;
        s32 angle = sum & 0xFFF;
        if (sum & 0x800)
            angle |= (s32)0xFFFFF000;
        out->angle = angle;
        out->rx = 36.0f;
        out->rz = (f32)((f64)(far_rec[1] + near_rec[1]) * 0.25);
        out->ry = 0.0f;
        if ((f64)out->rz < 29.7)
            out->rz = 29.7f;  // 0x41ED999A
        const Vec3 *part_near = lying_part(w, near_part), *part_far = lying_part(w, far_part);
        mid_x = (f32)((f64)(part_near->x - part_far->x) * 0.5 + (f64)part_far->x);
        mid_z = (f32)((f64)(part_near->z - part_far->z) * 0.5 + (f64)part_far->z);
    }
    // point_at_offset inlined: the offset (0, -, rz) turned by the angle, from the midpoint.
    offset.x = 0.0f;
    offset.z = out->rz;
    f32 radians = (f32)((f64)out->angle * 0.0015339807878856412);
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    out->center.x = mid_x + (offset.x * cosine + offset.z * sine);
    out->center.y = 0.0f;
    out->center.z = mid_z + (offset.z * cosine - offset.x * sine);
}

// N64 0x8013B87C: sets the animation anew: anim_id -1 first, so wrestler_set_anim does not treat `anim` as
// the one already playing.
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, (s16)anim, mode);
}

// N64 0x8013C1E4: at the end of a lying animation.
// No Mercy: lying_anim_settle (0x8013026C), not paired by the group file. dazed_turn_target is inlined here
// as a plain list check; the end bookkeeping is the body of 0x8013BF8C inlined (No Mercy's anim_end_apply);
// the lying range is 18-47 here and the face-down / flags40 0x400 bits are set here, and the animation is
// started whatever pose_lying_set_flags returns.
// - When the animation is in the zero-ended s16 list at 0x8014ED40: flags88 0x01 (run it again) and nothing
//   else.
// - Otherwise the end bookkeeping: end_pose from the anim player's end pose +0x42F, facing turned by +0x428
//   (angle_add), pose_lying_set_flags, anim_end_height.
// - Then, for an end pose 18-47: flags8a 0x01 for an odd pose (face down) else cleared, flags40 0x400 for
//   poses 44 / 45 else cleared, then that pose's lying animation (s16 table at 0x8014ED18, pose read
//   unsigned) at mode 1.
void lying_anim_settle(Wrestler *w) {
    s32 in_dazed_list;
    for (s16 i = 0;; i++) {
        s16 anim = mem_s16(A_DAZED_TURN_ANIMS + 2u * (u32)(s32)i);
        if (anim == 0) {
            in_dazed_list = 0;
            break;
        }
        if (w->anim_id == anim) {
            in_dazed_list = 1;
            break;
        }
    }
    if (in_dazed_list != 0) {
        w->flags88 |= flags88::RunAgain;
        return;
    }
    w->end_pose = w->anim_player[7];  // the anim player's end pose
    w->facing = angle_add(w->facing, wf<s32>(w, 0x428));  // turned by the anim player's turn
    pose_lying_set_flags(w);  // the return value is not used
    anim_end_height(w);
    u8 pose = w->anim_player[7];
    s32 lying;
    if ((u32)(pose - 18) < 30) {  // poses 18-47
        if (pose & 0x1)
            w->flags8a = (u16)(w->flags8a | flags8a::FaceDown);
        else
            w->flags8a = (u16)(w->flags8a & (u16)~flags8a::FaceDown);
        if ((u32)(w->anim_player[7] - 44) < 2)  // poses 44 / 45
            w->flags40 = (u16)(w->flags40 | flags40::Sitting);
        else
            w->flags40 = (u16)(w->flags40 & (u16)~flags40::Sitting);
        lying = 1;
    } else {
        lying = 0;
    }
    if (lying != 0)
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player[7]), 1);
}

// N64 0x8013C8E0: anim_pick's kinds 1 and 7: an animation id from the wrestler's style.
// - The style variant: the attribute word at attrs +0x30, bits 0x10 / 0x20 / 0x40 / 0x80 / 0x100 / 0x200 ->
//   1 .. 6 (the highest set wins); none of 0x3F8 (or only 0x08) -> 0.
// - Kind 7: 5641 + variant.
// - Kind 1: flags_ef 0x01: 6217 with flags_ef 0x02, else 6212. Otherwise, a region condition (byte +0x62)
//   under 25: 5650 + that region (s8). Otherwise by the x-z distance to o (point_120): under 340
//   5641 + variant; over 360 5648; between, 5648 when already playing 5648, else 5641 + variant.
s32 anim_pick_hurt_b(Wrestler *w, const Wrestler *o, s32 kind) {
    u32 style = mem_u32(w->attrs + 0x30);
    s32 variant;
    if (style & 0x3F8) {
        // ? the original masks its fourth argument (a3) with "bit 0x08 clear": the caller (anim_pick) does not
        // set a3, but whenever bit 0x08 is clear one of 0x10 .. 0x200 is set and overwrites it, so a3 never
        // reaches the result; written as 0 here.
        variant = 0;
        if (style & 0x10)
            variant = 1;
        if (style & 0x20)
            variant = 2;
        if (style & 0x40)
            variant = 3;
        if (style & 0x80)
            variant = 4;
        if (style & 0x100)
            variant = 5;
        if (style & 0x200)
            variant = 6;
    } else {
        variant = 0;
    }
    s32 anim;
    s16 pick_kind = (s16)kind;
    if (pick_kind == 1) {
        u8 flags = w->flags_ef;
        if (flags & flags_ef::HoldingWeapon) {
            if (flags & flags_ef::WeaponKindBelow17)
                anim = 6217;
            else
                anim = 6212;
        } else if ((s16)wrestler_region_condition(w, (s8)w->weakest_region) < 25) {
            anim = (s32)(s8)w->weakest_region + 5650;
        } else {
            f64 distance = (f64)vec_xz_offset(&w->point_120, &o->point_120, nullptr);
            if (distance < 340.0) {
                anim = variant + 5641;
            } else if (360.0 < distance) {
                anim = 5648;
            } else if (w->anim_id != 5648) {
                anim = variant + 5641;
            } else {
                anim = 5648;
            }
        }
    } else if (pick_kind == 7) {
        anim = variant + 5641;
    } else {
        // ? any other kind returns the caller's t0 (never set here); anim_pick passes only 1 and 7.
        WM_UNDECOMPILED("kind other than 1 / 7: the original returns an unset register (t0)");
    }
    return (s16)anim;
}

// N64 0x8013CA90: clears the frame bits (0x8016EA7C, No Mercy's g_frame_bits) and the halfword at
// 0x80166CC2.
void frame_bits_clear() {
    mem_w32(A_FRAME_BITS, 0);  // the frame bits
    mem_w16(A_REPLAY_POS, 0);  // ? a halfword next to the camera delay (0x80166CC6); not understood
}

// N64 0x80143778: the tag (1 when made). Only in tag matches (g_match_type 0x200) without rule 0x40, with a
// partner. `buttons` is the held word (the callers pass g_cur_buttons).
// No Mercy: tag_try_partner (0x801382BC). Takes (w, buttons) instead of the context record; apron_side_ok is
// inlined (twice) and dist_between is dist_between (reach 100, No Mercy 130); the legal bit is flags_e9 0x08
// and the team bit 0x10 (No Mercy 0x10 / 0x20); the partner's in-ring standing test is state 1 with location
// 0x08.
// - The legal man in the ring tags a partner on its own apron quarter (or perched on its own corner) within
//   reach: when the partner holds its hand out (idle_flags 0x08) and the d-pad held points at the partner's
//   side (0x8014E630 by ring_zone), or (idle_flags 0x10) the d-pad holds both bits toward the own corner
//   (0x8014E640, then from step 2).
// - Otherwise (not the legal man) a wrestler on its own apron quarter within reach of the partner tags it when
//   the partner stands (1) in the ring: from step 2 when perched on the corner (state 10), else from the apron.
s32 tag_try_partner(Wrestler *w, u16 buttons) {
    if (!(g_match_type & match_type::Tag))  // tag match
        return 0;
    if (g_match_rules & match_rules::NoTag)  // tags off
        return 0;
    if (w->partner == w->slot)
        return 0;
    if ((u32)w->partner >= 4) WM_UNDECOMPILED("tag_try_partner: partner slot");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];
    if ((w->flags40 & flags40::InRing) && (w->flags_e9 & flags_e9::Legal)) {  // in the ring, the legal man
        // the partner where a tag can be made from (No Mercy apron_side_ok, inlined)
        s32 side_ok;
        if ((partner->flags40 & flags40::InRing) && partner->state == state::TurnbucklePerch &&
            partner->dir == ((partner->flags_e9 & flags_e9::TeamA) ? ring_corner::FarRight : ring_corner::NearLeft)) {  // perched on its own corner
            side_ok = 1;
        } else if (!(partner->flags40 & flags40::OnApron)) {  // not on the apron
            side_ok = 0;
        } else if (partner->flags_e9 & flags_e9::TeamA) {
            side_ok = (20.0 < (f64)partner->point_120.x) && (20.0 < (f64)partner->point_120.z);
        } else {
            side_ok = ((f64)partner->point_120.x < -20.0) && ((f64)partner->point_120.z < -20.0);
        }
        if (side_ok && (u8)dist_between(w, partner)) {
            if ((partner->idle_flags & idle_flags::TagReachSide) &&
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)partner->ring_zone) & buttons)) {  // d-pad bits by side
                tag_exchange(w, partner, 0);
                return 1;
            }
            if (partner->idle_flags & idle_flags::TagReachCorner) {
                // the corner's d-pad pair (0x8014E640: team 0x10 first, the other team at +4)
                u16 corner_dpad = mem_u16(A_CORNER_DPAD + ((w->flags_e9 & flags_e9::TeamA) ? 0u : 4u));
                if ((corner_dpad & buttons) == corner_dpad) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
    }
    if (w->flags_e9 & flags_e9::Legal)  // the legal man never tags from outside
        return 0;
    // w where a tag can be made from (No Mercy apron_side_ok, inlined)
    s32 side_ok;
    if ((w->flags40 & flags40::InRing) && w->state == state::TurnbucklePerch &&
        w->dir == ((w->flags_e9 & flags_e9::TeamA) ? ring_corner::FarRight : ring_corner::NearLeft)) {
        side_ok = 1;
    } else if (!(w->flags40 & flags40::OnApron)) {
        side_ok = 0;
    } else if (w->flags_e9 & flags_e9::TeamA) {
        side_ok = (20.0 < (f64)w->point_120.x) && (20.0 < (f64)w->point_120.z);
    } else {
        side_ok = ((f64)w->point_120.x < -20.0) && ((f64)w->point_120.z < -20.0);
    }
    if (!side_ok)
        return 0;
    if (!(u8)dist_between(w, partner))
        return 0;
    if (partner->state != state::Standing)  // stand
        return 0;
    if (!(partner->flags40 & flags40::InRing))  // in the ring
        return 0;
    if (w->state == state::TurnbucklePerch) {  // turnbuckle perch
        tag_exchange(w, partner, 1);
        return 1;
    }
    if (!(w->flags40 & flags40::OnApron))  // on the apron
        return 0;
    tag_exchange(w, partner, 0);
    return 1;
}

// N64 0x80143AE4: the two wrestlers' point_120 within 100 of each other (the tag's reach).
// No Mercy: dist_between (0x801384A0). The reach is 100 (No Mercy 130); the distance comes from
// vec_xz_offset with no record (No Mercy dist_to).
s32 dist_between(Wrestler *a, Wrestler *b) {
    return (f64)vec_xz_offset(&a->point_120, &b->point_120, nullptr) < 100.0 ? 1 : 0;
}

// N64 0x80143B2C: the tag: the legal man (flags_e9 0x08) goes to 152 (tagging out), the other to 151 (taking
// the tag), both flags40 0x01, b's flags88 0x02; `at_step2` starts both at step 2.
// No Mercy: tag_exchange (0x801384E4). States 152 / 151 (No Mercy 0x94 / 0x93), the legal bit 0x08 (No Mercy
// 0x10), the busy bit in flags40 (+0x40) 0x01 (No Mercy flags80 0x01); a's flags_e9 is read again after
// the first state change.
void tag_exchange(Wrestler *a, Wrestler *b, s16 at_step2) {
    wrestler_set_state(a, (a->flags_e9 & flags_e9::Legal) ? state::TagOut : state::TagReceived);  // tag out / tag received (No Mercy wrestler_set_state)
    a->flags40 |= flags40::Busy;
    wrestler_set_state(b, (a->flags_e9 & flags_e9::Legal) ? state::TagReceived : state::TagOut);
    b->flags40 |= flags40::Busy;
    b->flags88 |= flags88::Updated;
    if (at_step2 != 0) {
        a->state_step = 2;
        b->state_step = 2;
    }
}

// N64 0x80143F00: the worker of state 0x98 (state_98_tag_out passes the context block): tagging out.
// No Mercy: state_94_tag_out (0x801388B0). Takes the context block's address; 6598 (No Mercy 12924);
// pair_scripted_place takes a third argument (0); the weapon is dropped by weapon_release after the place.
// - Step 0 or 2: 6598 (mode 2) placed against the partner (pair_scripted_place), the weapon dropped, the next
//   step.
// - Steps 1 and 3: the slide (pair_slide_step, its result dropped) and the events.
void state_98_tag_out_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
    case 2:
        wrestler_set_anim(g_cur_wrestler, 6598, 2);
        if ((u32)g_cur_wrestler->partner >= 4) WM_UNDECOMPILED("state_98_tag_out_body: partner slot");  // the original does not check
        pair_scripted_place(g_cur_wrestler, &g_wrestlers[g_cur_wrestler->partner], 0);
        weapon_release(g_cur_wrestler);  // No Mercy weapon_release(w, 0)
        g_cur_wrestler->state_step++;
        return;
    case 1:
    case 3:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801443E4: re-picks w's opponent from its partner's pair: with the partner as the attacker of a pin,
// hold or carry (states 71, 75, 77, 138, 140) the opponent is the partner's opponent's partner; as the
// defender (72, 76, 78, 139, 141) the partner's opponent. Otherwise (or with no partner) nothing changes.
void partner_in_move(Wrestler *w) {
    if (w->slot == w->partner)
        return;
    if ((u32)w->partner >= 4) WM_UNDECOMPILED("partner_in_move: partner slot");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];
    switch ((s16)((u16)partner->state - state::PinAttacker)) {  // lhu of the state; the table covers 71-141
    case state::PinAttacker - state::PinAttacker:          // 71: pin attacker
    case state::GroundHoldAttacker - state::PinAttacker:   // 75: hold
    case state::PinFromMoveAttacker - state::PinAttacker:  // 77: pin attacker
    case state::RearLiftAttacker - state::PinAttacker:     // 138: rear lift
    case state::CarryAttacker - state::PinAttacker:        // 140: carry
        if ((u32)partner->opponent >= 4) WM_UNDECOMPILED("partner_in_move: opponent slot");  // the original does not check
        w->opponent = g_wrestlers[partner->opponent].partner;
        return;
    case state::PinDefender - state::PinAttacker:          // 72: pin defender
    case state::GroundHoldDefender - state::PinAttacker:   // 76: held
    case state::PinFromMoveDefender - state::PinAttacker:  // 78: pin defender
    case state::RearLiftDefender - state::PinAttacker:     // 139: carried escape
    case state::CarryDefender - state::PinAttacker:        // 141: carried
        w->opponent = partner->opponent;
        return;
    default:
        return;
    }
}

// N64 0x80144658: aims a dive at `o`.
// No Mercy: dive_aim (0x80138F54). flags_ea is set to 0x40 outright (No Mercy keeps 0x08 and adds the ladder
// bit); no ladder cases (no 120 reach, no climb to 90, no dive_aim_target); the states and their minimum
// reach and flags40 bits are this game's (below); the aim is taken to the opponent's +0x9C table entry
// (16-byte stride) by the move's +0x10 byte (No Mercy wrestler_joint(o, aim - 1)); 273-275 / 281 clamp to
// the side angle by ring_zone (No Mercy the facing); 256 / 257 / 279 / 261 / 262 / 263 / 264 / 280 always
// clamp (no ladder exception) and the record flag 0x08 is at +0x1C (No Mercy +0x20); 73 clamps within 22
// of the back of the facing and faces about (No Mercy 75: no clamp); dive_target gets x / z only.
// - aux_timer = the flight frames (+0x43B - +0x43A + 1, at least 1), slide_frames 6, flags_ea 0x40.
// - By state the minimum reach and where it ends:
//   - 125 / 128: 0 (flags40 0x20, off 0xB8; flags_ea 0x40 off).
//   - 126 / 131: 100. 127: 50. 129: 100, flags40 0x20 (off 0x10). 130: 100, 0x08 (off 0x10).
//   - 132 / 134 / 135: 50, flags40 0x08 (off 0x10).
//   - 133 / 136: 50, flags40 0x30 (off 0x08), step_vec.y = -90 / aux_timer.
//   - 185: 50, flags40 0x08 (off 0xB8).
// - The aim (vec_xz_offset's angle), clamped by move:
//   - 272: within 512 of the corner past the side (0x8014E610, 480.83 out).
//   - 269 / 278: within 227 of the side's angle (0x8014E600 by dir); 270: of 0x8014E620; faced about.
//   - 273-275 / 281: within 341 of 0x8014E600 by ring_zone.
//   - 256 / 257 / 279 (261 / 262 with flags_ea 0x02): within 455 of 0x8014E620; 263 / 280 (264 with 0x02):
//     within 1251 of 0x8014E610; faced about with the move's flag 0x08.
//   - 73: within 22 of the back of the facing; faced about.
// - The reach: the distance, at most twice the move's +0x02 scaled by the build (0x8014EF80; flags_ea 0x01
//   when cut short), at least the minimum; dive_target (x, z) = point_120 + the reach along the aim.
void dive_aim(Wrestler *w, Wrestler *o) {
    s32 frames = (s32)w->anim_player[19] - (s32)w->anim_player[18] + 1;  // flight to / from frames
    w->aux_timer = (s16)frames;
    if (frames <= 0)
        w->aux_timer = 1;
    f32 min_reach = 0.0f;
    w->slide_frames = 6;
    w->flags_ea = flags_ea::Steered;  // steered
    switch ((s16)((u16)w->state - state::RopeTaunt)) {  // lhu of the state; the table covers 125-185
    case state::TurnbuckleDiveMoves256And257 - state::RopeTaunt:  // 132
    case state::TurnbuckleDiveMoves261And262 - state::RopeTaunt:  // 134
    case state::TurnbuckleDiveMove279 - state::RopeTaunt:         // 135
        min_reach = 50.0f;
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::OnApron) | flags40::InRing);
        break;
    case state::TurnbuckleDiveMoves263And264 - state::RopeTaunt:  // 133
    case state::TurnbuckleDiveMove280 - state::RopeTaunt:         // 136
        w->step_vec.y = (f32)(-90.0 / (f64)(f32)(s32)w->aux_timer);
        min_reach = 50.0f;
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::InRing) | (flags40::OnApron | flags40::OnFloor));
        break;
    case state::RopeTaunt - state::RopeTaunt:         // 125: rope taunt
    case state::ApronDiveMove271 - state::RopeTaunt:  // 128
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::AnyPlace) | flags40::OnFloor);
        w->flags_ea &= (u8)~flags_ea::Steered;
        break;
    case state::ApronDiveMove272 - state::RopeTaunt:  // 129
        min_reach = 100.0f;
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::OnApron) | flags40::OnFloor);
        break;
    case state::ApronMove - state::RopeTaunt:          // 126: apron move
    case state::RunningFlyingMove - state::RopeTaunt:  // 131
        min_reach = 100.0f;
        break;
    case state::AerialAttackAtDownedOpponent - state::RopeTaunt:  // 127
        min_reach = 50.0f;
        break;
    case state::ApronToRingMove - state::RopeTaunt:  // 130
        min_reach = 100.0f;
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::OnApron) | flags40::InRing);
        break;
    case state::CageTopDive - state::RopeTaunt:  // 185
        min_reach = 50.0f;
        w->flags40 = (u16)((w->flags40 & (u16)~flags40::AnyPlace) | flags40::InRing);
        break;
    default:
        break;
    }
    // ? the move's +0x10 byte indexes a 16-byte-stride table at the opponent's +0x9C (the joints; No Mercy
    // wrestler_joint(o, aim - 1)); the original does not check it.
    f32 to_target[4];  // dx, xz distance, dz, then the angle as an s32 (vec_xz_offset's record, sp+0x10)
    vec_xz_offset(&w->point_120, (const Vec3 *)((u8 *)o + 0x9C + 16 * (s32)mem_s8(w->move + 0x10)), to_target);
    s32 aim;
    std::memcpy(&aim, &to_target[3], 4);  // lw of the angle word
    s32 base_angle;
    s32 diff;
    switch (w->move_num) {
    case 272: {
        // the corner past the side (counter-clockwise: the one before)
        s16 side = (w->flags8a & flags8a::CounterClockwise) ? (s16)(((u16)w->ring_zone - 1) & 3) : (s16)w->ring_zone;
        Vec3 corner;  // sp+0x20
        vec_from_angle(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)side), 0x1.e0d526p+8f, &corner);  // 480.83261 (0x43F06A93)  // corner angles
        f32 to_corner[4];  // sp+0x30
        vec_xz_offset(&w->point_120, &corner, to_corner);
        s32 corner_angle;
        std::memcpy(&corner_angle, &to_corner[3], 4);
        diff = angle_diff(corner_angle, aim);  // angle_diff
        if (w->flags8a & flags8a::CounterClockwise) {
            if (diff > 0)
                aim = corner_angle;
            else if (diff < -512)
                aim = angle_add(corner_angle, 512);  // angle_add
        } else {
            if (diff < 0)
                aim = corner_angle;
            else if (!(diff < 513))
                aim = angle_add(corner_angle, -512);
        }
        w->lockup_facing = aim;
        break;
    }
    case 269:
    case 278:
        base_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the sides' angles (No Mercy A_SIDE_IN_ANGLES)
        goto clamp_227;
    case 270:
        base_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the corners' in angles (No Mercy A_CORNER_IN_ANGLES)
    clamp_227:
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 228))
            aim = angle_add(base_angle, diff >= 0 ? -227 : 227);
        w->lockup_facing = angle_add(aim, 2048);  // faced about
        break;
    case 273:
    case 274:
    case 275:
    case 281:
        base_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);  // the side's angle by ring_zone
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 342))
            aim = angle_add(base_angle, diff >= 0 ? -341 : 341);
        w->lockup_facing = aim;
        break;
    case 261:
    case 262:
        w->flags_ea |= flags_ea::DownedTargetDive;  // a dive at a downed target
        [[fallthrough]];
    case 256:
    case 257:
    case 279:
        base_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 456))
            aim = angle_add(base_angle, diff >= 0 ? -455 : 455);
        w->lockup_facing = aim;
        if (mem_u32(w->move + 0x1C) & 0x8)
            w->lockup_facing = angle_add(aim, 2048);
        break;
    case 264:
        w->flags_ea |= flags_ea::DownedTargetDive;  // a dive at a downed target
        [[fallthrough]];
    case 263:
    case 280:
        base_angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // the corners' out angles (No Mercy A_CORNER_OUT_ANGLES)
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 1252))
            aim = angle_add(base_angle, diff >= 0 ? -1251 : 1251);
        w->lockup_facing = aim;
        if (mem_u32(w->move + 0x1C) & 0x8)
            w->lockup_facing = angle_add(aim, 2048);
        break;
    case 73:
        base_angle = angle_add(w->facing, 2048);  // the back of the facing
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 23))
            aim = angle_add(base_angle, diff >= 0 ? -22 : 22);
        w->lockup_facing = angle_add(aim, 2048);
        break;
    default:
        break;
    }
    // the reach: twice the move's +0x02 by the build's scale (0x8014EF80, f32 by attrs +0x14)
    f64 doubled_reach = (f64)mem_s16(w->move + 2);
    doubled_reach = doubled_reach + doubled_reach;
    f32 reach = (f32)(doubled_reach * (f64)mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + 20)));
    if (reach <= to_target[1]) {
        to_target[1] = reach;
        w->flags_ea |= flags_ea::ReachCut;  // cut short
    }
    if (to_target[1] <= min_reach)
        to_target[1] = min_reach;
    // vec_from_angle writes x / z over the record's words 0 / 2 (sp+0x10); y (the distance word) is left alone
    Vec3 along_aim;
    along_aim.x = to_target[0];
    along_aim.y = to_target[1];
    along_aim.z = to_target[2];
    vec_from_angle(aim, to_target[1], &along_aim);
    w->dive_target.x = w->point_120.x + along_aim.x;
    w->dive_target.z = w->point_120.z + along_aim.z;
}

// N64 0x801458C8: the worker of state 0x0A (state_0A_turnbuckle_perch passes the context block): up on the
// turnbuckle.
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4). Takes the context block's address; animations 5917+ /
// 5922-5931 (No Mercy 12084+ / 12089-12098); the climb kind's build bit is attrs +0x30 0x800000 (No Mercy
// +0x34 0x01) and the record flag +0x1C 0x08; the downed test is flags40 0x200 and the escape time the
// +0x42C byte; the tag is tag_try_partner(w, buttons) with L / C-up; no end_flags test; the rules test is
// rules 0x404 or match type 0x20000 with the opponent's flags40 0xB0 and flags_e9 0x08; the taunt counts a
// stat (stats_count(w, 0)) and moves flags_ee 0x02 to 0x04 (No Mercy spirit_update); step 4 marks location
// 0x44 before the +0x436 frame; step 5 is event 71 (No Mercy 74); the taunt's end is
// apply_damage(w, w, o) and stats_count_landed (No Mercy hit_move_copy / spirit_exchange).
// - Step 0 (weapon dropped, state_counter 0x01):
//   - on the apron the climb onto the turnbuckle (5926, or 5927 to the left when flags8a 0x04 is clear;
//     5928 / 5929 with flags8a 0x1000, cleared either way; aux_timer 4 / 5), step 2;
//   - from the ring the move's climb (5917 + climb kind) with the slide, a downed opponent getting the
//     +0x42C frames as escape time, step 1.
// - Steps 1-2: R sets state_counter 0x02, the in_byte word 0x04.
// - Step 1: the slide; then step 2 (or 5 when state_counter 0x01 is clear).
// - Step 2: at its end the facing by climb kind (0x8014E610, or 0x8014E620 from 2), the perch 5925, location
//   0x01, step 3.
// - Step 3 (act_flags 0x02, flags40 0x44, flags8a 0x100) waits for the dive:
//   - 0x04 within 150 frames taunts (move 233, step 6);
//   - L / C-up for an illegal man: the tag, or the way back (illegal_man_leave);
//   - A / B / C-down held runs the 150 frames out;
//   - it gets down (5923 / 5922 / 5931 / 5930 by climb kind, step 4) when told to, unable to act with the
//     opponent in the ring, or under the rules with the opponent out of the ring;
//   - otherwise the dive by climb_check (states 132-136), none also getting down.
// - Step 4: the climb down and events. Step 5: event 71.
// - Step 6: the taunt (act_flags 0x08, object_spawn_for_move, R gets down), at its end flags8c 0x80, the
//   damage, back to the perch.
void state_0A_turnbuckle_perch_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08, loaded once
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        weapon_release(w);  // No Mercy weapon_release(w, 0)
        if (w->flags40 & flags40::OnApron) {  // on the apron
            w->state_counter |= 0x1;
            s32 climb_kind;
            s32 anim;
            if (w->flags8a & flags8a::CounterClockwise) {
                climb_kind = 4;
                anim = (w->flags8a & flags8a::RunningClimb) ? 5928 : 5926;
            } else {
                climb_kind = 5;
                anim = (w->flags8a & flags8a::RunningClimb) ? 5929 : 5927;
            }
            w->aux_timer = (s16)climb_kind;
            w->flags8a &= (u16)~flags8a::RunningClimb;
            wrestler_set_anim(w, (s16)anim, 3);
            w->state_step = 2;
            return;
        }
        w->state_counter |= 0x1;
        wrestler_start_move(w, g_cur_slot, w->move_num);  // start the move (No Mercy wrestler_start_move)
        s32 climb_kind = (mem_u32(w->move + 0x1C) & 0x8) ? 0 : 2;
        if (mem_u32(w->attrs + 0x30) & 0x800000)
            climb_kind |= 1;
        w->aux_timer = (s16)climb_kind;
        wrestler_set_anim(w, climb_kind + 5917, 2);
        if (g_cur_opponent->flags40 & flags40::Down)  // down
            g_cur_opponent->escape = (s16)((u16)g_cur_opponent->escape + w->anim_player[4]);  // the animation's frames
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (g_cur_pressed & btn::R)
            w->state_counter |= 0x2;  // get down
        if ((s16)g_cur_in_byte != 0)
            w->state_counter |= 0x4;  // taunt
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        w->state_step = (w->state_counter & 0x1) ? (s16)(w->state_step + 1) : 5;
        return;
    case 2: {
        w->act_flags |= act_flags::Climbing;
        if (g_cur_pressed & btn::R)
            w->state_counter |= 0x2;
        if ((s16)g_cur_in_byte != 0)
            w->state_counter |= 0x4;
        if (w->anim_frames_left > 0)
            return;
        s32 climb_kind = w->aux_timer;
        if (climb_kind >= 0) {
            if (climb_kind < 2)
                w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // corner out angles
            else if (climb_kind < 6)
                w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // corner in angles
        }
        wrestler_set_anim(w, 5925, 1);  // the perch
        w->count_timer = 0;
        w->flags40 |= flags40::Busy;
        w->state_step++;
        return;
    }
    case 3: {
        w->act_flags |= act_flags::Perched;
        w->flags40 |= (flags40::Aerial | flags40::AtCornerPost);
        w->flags8a |= flags8a::HeadLook;
        if ((u8)match_can_interrupt())  // No Mercy match_can_interrupt
            w->state_counter |= 0x2;
        if (g_cur_pressed & btn::R)
            w->state_counter |= 0x2;
        if ((s16)g_cur_in_byte != 0)
            w->state_counter |= 0x4;
        u16 requests = w->state_counter;
        if (!(requests & 0x2)) {
            if ((requests & 0x4) && (s16)w->count_timer < 150) {
                w->state_counter = requests & 0xFFFB;
                wrestler_start_move(w, g_cur_slot, 233);  // the taunt move
                wrestler_set_anim(w, anim_style(w, 0), 1);
                stats_slot_count(w, 0);
                if (w->flags_ee & flags_ee::Special)
                    w->flags_ee = (u8)((w->flags_ee & (u8)~flags_ee::Special) | flags_ee::FinisherMode);
                w->flags8c &= (u16)~flags8c::TauntDone;
                taunt_hold_opponent(ctx);
                w->state_step = 6;
                return;
            }
            if ((g_cur_pressed & (btn::L | btn::CUp)) && !(w->flags_e9 & flags_e9::Legal)) {  // an illegal man
                if ((u8)tag_try_partner(w, g_cur_buttons))  // the tag
                    return;
                if ((u8)illegal_man_leave(w))
                    return;
            }
            if (g_cur_buttons & (btn::A | btn::B | btn::CDown)) {
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!(u8)wrestler_may_act(w) && (g_cur_opponent->flags40 & flags40::InRing))
            w->state_counter |= 0x2;
        if (((g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) || (g_match_type & match_type::Cage)) &&
            (g_cur_opponent->flags40 & (flags40::OnApron | flags40::OnFloor | flags40::CageWall)) &&
            (w->flags_e9 & flags_e9::Legal))
            w->state_counter |= 0x2;
        if (w->state_counter & 0x2) {
            s16 anim;
            switch (w->aux_timer) {
            case 0: case 1: anim = 5923; break;
            case 2: case 3: anim = 5922; break;
            case 4: anim = 5931; break;
            case 5: anim = 5930; break;
            default:
                // ? out of range the original (beql past the table at 0x80153B98) passes s2 as the caller left
                // it. Only step 0 writes aux_timer here (0-5).
                WM_UNDECOMPILED("state_0A_turnbuckle_perch_body: getting down with an out-of-range aux_timer");
            }
            wrestler_set_anim(w, anim, 1);
            w->state_step++;
            return;
        }
        s32 move_id = climb_check(w, g_cur_opponent);
        if ((s16)move_id == 0) {
            w->state_counter |= 0x2;
            return;
        }
        wrestler_start_move(w, g_cur_slot, (s16)move_id);
        s16 new_state;
        switch ((s16)((s16)move_id - 256)) {
        case 0: case 1: new_state = state::TurnbuckleDiveMoves256And257; break;    // 256 / 257
        case 5: case 6: new_state = state::TurnbuckleDiveMoves261And262; break;    // 261 / 262
        case 7: case 8: new_state = state::TurnbuckleDiveMoves263And264; break;    // 263 / 264
        case 23: new_state = state::TurnbuckleDiveMove279; break;                  // 279
        case 24: new_state = state::TurnbuckleDiveMove280; break;                  // 280
        default:
            // ? the original passes s3 as the caller left it (no table entry sets it).
            WM_UNDECOMPILED("state_0A_turnbuckle_perch_body: a dive of no state");
        }
        wrestler_set_state_now(w, new_state);  // No Mercy wrestler_set_state_now
        return;
    }
    case 4:
        w->act_flags |= act_flags::ClimbingDown;
        if (w->anim_frame < w->anim_player[14])
            w->flags40 |= (flags40::Aerial | flags40::AtCornerPost);
        move_event(ctx, 0);
        return;
    case 5:
        move_event(ctx, 71);
        return;
    case 6:
        w->act_flags |= act_flags::Taunting;
        w->flags40 |= (flags40::Aerial | flags40::AtCornerPost);
        w->count_timer = (u16)(w->count_timer + 1);
        object_spawn_for_move(w, nullptr, 1);
        if (g_cur_pressed & btn::R)
            w->state_counter |= 0x2;
        if (w->anim_frames_left > 0)
            return;
        w->flags8c |= flags8c::TauntDone;
        apply_damage(w, w, g_cur_opponent);
        wrestler_set_anim(w, 5925, 1);
        stats_count_landed(w);
        w->state_step = 3;
        return;
    default:
        return;
    }
}

// N64 0x80145FA0: the worker of state 0x7D (state_7D_rope_taunt passes the context block): up on the ropes.
// No Mercy: state_72_rope_taunt (0x8013B0B4). Takes the context block's address; attrs +0x34 0x1000 (No
// Mercy +0x38); 5936 / 5937 (No Mercy 12103 / 12104); flags_ea is not cleared; the taunt has no bounds set
// up (step 5 is only event 72, No Mercy 0x4B); step 2 counts a stat; step 3 clears the slot's frame bit
// every frame before the landing test; the height is inline (the slide from +0x431 on, not aerial_height);
// knock-off is wrestlers_knock_off_apron(w, 1, 1024); the end: still in step 3 (missed) the spirit, generic move 35
// hurting w when it lies and the settle (No Mercy special_move_land), else state 51 (No Mercy 48 on a
// landed flags_ea test).
// - Step 0: 5936 with attrs +0x34 0x1000, else anim_pick(ctx, 0, 0); the slide into place.
// - Step 1: the slide; then the springboard (step 2) or 5937 and step 5.
// - Step 2: at its end move 268 and its animation, step 3.
// - Steps 3-4: the landing test (step 3), the height, the flight (aerial_step), knock-off, and the end.
// - Step 5: event 72.
void state_7D_rope_taunt_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        s16 anim = 5936;
        if (!(mem_u32(g_cur_wrestler->attrs + 0x34) & 0x1000))
            anim = anim_pick(ctx, 0, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 1: {
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        Wrestler *w = g_cur_wrestler;
        if (mem_u32(w->attrs + 0x34) & 0x1000) {
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, 5937, 2);
        g_cur_wrestler->state_step = 5;
        return;
    }
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 268);  // the springboard move
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 1);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    case 3:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Move 268 maps to kind 5
        // there, so the value is not used.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 4: {
        Wrestler *w = g_cur_wrestler;
        // the height (inline): from the +0x431 frame on, a slide shrinking with the frames left
        s32 sliding = 0;
        f32 scale = 0.0f;  // ? f20, left unset in the original when not sliding (not used then)
        if (w->anim_player[9] < w->anim_frame) {
            f32 share = (f32)w->anim_frames_left / (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9]);
            scale = (f32)((f64)share * 8.0 + 6.0);
            sliding = 1;
        }
        if (sliding) {
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        wrestlers_knock_off_apron(g_cur_wrestler, flags40::Busy, hit_flags::OffApron);  // knock-off (No Mercy wrestlers_knock_off_apron)
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 3) {  // missed (No Mercy special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle state (No Mercy wrestler_set_state_now)
        return;
    }
    case 5:
        move_event(ctx, 72);
        return;
    default:
        return;
    }
}

// N64 0x801462B0: the worker of states 0x7E / 0x7F (state_7E_apron_move passes the context block): an aerial
// off the apron (0x7E move 269, 0x7F 270).
// No Mercy: state_73_apron_move (0x8013B34C). Takes the context block's address; flags_ea is not cleared;
// step 0 counts a stat (stats_slot_count(w, 0)); the downed test is flags40 0x200 and the escape time is a third
// of the +0x430 byte (No Mercy half of anim_player[8]); step 2 clears the slot's frame bit every frame
// before the landing test and falls into step 3; apron_aerial_tail is inline: the height (the slide from
// +0x431 on), aerial_step, no knock-off, and at the end (still step 2: missed) the spirit, generic move 35
// when lying and the settle, else state 51.
// - Step 0: the move (269 in state 126, else 270), its animation (mode 3), a stat, the slide into place.
// - Step 1: the slide.
// - Step 2: the landing test (on to step 3); steps 2-3 the height, the flight and the end.
void state_7E_apron_move_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, g_cur_wrestler->state == state::ApronMove ? 269 : 270);
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (o->flags40 & flags40::Down)  // down
            o->escape = (s16)((u16)o->escape + (u8)(g_cur_wrestler->anim_player[8] / 3));
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 269 / 270 map to
        // kinds 6 / 7 there, so the value is not used.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 3: {
        Wrestler *w = g_cur_wrestler;
        // the height (inline): from the +0x431 frame on, a slide shrinking with the frames left
        s32 sliding = 0;
        f32 scale = 0.0f;  // ? f20, left unset in the original when not sliding (not used then)
        if (w->anim_player[9] < w->anim_frame) {
            f32 share = (f32)w->anim_frames_left / (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9]);
            scale = (f32)((f64)share * 8.0 + 6.0);
            sliding = 1;
        }
        if (sliding) {
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 2) {  // missed (No Mercy special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle state (No Mercy wrestler_set_state_now)
        return;
    }
    default:
        return;
    }
}

// N64 0x8014656C: the worker of states 0x80-0x82 (state_80_apron_dive_move271 passes the context block): the dive
// from the apron.
// Close to No Mercy's state_75_apron_dive (0x8013B538), which the group does not pair: no flags_ea clear and
// no generic-move state; the frame bit is cleared in step 1 only, before the test; no landed stat.
// - Step 0: starts the move by state (0x80 move 271, 0x81 move 272, 0x82 the move in move_num), its
//   animation (mode 3), counts a stat (stats_slot_count), step 1.
// - Step 1: the slot's frame bit off, the landing test (special_move_kind; step 2 on a hit), on into step 2.
// - Steps 1-2 fly: the inline height (from the +0x431 frame on), aerial_step(w, o, 1) aimed.
// - At the end a miss (still step 1) costs the move's spirit and may hurt w itself; a hit settles (51).
void state_80_apron_dive_move271_body(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: slot +0x00, self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        // ? any other state leaves a2 (the move) as the caller left it; 0 here
        s16 move_id = 0;
        if (w->state == state::ApronDiveMove272)        // 0x81
            move_id = 272;
        else if (w->state == state::ApronToRingMove)   // 0x82: the move in move_num
            move_id = w->move_num;
        else if (w->state == state::ApronDiveMove271)   // 0x80
            move_id = 271;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);  // start the move (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 271 / 272 map
        // to kind 8 there, so the value is not used for them.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        [[fallthrough]];
    case 2: {
        w = g_cur_wrestler;
        // the height (No Mercy aerial_height(w, 0), inline): from the +0x431 frame on, slide by
        // frames_left / (+0x42C - +0x431) x 8 + 6
        if ((s32)w->anim_player[9] < w->anim_frame) {
            f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                    (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                  8.0 +
                              6.0);
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 1) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x801467F4: the body of state_83_running_flying_move (which passes the context block): the running flying
// move (278) off the run to a corner.
// Close to No Mercy's state_78_running_move (0x8013B9E0), which the group does not pair: no flags_ea clear,
// stats_slot_count(w, 0) after the animation, the frame bit cleared in step 1 only before the test, no landed
// stat, the height inline.
// - Step 0: corner_run_step until it takes off; then starts move 278, its animation (mode 1), counts a stat
//   (stats_slot_count), step 1.
// - Step 1: the slot's frame bit off, the landing test (special_move_kind; step 2 on a hit), on into step 2.
// - Steps 1-2 fly: the height (from the +0x431 frame on), aerial_step(w, o, 1).
// - At the end a miss (still step 1) costs the move's spirit and may hurt w itself; a hit settles (51).
void state_83_running_flying_move_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        if (!(u8)corner_run_step(ctx))
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 278);  // start move 278 (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 1);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Move 278 maps to
        // kind 9 there, so the value is not used for it.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        [[fallthrough]];
    case 2: {
        w = g_cur_wrestler;
        // the height (No Mercy aerial_height(w, 0), inline): from the +0x431 frame on, slide by
        // frames_left / (+0x42C - +0x431) x 8 + 6 (its own copies of 8.0 / 6.0 at 0x80153C60 / 0x80153C68)
        if ((s32)w->anim_player[9] < w->anim_frame) {
            f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                    (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                  8.0 +
                              6.0);
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 1) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80146BB0: the worker of state 0x7C (state_7C_running_move_off_the_side passes the context block): a
// running move at a target off the side (move_num; 267 straight to step 4).
// Close to No Mercy's state_71_running_target_move (0x8013BB78), which the group does not pair: no flags_ea
// clear, no climb_target / bounds_override set-up (the side mask comes from +0x78 bit 0 at each use),
// stats_slot_count(w, 0) in step 0 (not for 267); the frame bit is cleared in step 2 only; the miss / hit is
// told by the step (2 at the end is a miss); no wrestler_move_step_b, keep_in_bounds_self takes the side
// mask instead; step 4's move_event (0x2000) counts a stat and calls stats_count_landed when it fires.
// - Step 0: the move, its animation (mode 1); 267 to step 4, else stats_slot_count and step 1.
// - Step 1: at the end of the run-up, anim style 1 (mode 1), step 2.
// - Step 2: the frame bit off; from the +0x430 frame on flags40 0x08 -> 0x20; the landing test (step 3
//   on a hit); unless the end place (+0x42E) is 2, flags40 0x20 -> 0x08. On into step 3.
// - Steps 2-3: flags8a 0x40, wrestlers_knock_off_apron(w, 1, 0x400); from the +0x431 frame on flags8a 0x40 off and
//   the height (end place 2) or the bounds by side; at the end the miss (step 2) or the settle (51).
// - Step 4: the bounds by side (unless end place 2), then the events (0x2000).
void state_7C_running_move_off_the_side_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        wrestler_start_move(g_cur_wrestler, g_cur_slot, g_cur_wrestler->move_num);  // start the move (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 1);
        w = g_cur_wrestler;
        if (w->move_num == 267) {
            w->state_step = 4;
            return;
        }
        stats_slot_count(w, 0);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 1), 1);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {  // from the hit window's first frame (No Mercy AP_HIT_FROM)
            w->flags40 &= (u16)~flags40::InRing;            // out of the ring
            g_cur_wrestler->flags40 |= flags40::OnFloor;    // on the floor
        }
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 265 / 266 map
        // to kind 12 there; any other move_num reaching here would use the left-over value.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        w = g_cur_wrestler;
        if (w->anim_player[6] != 2) {  // end place (No Mercy anim_player[AP_END_PLACE])
            w->flags40 &= (u16)~flags40::OnFloor;          // off the floor
            g_cur_wrestler->flags40 |= flags40::InRing;    // in the ring
        }
        [[fallthrough]];
    case 3:
        g_cur_wrestler->flags8a |= flags8a::Airborne;  // in the air
        wrestlers_knock_off_apron(g_cur_wrestler, flags40::Busy, hit_flags::OffApron);  // No Mercy wrestlers_knock_off_apron
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {  // past the hit window (No Mercy AP_HOLD_FRAME)
            w->flags8a &= (u16)~flags8a::Airborne;
            w = g_cur_wrestler;
            if (w->anim_player[6] == 2) {
                // the height (No Mercy aerial_height(w, 0), inline): from the +0x431 frame on, slide by
                // frames_left / (+0x42C - +0x431) x 8 + 6
                if ((s32)w->anim_player[9] < w->anim_frame) {
                    f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                            (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                          8.0 +
                                      6.0);
                    wrestler_slide(w, scale);
                    if ((u8)pose_lying(w))
                        w->flags8a |= (flags8a::InMove | flags8a::Sliding);
                }
                keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
            } else {
                // the side mask by +0x78 bit 0 (No Mercy run_target): z sides 0xC00, else x sides 0x300
                s32 sides = ((u16)w->run_target & 0x1) ? 3072 : 768;
                keep_in_bounds_self(w, 4.0f, sides, 0xFFFFE);
            }
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 2) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    case 4:
        w = g_cur_wrestler;
        if (w->anim_player[6] != 2) {
            // the side mask by +0x78 bit 0 (No Mercy run_target): z sides 0xC00, else x sides 0x300
            s32 sides = ((u16)w->run_target & 0x1) ? 3072 : 768;
            keep_in_bounds_self(w, 4.0f, sides, 0xFFFFE);
        }
        if ((u8)move_event(ctx, 8192)) {
            stats_slot_count(g_cur_wrestler, 0);
            stats_count_landed(g_cur_wrestler);
        }
        return;
    default:
        return;
    }
}

// N64 0x8014904C: the apron / cage-wall d-pad walk input (1 when it started state 2).
// Close to No Mercy's input_apron_dpad (0x8013D8BC), which the group does not pair: the hold counter is a
// per-slot s16 table here (No Mercy w->apron_hold), not cleared off the apron, after a failed may_act_b or
// when it fires; a taken corner falls through to the cage-wall check; and a new cage-wall branch.
// - Mode 0: only clears the slot's hold counter (0x80166D80).
// - Mode 1, on the apron (flags40 0x10): the d-pad along the apron (side_input_check 1 / 2) held for 9
//   frames, with may_act_b: the corner is ring_zone (one back, mod 4, for 1, which sets flags8a 0x04);
//   unless someone present (+0x02 != -1) is in state 2 at that corner, dir = the corner and state 2 (apron
//   corner walk). No d-pad along it, or not held: the counter cleared.
// - Mode 1, on the cage wall (flags40 0x80) with C-up / C-right pressed: the d-pad by ring_zone in two tables
//   (0x8014F230 / 0x8014F240, a d-pad mask and a held mask each) gives +1 / -1; flags8a 0x04 set for +1,
//   cleared otherwise; dir = (ring_zone + it) & 3; when cage_wall_corner_clear says so, state 2.
s32 input_apron_dpad(Wrestler *w, s32 held_arg, s32 pressed_arg, s32 dpad_arg, s32 mode_arg) {
    const u16 held = (u16)held_arg;        // the buttons held (a1)
    const u16 pressed = (u16)pressed_arg;  // the buttons pressed (a2)
    const u16 dpad = (u16)dpad_arg;        // the walk's d-pad bits (a3)
    const s16 mode = (s16)mode_arg;        // the fifth (stack) argument, read as its low half
    const u8 slot = (u8)w->slot;
    const u32 hold = 0x80166D80 + 2 * (s32)(s8)slot;  // s16[4]: frames the d-pad has been held along the apron
    if (mode == 0) {
        mem_w16(hold, 0);
        return 0;
    }
    if (mode != 1)
        return 0;
    if (w->flags40 & flags40::OnApron) {  // on the apron
        s32 along_word = side_input_check(w, dpad);  // No Mercy side_input_check
        s16 along = (s16)along_word;
        if (along == 0 || (u16)(held & dpad) == 0) {
            mem_w16(hold, 0);
            goto cage_wall;
        }
        if (!(u8)may_act_b(w, dpad))
            goto cage_wall;
        mem_w16(hold, (u16)(mem_u16(hold) + 1));
        if (mem_s16(hold) < 9)
            goto cage_wall;
        u16 corner = (u16)w->ring_zone;  // lhu +0x68
        if (along == 1)  // the asm compares with the mode register, 1 here
            corner = (u16)((corner - 1) & 3);
        s16 i;
        for (i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            // +0x02: ? present (No Mercy roster_id, -1 for an empty slot)
            if (o->roster_id != -1 && o->state == state::ApronCornerWalk && o->dir == (s16)corner)  // 2: apron corner walk
                break;
        }
        if (i < 4)
            goto cage_wall;  // someone walks to that corner already
        w->flags8a &= (u16)~flags8a::CounterClockwise;
        if ((s16)along_word == 1)
            w->flags8a |= flags8a::CounterClockwise;  // the other way round (No Mercy flags8a CounterClockwise)
        w->dir = (s16)corner;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // apron corner walk (No Mercy wrestler_set_state_now)
        return 1;
    }
cage_wall:
    if (!(w->flags40 & flags40::CageWall))  // on the cage wall
        return 0;
    if (!(pressed & (btn::CUp | btn::CRight)))  // C-up or C-right
        return 0;
    {
        u32 row = 4 * (s32)w->ring_zone;  // lh +0x68
        s32 step = 0;
        if (mem_u16(0x8014F230 + row) & dpad)
            step = (mem_u16(0x8014F232 + row) & held) != 0;
        if (mem_u16(0x8014F240 + row) & dpad) {
            if (mem_u16(0x8014F242 + row) & held)
                step = step - 1;
        }
        if ((s16)step == 0)
            return 0;
        if ((s16)step == 1)
            w->flags8a |= flags8a::CounterClockwise;
        else
            w->flags8a &= (u16)~flags8a::CounterClockwise;
        w->dir = (s16)(((u16)w->ring_zone + step) & 3);  // lhu +0x68
        if (!(u8)cage_wall_corner_clear(w))
            return 0;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // apron corner walk (No Mercy wrestler_set_state_now)
        return 1;
    }
}

// N64 0x801494FC: C-up with the d-pad: getting down, climbing onto the apron or up / down the cage wall (1
// when it acted). The d-pad bits are `dpad` (the walk's), masked with the buttons held.
// Resembles No Mercy's input_c_up (0x8013DA8C), which the group does not pair: tables by side instead of
// zone_info, no raised places / tables.
// - In the ring (flags40 0x08) with C-up: the d-pad's 8-way direction (dpad_dir8) in 0x8014E66E against
//   the held d-pad; dir = dpad_to_side; the tag (tag_try_partner), else drop down (121).
// - On the apron (0x10): dir = ring_zone_of(point_120); with C-up and the side's d-pad (0x8014E638): in a
//   tag match the tag, else the illegal-man leave or partner_in_move; then with illegal_check climb onto
//   (122). With the side's other d-pad (0x8014E630) and may_leave_ring: dir = dpad_ring_side, drop down (121).
// - On the floor (0x20) with C-up: dir = ring_zone_of(point_120); the side's d-pad (0x8014E638) with
//   illegal_check: climb onto (122).
// - On the cage wall (0x80): up (d-pad up, dpad 0x20) counts climb_counter; at once with C-up or at 21
//   frames: 181. Down (d-pad down, dpad 0x10) the same, then dir = ring_zone and climb onto (122).
s32 input_c_up(u32 ctx, u16 dpad) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    if ((w->flags40 & flags40::InRing) && (g_cur_pressed & btn::CUp)) {  // in the ring, C-up
        u16 held_dpad = (u16)(g_cur_buttons & dpad);
        s16 direction = (s16)dpad_dir8(dpad);  // dpad_dir8's d + 1 (0 none)
        // ? a u16 table read at 0x8014E66E + 2 x direction (perhaps 0x8014E670 indexed from 1)
        if (mem_u16(A_DPAD_BUTTONS + 2 * (s32)direction) & held_dpad) {
            g_cur_wrestler->dir = (s16)dpad_to_side(held_dpad);
            if ((u8)tag_try_partner(g_cur_wrestler, g_cur_buttons))  // the tag
                return 1;
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // drop down (No Mercy wrestler_set_state_now)
            return 1;
        }
    }
    w = g_cur_wrestler;
    if (w->flags40 & flags40::OnApron) {  // on the apron
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        if (g_cur_pressed & btn::CUp) {  // C-up
            w = g_cur_wrestler;
            if (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
                if (g_match_type & match_type::Tag) {  // tag
                    if ((u8)tag_try_partner(w, g_cur_buttons))  // a1 still holds the buttons
                        return 1;
                    if (!(u8)illegal_check(g_cur_wrestler)) {
                        if ((u8)illegal_man_leave(g_cur_wrestler))
                            return 1;
                    } else {
                        partner_in_move(g_cur_wrestler);
                    }
                }
                if ((u8)illegal_check(g_cur_wrestler))
                    goto climb_onto;
                w = g_cur_wrestler;
            }
            if (mem_u16(A_SIDE_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
                if ((u8)may_leave_ring(w)) {
                    g_cur_wrestler->dir = dpad_ring_side(g_cur_wrestler, dpad);
                    wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // drop down
                    return 1;
                }
            }
        }
        w = g_cur_wrestler;
    }
    if ((w->flags40 & flags40::OnFloor) && (g_cur_pressed & btn::CUp)) {  // on the floor, C-up
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        w = g_cur_wrestler;
        if (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
            if ((u8)illegal_check(w))
                goto climb_onto;
        }
    }
    w = g_cur_wrestler;
    if (!(w->flags40 & flags40::CageWall))  // on the cage wall
        return 0;
    if ((g_cur_buttons & btn::DUp) && (dpad & 0x20)) {
        w->climb_counter = (s16)(w->climb_counter + 1);
        if ((g_cur_pressed & btn::CUp) || !(g_cur_wrestler->climb_counter < 21)) {
            wrestler_set_state_now(g_cur_wrestler, state::CageTopClimbOver);  // 0xB5: ? on up the cage
            return 1;
        }
    }
    if (!(g_cur_buttons & btn::DDown))
        return 0;
    if (!(dpad & 0x10))
        return 0;
    g_cur_wrestler->climb_counter = (s16)(g_cur_wrestler->climb_counter + 1);
    if (!(g_cur_pressed & btn::CUp) && g_cur_wrestler->climb_counter < 21)
        return 0;
    w = g_cur_wrestler;
    w->dir = (s16)(u16)w->ring_zone;  // lhu +0x68 -> sh +0x6A
climb_onto:
    wrestler_set_state_now(g_cur_wrestler, state::ClimbOnto);  // climb onto (No Mercy wrestler_set_state_now)
    return 1;
}

// N64 0x8014A194: R held from standing: the block and its special cases (1 when it acted).
// Resembles No Mercy's input_r (0x8013E9C4), which the group does not pair.
// - On the cage wall: 179 (0xB3). On the apron: 9 (apron dodge).
// - At a downed opponent (flags40 0x200 without 0x01) in the same place (0x28) that
//   running_ground_attack_check finds within 100: the weapon dropped, the pick-up pair 59 / 60.
// - At one with frame_flags 0x01 (not 0x02), both in the ring, the context distance under 120: the weapon
//   dropped, the corner pull-down pair 61 / 62.
// - At one with frame_flags 0x08, both in the ring, under 120: the weapon dropped, the yank-down pair 67 / 68.
// - Else the weapon dropped and the block (79).
s32 input_r(u32 ctx) {
    if (!(g_cur_buttons & btn::R))
        return 0;
    Wrestler *w = g_cur_wrestler;
    u16 place = w->flags40;
    if (place & flags40::CageWall) {  // on the cage wall
        wrestler_set_state_now(w, state::CageWallTurnToOpponent);  // 0xB3 (No Mercy wrestler_set_state_now)
        return 1;
    }
    if (place & flags40::OnApron) {  // on the apron
        wrestler_set_state_now(w, state::ApronDodge);  // apron dodge
        return 1;
    }
    Wrestler *o = g_cur_opponent;
    u16 o_place = o->flags40;
    if ((o_place & flags40::Down) && !(o_place & flags40::Busy) && (place & o_place & (flags40::InRing | flags40::OnFloor))) {  // down, not busy, same place
        if ((u8)running_ground_attack_check(g_cur_wrestler, g_cur_opponent, 100.0f, nullptr, 0)) {
            weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
            wrestler_pair_set_state_move(g_cur_wrestler, state::PickUpDownedOpponentAttacker, g_cur_opponent, state::PickUpDownedOpponentDefender);  // pick-up pair (No Mercy wrestler_pair_set_state_move)
            return 1;
        }
    }
    o = g_cur_opponent;
    // ctx +0x30 (0x80158920): ? the distance to the opponent (No Mercy w->opp_distance)
    if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) &&
        (g_cur_wrestler->flags40 & o->flags40 & flags40::InRing) && (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CornerPullDownAttacker, g_cur_opponent, state::CornerPullDownDefender);  // corner pull-down pair
        return 1;
    }
    o = g_cur_opponent;
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (g_cur_wrestler->flags40 & o->flags40 & flags40::InRing) &&
        (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::YankDownAttacker, g_cur_opponent, state::YankDownDefender);  // yank-down pair
        return 1;
    }
    weapon_release(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // block
    return 1;
}

// N64 0x8014A65C: C-left held at an opponent in the same place (ring or floor): the ground and corner
// pairs (1 when it acted).
// Resembles the anyone part of No Mercy's input_c_left_held (0x8013EE00), which the group does not pair: no
// guest referee, no weapon use, nothing done when none applies.
// - At a downed opponent (flags40 0x200 without 0x01) that running_ground_attack_check finds within 100:
//   the weapon dropped, the flip pair 57 / 58.
// - At one in state 53 (dazed) under 85: the weapon dropped, the spin pair 155 / 156.
// - At one with frame_flags 0x01 (not 0x02) under 120: the weapon dropped, the place-on-top pair 63 / 64.
s32 input_c_left_held(u32 ctx) {
    Wrestler *o = g_cur_opponent;
    if (!(g_cur_wrestler->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)))  // the same place: ring or floor
        return 0;
    if (!(g_cur_buttons & btn::CLeft))
        return 0;
    // the asm loads the word at +0x40 (flags40 in the high half, flags88 in the low) and tests
    // & 0x02010000 == 0x02000000: flags40 0x200 without 0x01
    if ((o->flags40 & (flags40::Down | flags40::Busy)) == flags40::Down) {  // down, not busy
        if ((u8)running_ground_attack_check(g_cur_wrestler, g_cur_opponent, 100.0f, nullptr, 0)) {
            weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
            wrestler_pair_set_state_move(g_cur_wrestler, state::FlipDownedOpponentAttacker, g_cur_opponent, state::FlipDownedOpponentDefender);  // flip pair (No Mercy wrestler_pair_set_state_move)
            return 1;
        }
    }
    // ctx +0x30 (0x80158920): ? the distance to the opponent (No Mercy w->opp_distance)
    if (g_cur_opponent->state == state::Dazed && (f64)mem_f32(ctx + 0x30) < 85.0) {  // dazed
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::SpinDazedOpponentAttacker, g_cur_opponent, state::SpinDazedOpponentDefender);  // spin pair
        return 1;
    }
    u8 o_frame_flags = g_cur_opponent->frame_flags;
    if (!(o_frame_flags & frame_flags::CornerSlumped))
        return 0;
    if (o_frame_flags & frame_flags::CornerSlumpRising)
        return 0;
    if (!((f64)mem_f32(ctx + 0x30) < 120.0))
        return 0;
    weapon_release(g_cur_wrestler);
    wrestler_pair_set_state_move(g_cur_wrestler, state::CornerPlaceOnTopAttacker, g_cur_opponent, state::CornerPlaceOnTopDefender);  // place-on-top pair
    return 1;
}

// N64 0x8014A7B8: the control stick pushed (the context block's +0x24): 1 when it acted.
// - The weapon is dropped first.
// - On the cage wall: 187 (0xBB).
// - With move_allowed(w, o, 102): the grapple attempt (83) at step 3 with flags78 = 0x400000.
// - Else the taunt (27).
// Resembles No Mercy's input_stick (0x8013F538), which the group does not pair:
// - the weapon dropped in every case;
// - the cage wall goes to 187 (No Mercy returns 0);
// - command 102 (No Mercy move 94 through move_allowed).
s32 input_stick(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, opponent +0x0C, +0x24
    if ((s16)g_cur_in_byte == 0)  // lh +0x24
        return 0;
    weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
    Wrestler *w = g_cur_wrestler;
    if (w->flags40 & flags40::CageWall) {  // on the cage wall
        wrestler_set_state_now(w, state::CageWallTaunt);  // 0xBB (No Mercy wrestler_set_state_now)
        return 1;
    }
    if ((u8)move_allowed(w, g_cur_opponent, 102)) {  // No Mercy move_allowed
        wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);  // grapple attempt
        g_cur_wrestler->state_step = 3;
        g_cur_wrestler->flags78 = flags78::FinisherCalled;  // the taunt as a move (No Mercy flags78 FinisherCalled)
        return 1;
    }
    wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt
    return 1;
}

// N64 0x8014A858: C-up pressed: the tag (tag_try_partner with the buttons held); 1 when made.
// Resembles No Mercy's input_tag (0x8013F5D4), which the group does not pair.
s32 input_tag(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, buttons +0x1C, pressed +0x1E
    if (!(g_cur_pressed & btn::CUp))  // C-up
        return 0;
    return (u8)tag_try_partner(g_cur_wrestler, g_cur_buttons) ? 1 : 0;
}

// N64 0x8014A89C: with Z in `buttons` and flags_ee 0x04 set: clears flags_ee 0x04 and sets spirit to 50.
// No caller in the overlay's direct calls (perhaps reached through a pointer, or unused).
void finisher_mode_end(Wrestler *w, u16 buttons) {
    if (!(buttons & btn::Z))
        return;
    u8 old_flags = w->flags_ee;
    if (!(old_flags & flags_ee::FinisherMode))
        return;
    w->flags_ee = (u8)(old_flags & (u8)~flags_ee::FinisherMode);
    w->spirit = 50;
}

// N64 0x8014B274: state 0xA8's worker (takes the context block 0x801588F0): a sidestep / roll to one side.
// The side comes from the d-pad (DRight / DLeft held); without either, the angle to the opponent picks one
// and the bit is OR-ed into the held buttons. Animations 5968 .. 5971 (by flags8a 0x01 and the side), then
// 5972 / 5973 moving 4.5 a frame at a quarter turn off the facing, and get-up (0x52) at the end.
// - Step 0: the side (DRight / DLeft); 0x1751 | (DLeft ? 0 : 0x1753) with flags8a 0x01, else
//   0x1750 | (DLeft ? 0 : 0x1752), mode 6; step + 1.
// - Step 1: kept in bounds (2.0); at the animation's end, without flags8a 0x01 the facing turns a half turn;
//   anim_end_apply; from 5968 / 5969 the roll 5972 at facing - 1024, from 5970 / 5971 5973 at facing + 1024
//   (mode 1), step_vec 4.5 along that angle; step + 1.
// - Step 2: moved by step_vec, kept in bounds (2.0); at the end flags8a 0x01 is set and get_up (0x52).
void state_A8_side_roll_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    // ? s1 / s2 are only set on some paths: with an animation outside 5968 .. 5971 at step 1 the original
    // passes whatever the caller left in s1 / s2 (step 0 always sets one of 5968 .. 5971, so not reached)
    s32 anim = 0;
    s32 angle = 0;
    switch (w->state_step) {
    case 0: {
        if (!(g_cur_buttons & (btn::DLeft | btn::DRight))) {  // ctx +0x1C
            angle = angle_diff(w->facing, mem_s32(ctx + 0x38));  // angle_diff to the opponent (ctx +0x38)
            if (g_cur_wrestler->flags8a & flags8a::FaceDown) {
                if (angle >= 0)
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DRight);
                else
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DLeft);
            } else {
                if (angle < 0)
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DRight);
                else
                    g_cur_buttons = (u16)(g_cur_buttons | btn::DLeft);
            }
        }
        if (g_cur_wrestler->flags8a & flags8a::FaceDown)
            anim = (((g_cur_buttons & btn::DLeft) == 0) ? 0x1753 : 0) | 0x1751;  // 5971 / 5969
        else
            anim = (((g_cur_buttons & btn::DLeft) == 0) ? 0x1752 : 0) | 0x1750;  // 5970 / 5968
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (!(g_cur_wrestler->flags8a & flags8a::FaceDown))
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, 2048);  // angle_add: a half turn
        anim_end_apply(g_cur_wrestler);
        s16 side_anim = g_cur_wrestler->anim_id;
        if (side_anim >= 5968) {
            if (side_anim < 5970) {
                anim = 5972;
                angle = angle_add(g_cur_wrestler->facing, -1024);
            } else if (side_anim < 5972) {
                anim = 5973;
                angle = angle_add(g_cur_wrestler->facing, 1024);
            }
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        vec_from_angle(angle, 4.5f, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        wrestler_translate_xz(w, &w->step_vec);  // move by step_vec
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            g_cur_wrestler->flags8a |= flags8a::FaceDown;
            wrestler_set_state_now(g_cur_wrestler, state::GetUp);  // get_up (0x52)
        }
        return;
    default:
        return;
    }
}

// N64 0x8014B4D0: gives w a weapon (the crowd weapon grab, how 1): a free object slot (object_free_slot; 0
// returned without one) becomes w's held object (the per-slot byte table 0x80166E50, flags_ef 0x01), its
// 48-byte record (0x80166D90) taking a kind and w's slot (+2). Returns 1 when it gave one.
// - how 0x04: the kind from the 2-byte table at 0x8014F25F by attrs +8 (0 returned when attrs +8 is 0).
// - Else with a special (attrs +9) on an 80% roll (chance_check 800) the table at 0x8014F28D by attrs +9.
// - Else one of 8 from the table at 0x8014F27D (rand_pool_next % 8).
// - A kind below 17 also sets flags_ef 0x02; how 0x02 copies the kind to +1.
s32 weapon_pick_type(Wrestler *w, s32 how) {
    if ((how & 0x4) && mem_s8(w->attrs + 8) == 0)
        return 0;
    s8 slot = object_free_slot();
    if (slot == -1)
        return 0;
    w->flags_ef |= flags_ef::HoldingWeapon;
    mem_w8(A_HELD_OBJECT + (u32)(s32)w->slot, (u8)slot);  // the slot's held object
    u8 kind;
    if (how & 0x4) {
        kind = mem_u8(0x8014F25F + (u32)(2 * (s32)mem_s8(w->attrs + 8)));  // the place's kind (No Mercy 0x8014E05B)
    } else if (mem_s8(w->attrs + 9) != 0 && (s8)chance_check(800) != 0) {
        kind = mem_u8(0x8014F28D + (u32)(2 * (s32)mem_s8(w->attrs + 9)));  // the wrestler's special
    } else {
        s16 roll = (s16)rand_pool_next();
        s16 pick = (s16)(roll % 8);
        kind = mem_u8(0x8014F27D + (u32)((s32)pick * 2));  // sll 16 / sra 15  // the crowd kinds (No Mercy g_crowd_weapon_types)
    }
    u32 obj = A_OBJECTS + 48u * (u32)(s32)slot;  // the object records (No Mercy's A_OBJECTS)
    mem_w8(obj + 0, kind);
    if ((s8)kind < 17)
        w->flags_ef |= flags_ef::WeaponKindBelow17;
    mem_w8(obj + 2, (u8)w->slot);  // the holder
    if (how & 0x2)
        mem_w8(obj + 1, mem_u8(obj + 0));
    return 1;
}

// N64 0x8014B678: empties the four 48-byte object records at 0x80166D90: kind bytes +0 / +1 and the
// holder +2 -1, flags +3 0, the position (+4 / +8 / +0xC) and the four angle words (+0x10 .. +0x1C) 0.
void objects_clear_all() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        mem_w8(obj + 0, 0xFF);
        mem_w8(obj + 1, 0xFF);
        mem_w8(obj + 2, 0xFF);
        mem_w8(obj + 3, 0);
        mem_w32(obj + 0x04, 0);
        mem_w32(obj + 0x0C, 0);
        mem_w32(obj + 0x08, 0);
        mem_w32(obj + 0x10, 0);
        mem_w32(obj + 0x18, 0);
        mem_w32(obj + 0x14, 0);
        mem_w32(obj + 0x1C, 0);
    }
}

// N64 0x8014B73C: every object's frame (the four 48-byte records at 0x80166D90), by its flags byte +3:
// - 0x01 (dropped): falls 10 a frame; below the floor (90 with 0x08, the ring; else 0) it is gone (kind,
//   holder -1, flags 0).
// - 0x02 / 0x04 (thrown): moves along the angle +0x1C by the speed +0x20 (vec_from_angle), up by +0x28;
//   the speed changes by +0x24 and the rise by +0x2C, each kept above 1.0.
void objects_update() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if (mem_u8(obj + 3) == 0)
            continue;
        if (mem_u8(obj + 3) & object_flags::Falling) {
            f32 y = (f32)((f64)mem_f32(obj + 8) - 10.0);
            f32 floor = 0.0f;
            mem_wf32(obj + 8, y);
            if (mem_u8(obj + 3) & object_flags::InRing)
                floor = 90.0f;
            if (y < floor) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        if (!(mem_u8(obj + 3) & object_flags::Thrown))
            continue;
        Vec3 step;  // sp+16
        vec_from_angle(mem_s32(obj + 0x1C), mem_f32(obj + 0x20), &step);
        mem_wf32(obj + 0x04, mem_f32(obj + 0x04) + step.x);
        f32 z = mem_f32(obj + 0x0C) + step.z;
        f32 speed = mem_f32(obj + 0x20) + mem_f32(obj + 0x24);
        f32 y = mem_f32(obj + 0x08) + mem_f32(obj + 0x28);
        mem_wf32(obj + 0x0C, z);
        mem_wf32(obj + 0x20, speed);
        mem_wf32(obj + 0x08, y);
        if ((f64)speed <= 1.0)
            mem_wf32(obj + 0x20, 1.0f);
        f32 rise = mem_f32(obj + 0x28) + mem_f32(obj + 0x2C);
        mem_wf32(obj + 0x28, rise);
        if ((f64)rise <= 1.0)
            mem_wf32(obj + 0x28, 1.0f);
    }
}

// object_model_update's pose argument for an object record kept in RDRAM: the position (+4) and the four
// angle words (+0x10 .. +0x1C) copied to a host temporary and back (the original passes the record's +4).
// static: no N64 address of its own (the original passes the address).
static void object_model_update_at(s32 obj, s32 holder, s32 type, u32 io) {
    struct { Vec3 pos; s32 angle[4]; } pose;
    pose.pos.x = mem_f32(io + 0);
    pose.pos.y = mem_f32(io + 4);
    pose.pos.z = mem_f32(io + 8);
    for (u32 k = 0; k < 4; k++)
        pose.angle[k] = mem_s32(io + 12 + 4 * k);
    object_model_update(obj, holder, type, &pose);
    mem_wf32(io + 0, pose.pos.x);
    mem_wf32(io + 4, pose.pos.y);
    mem_wf32(io + 8, pose.pos.z);
    for (u32 k = 0; k < 4; k++)
        mem_w32(io + 12 + 4 * k, (u32)pose.angle[k]);
}

// N64 0x8014B9A8: poses the four objects.
// - First a thrown one (kind +1 21 or 22) whose model byte (0x8009F128, 92 bytes an object) is 1 is gone
//   (kind, holder -1, flags 0).
// - Then each is posed for its holder (+2) as its kind +1 (object_model_update with the record's position
//   and angles).
void objects_cleanup() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if ((u32)(mem_u8(obj + 1) - 21) < 2 && mem_u8(A_OBJ_MODELS + 92u * (u32)(s32)i) == 1) {
            mem_w8(obj + 0, 0xFF);
            mem_w8(obj + 1, 0xFF);
            mem_w8(obj + 2, 0xFF);
            mem_w8(obj + 3, 0);
        }
        object_model_update_at(i, mem_s8(obj + 2), mem_s8(obj + 1), obj + 4);
    }
}

// N64 0x8014BABC: the replay recorder's objects frame: four 12-byte entries at `rec`, one per object record
// (0x80166D90): the holder (+2) and kind (+1) bytes, the position x / y / z x 10 as s16, and the four angle
// words / 16 as bytes.
void replay_record_objects(u32 rec) {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u32 out = rec + 12u * (u32)(s32)i;
        mem_w8(out + 0, mem_u8(obj + 2));
        mem_w8(out + 1, mem_u8(obj + 1));
        mem_w16(out + 2, (u16)(s32)((f64)mem_f32(obj + 0x04) * 10.0));  // trunc.w.d
        mem_w16(out + 4, (u16)(s32)((f64)mem_f32(obj + 0x08) * 10.0));
        mem_w16(out + 6, (u16)(s32)((f64)mem_f32(obj + 0x0C) * 10.0));
        mem_w8(out + 8, (u8)(s32)((f64)mem_s32(obj + 0x10) * 0.0625));  // cvt.d.w: the words are integers
        mem_w8(out + 9, (u8)(s32)((f64)mem_s32(obj + 0x14) * 0.0625));
        mem_w8(out + 10, (u8)(s32)((f64)mem_s32(obj + 0x18) * 0.0625));
        mem_w8(out + 11, (u8)(s32)((f64)mem_s32(obj + 0x1C) * 0.0625));
    }
}

// N64 0x8014BC98: w drops its held weapon (flags_ef 0x01; No Mercy's weapon_release): flags_ef 0x03 off, the
// object loose (holder -1, posed in place by object_model_update), then falling (flags +3 0x01; 0x09 when w
// is at flags40 0x08, to the ring's floor).
void weapon_release(Wrestler *w) {
    u8 weapon_flags = w->flags_ef;
    if (!(weapon_flags & flags_ef::HoldingWeapon))
        return;
    w->flags_ef = weapon_flags & (u8)~(flags_ef::HoldingWeapon | flags_ef::WeaponKindBelow17);
    s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // the slot's held object
    // ? the object index is not checked (-1 would reach record -1)
    u32 obj = A_OBJECTS + (u32)(48 * (s32)object);
    mem_w8(obj + 2, 0xFF);
    object_model_update_at(object, -1, mem_s8(obj + 1), obj + 4);
    u8 record_flags = mem_u8(obj + 3);
    mem_w8(obj + 3, record_flags | object_flags::Falling);
    if (w->flags40 & flags40::InRing)
        mem_w8(obj + 3, record_flags | (object_flags::Falling | object_flags::InRing));
}

// N64 0x8014BD58: where w's held weapon strikes from: of the probe points of its model record (0x8009F128,
// 92 bytes an object: the s8 count at +1, 12-byte points from +0x2C, x negated) the nearest to and farthest
// from w's point_120 (vec_xz_offset's distance) give the midpoint in `out`. Returns half the distance
// between those two (the reach).
f32 weapon_tip_point(Wrestler *w, Vec3 *out) {
    s32 object = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // the slot's held object
    u32 model = A_OBJ_MODELS + (u32)(92 * object);
    f32 near_dist = 1000.0f;
    f32 far_dist = 0.0f;
    // ? the original leaves both points unset (stack) when no probe is nearer than 1000 / farther than 0
    Vec3 near_point = {0.0f, 0.0f, 0.0f};  // sp+16
    Vec3 far_point = {0.0f, 0.0f, 0.0f};   // sp+32
    for (s16 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = model + 0x2C + 12u * (u32)(s32)k;
        Vec3 point;  // sp+48
        point.x = -mem_f32(probe + 0);
        point.z = mem_f32(probe + 8);
        point.y = mem_f32(probe + 4);
        f32 dist = vec_xz_offset(&w->point_120, &point, nullptr);
        if (dist < near_dist) {
            near_dist = dist;
            near_point = point;
        }
        if (far_dist < dist) {
            far_dist = dist;
            far_point = point;
        }
    }
    out->x = (f32)((f64)near_point.x + (f64)(far_point.x - near_point.x) * 0.5);
    out->z = (f32)((f64)near_point.z + (f64)(far_point.z - near_point.z) * 0.5);
    out->y = (f32)((f64)near_point.y + (f64)(far_point.y - near_point.y) * 0.5);
    return (f32)((f64)vec_xz_offset(&near_point, &far_point, nullptr) * 0.5);
}

// N64 0x8014C320: a move that throws an object (the animation player's byte +0x434 set) stamps the object's
// texture on the other wrestler (texture_stamp_by_class with o's slot and w's held object) at 7 frames past the spawn
// frame (+0x435).
void move_texture_stamp(Wrestler *w, Wrestler *o) {
    if (w->anim_player[12] == 0)  // the animation player's object kind (No Mercy's anim_player[12])
        return;
    if (w->anim_frame != w->anim_player[13] + 7)  // its spawn frame (anim_player[13])
        return;
    texture_stamp_by_class(o->slot, mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot));  // the slot's held object
}

// N64 0x8014C36C: state 0x95's worker (takes the context block 0x801588F0): taking a weapon from the crowd.
// - Step 0: flags40 0x01; any held weapon dropped (weapon_release); the stand set's 1 (anim_pick 1, mode 2)
//   and the scripted slide (pair_scripted_place); step + 1, then on into step 1.
// - Step 1: flags40 0x01; when the slide ends, the grab 6205 (mode 2) and, with a crowd weapon (attrs +6)
//   and the chance (chance_roll 10), the weapon (weapon_pick_type 1); step + 1.
// - Step 2: at the animation's end, with a weapon its kind +0 copied to +1 and 6207 (6208 with flags_ef
//   0x02), else 6206 (mode 1); step + 1.
// - Step 3: at the animation's end anim_end_apply and stand (0x01).
void state_95_crowd_weapon_grab_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->flags40 |= flags40::Busy;
        weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
        wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->flags40 |= flags40::Busy;
        if ((s8)pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        wrestler_set_anim(g_cur_wrestler, 6205, 2);
        if (mem_s8(g_cur_wrestler->attrs + 6) != 0 && (s8)chance_roll(g_cur_wrestler, nullptr, 10) != 0)
            weapon_pick_type(g_cur_wrestler, 1);
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->flags_ef & flags_ef::HoldingWeapon) {
            s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)g_cur_slot);  // ctx +0: the slot's held object
            u32 obj = A_OBJECTS + (u32)(48 * (s32)object);
            mem_w8(obj + 1, mem_u8(obj + 0));
            anim = (g_cur_wrestler->flags_ef & flags_ef::WeaponKindBelow17) ? 6208 : 6207;
        } else {
            anim = 6206;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);  // stand (0x01)
        return;
    default:
        return;
    }
}

}  // namespace wm2000
