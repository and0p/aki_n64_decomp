// vp_pause.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_pause.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E7050: appends the pause menu's backdrop at *dl and steps its slide.
// - The step (0x801516A7, 0-6) picks the opening `off` from the s8 table 0x801516A0.
// - Translucent black (prim colour 0x00000080) G_FILLRECTs: a panel x 155-325 that opens from y 115-125 to
//   115 - off .. 125 + off (as four quarters), a bar y 41-58 that is 4 x off wide centred on x 240 and a bar
//   y 183-200 from x 230 - 3 off to 250 + 3 off.
// - `opening` 1 steps the slide up, anything else down.
// - Returns 1 when it was already fully open (clamped at 6) or fully closed (clamped at 0).
// No Mercy: pause_menu_backdrop (0x800DA310). The lower bar runs 230 - 3 off .. 250 + 3 off (20 pixels wide when shut)
// where No Mercy's is 240 - 3 off .. 240 + 3 off; otherwise only the addresses differ.
s32 pause_menu_backdrop(u32 *dl, s16 opening) {
    s32 done = 0;
    u32 list_pos = *dl;
    // The original reads the step once and the table entry again at every use.
    u32 slide_entry = 0x801516A0 + (u32)(s32)mem_s8(0x801516A7);  // No Mercy's A_PAUSE_SLIDE[A_PAUSE_SLIDE_STEP]
    mem_w32(list_pos + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(list_pos + 4, 0x00000080);  // black, alpha 128
    mem_w32(list_pos + 8, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(list_pos + 12, 0x00504240);
    mem_w32(list_pos + 16, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(list_pos + 20, 0xFFFDF6FB);
    mem_w32(list_pos + 24, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(list_pos + 28, 0);
    // G_FILLRECT: w0 = lrx << 14 | lry << 2 (10.2), w1 = ulx, uly.
    mem_w32(list_pos + 32, 0xF63C01E0);  // (155, 115 - off) - (240, 120)
    mem_w32(list_pos + 36, (((u32)(115 - mem_s8(slide_entry)) & 0x3FF) << 2) | 0x0026C000);
    mem_w32(list_pos + 40, 0xF65141E0);  // (240, 115 - off) - (325, 120)
    mem_w32(list_pos + 44, (((u32)(115 - mem_s8(slide_entry)) & 0x3FF) << 2) | 0x003C0000);
    mem_w32(list_pos + 52, 0x0026C1E0);  // (155, 120) - (240, 125 + off)
    mem_w32(list_pos + 48, (((u32)(mem_s8(slide_entry) + 125) & 0x3FF) << 2) | 0xF63C0000);
    mem_w32(list_pos + 60, 0x003C01E0);  // (240, 120) - (325, 125 + off)
    mem_w32(list_pos + 56, (((u32)(mem_s8(slide_entry) + 125) & 0x3FF) << 2) | 0xF6514000);
    mem_w32(list_pos + 64, (((u32)(mem_s8(slide_entry) * 3 + 250) & 0x3FF) << 14) | 0xF6000320);  // (230 - 3 off, 183) - (250 + 3 off, 200)
    mem_w32(list_pos + 68, (((u32)(230 - mem_s8(slide_entry) * 3) & 0x3FF) << 14) | 0x2DC);
    mem_w32(list_pos + 72, (((u32)(mem_s8(slide_entry) * 2 + 240) & 0x3FF) << 14) | 0xF60000E8);  // (240 - 2 off, 41) - (240 + 2 off, 58)
    mem_w32(list_pos + 76, (((u32)(240 - mem_s8(slide_entry) * 2) & 0x3FF) << 14) | 0xA4);
    mem_w32(list_pos + 80, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(list_pos + 84, 0);
    mem_w32(list_pos + 88, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(list_pos + 92, 0x0F0A7008);
    *dl = list_pos + 96;
    if (opening == 1) {
        u8 step = (u8)(mem_u8(0x801516A7) + 1);
        mem_w8(0x801516A7, step);
        if ((s8)step < 7)
            return done;
        mem_w8(0x801516A7, 6);
        done = 1;
    } else {
        u8 step = (u8)(mem_u8(0x801516A7) - 1);
        mem_w8(0x801516A7, step);
        if ((s8)step >= 0)
            return done;
        mem_w8(0x801516A7, 0);
        done = 1;
    }
    return done;
}

// N64 0x800E7D20: sets the pause menu up.
// - The screen node 0x80158750 (kind 5, attached to layer 0 and the draw list) gets view x ortho: guLookAtF
//   eye (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10; its entry is
//   hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
// - Allocates the three 4096-byte display lists (each starts G_ENDDL) and loads archive files 1300-1340 into
//   0x80158848.
// - Rows: all open, then 0x80158844 = a count from the u16 table 0x801516A8 by 0x800A3140; 0x80158842 = how
//   many of the first that many words at 0x800A24B0 are nonzero.
// - Row 1 closes with g_match_type 0x1000, row 2 with 0x2000, row 4 unless (g_match_type & 0x20100) is 0x100,
//   row 5 with 0x200.
// No Mercy: pause_menu_init (0x800DAAE4).
// - Files 1300-1340 (No Mercy 1221-1261).
// - The count table is u16 (No Mercy u8) and is not overridden by match type (No Mercy: 4 for 0x6000, 3 for
//   0x28000, 2 for 0x11000, + 1 for 0x80000).
// - Rows close on other g_match_type bits (1: 0x1000 for No Mercy's 0x400000, 2: 0x2000 for 0x800000,
//   4: (mt & 0x20100) != 0x100, 5: 0x200, where No Mercy closes 4 and 5 on pause_rows45_open).
// - No camera mode set-up at all (No Mercy reads 0x800A946B, camera_mode_set / camera_mode_get and forces the
//   camera row to 1).
void pause_menu_init() {
    node_init(0x80158750, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(0x80158750, 0);
    draw_list_add_unique(0x80158750);
    f32 ortho[16], view[16], view_ortho[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, view_ortho);  // the original writes the product straight into the node's matrix (node + 156)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x801587EC + 4u * i, view_ortho[i]);
    u32 draw_entry = mem_u32(A_PAUSE_NODE_DISP);  // node + 0x14: its draw-list entry; word +0 bit 0x80 hides it
    mem_w8(0x80158769, 1);          // node + 0x19
    mem_w32(draw_entry, mem_u32(draw_entry) | 0x80);
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x24, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x20, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 buffer = heap_alloc(4096);
        mem_w32(A_PAUSE_DLS + 4u * i, buffer);  // the three display-list buffers (No Mercy's A_PAUSE_DLS)
        mem_w32(buffer, 0xDF000000);  // G_ENDDL
        mem_w32(buffer + 4, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        u32 file_info[4], read_info[4];
        u16 file_id = (u16)(i + 1300);
        file_lookup(file_info, file_id);
        u32 buffer = heap_alloc(file_info[2]);
        mem_w32(A_PAUSE_FILES + 4u * i, buffer);  // the loaded menu files (No Mercy's A_PAUSE_FILES)
        file_read(read_info, file_id, buffer);
    }
    for (u32 i = 0; i < 6; i++)
        mem_w8(A_PAUSE_ROW_OFF + i, 0);  // s8[6] row closed (-1) flags (No Mercy's A_PAUSE_ROW_OFF)
    u16 slot_count = mem_u16(0x801516A8 + 2u * (u32)mem_s32(A_MATCH_KIND));  // count by 0x800A3140 (No Mercy's A_MATCH_KIND)
    mem_w16(0x80158842, 0);      // No Mercy's A_PAUSE_PRESENT
    mem_w16(0x80158844, slot_count);  // No Mercy's A_PAUSE_SLOTS
    s32 n = (s16)slot_count;
    if (n != 0) {
        for (u32 i = 0; i < (u32)n; i++)  // unsigned compare (sltu)
            if (mem_u32(A_SLOT_PAD_IN + 4u * i) != 0)  // No Mercy's A_SLOT_WORDS
                mem_w16(0x80158842, (u16)(mem_u16(0x80158842) + 1));
    }
    if (g_match_type & match_type::Championship)
        mem_w8(A_PAUSE_ROW1_OFF, 0xFF);  // row 1 closed
    if (g_match_type & match_type::NoExit)
        mem_w8(0x8015883E, 0xFF);  // row 2 closed
    if ((g_match_type & 0x20100) != match_type::Singles)
        mem_w8(0x80158840, 0xFF);  // row 4 closed
    if (g_match_type & match_type::Tag)
        mem_w8(0x80158841, 0xFF);  // row 5 closed
}

// N64 0x800E7FFC: frees the pause menu: clears the node's display list, then frees and clears the three display-list
// buffers and the 41 loaded files.
// No Mercy: pause_menu_free (0x800DAE9C). No difference found (addresses only).
void pause_menu_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);  // node + 16: the display list it draws
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_PAUSE_DLS + 4u * i));
        mem_w32(A_PAUSE_DLS + 4u * i, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        heap_free(mem_u32(A_PAUSE_FILES + 4u * i));
        mem_w32(A_PAUSE_FILES + 4u * i, 0);
    }
}

// N64 0x800E8078: runs the pause menu for a frame and returns what was chosen. `player` is the pausing pad + 1, or 0
// when nobody holds the menu (closing). Writes this frame's display list into buffer 0x801516B0 (cycling 0-2) and
// hands it to the node.
// - player != 0: the backdrop slides open (pause_menu_backdrop 1); until it is fully open the cursor stays at row 0
//   of the main menu. Then:
//   - Main menu (0x80158838 0): D-up (0x800) / D-down (0x400) move the cursor 0x8015883A round rows 0-5, skipping
//     closed rows (sound 1033). A (0x8000): row 0 returns 2 (resume), rows 1 / 2 open the confirm box on 2, row 3
//     toggles byte 0x800A4052, row 4 toggles halfword 0x8016C016, row 5 toggles byte 0x800A4054 (sound 1032).
//   - Confirm box: D-up / D-down swap 1 / 2 (sound 1033). A on 1 returns row + 2 (3 or 4) after match_abort_draw
//     and clearing 0x8009D5DC (5 without them for row 1 with g_match_type 0x1000) and restores the saved music
//     volume (0x801516B2); A on 2 goes back to the main menu (sound 1032 either way).
//   - Then the sprites (0x800E7374).
// - player == 0: the backdrop slides shut when 0x801516B1 is set (still opens otherwise).
// - Shown: on the first shown frame (node still hidden) saves music_master_volume_get in 0x801516B2, sets the music
//   volume to 0, stops the crowd sound and plays 1037; the node is unhidden; returns 1 if nothing else.
// - Fully shut: the first such frame restores the music volume from 0x801516B2; the node is hidden; returns the
//   result (0).
// No Mercy: pause_menu_update (0x800DAF18).
// - Sounds 1033 / 1032 / 1037 (No Mercy 1030 / 1029 / 1036).
// - Row 3 and 5 toggle 0x800A4052 / 0x800A4054; row 4 toggles 0x8016C016 without any camera_mode_set (No Mercy
//   toggles the camera row and sets the camera mode).
// - The row-1 exception tests g_match_type 0x1000 (No Mercy 0x400000); the cause word cleared is 0x8009D5DC.
// - Music: No Mercy calls music_volume_set(music_option_volume()) on confirm / close and, while shown,
//   sfx_stop_all for 4 frames (0x80144733 count), then sound 1036, then music_volume_set(0) every frame; here the
//   first shown frame (node hidden) saves the volume, calls music_master_volume_set(0), crowd_loop_stop(0) and sound 1037
//   once, and confirm / close restore with music_master_volume_set(saved).
// - No 3-frame rearm on close.
s16 pause_menu_update(s32 player) {
    s32 result = pause_result::Running;  // s1
    s32 shut = 0;    // s3
    u32 dl = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)mem_s8(0x801516B0));  // this frame's buffer
    s16 pausing_player = (s16)player;
    if (pausing_player != 0) {
        mem_w16(A_PAUSE_PLAYER, (u16)(player - 1));  // the pad that paused (No Mercy's A_PAUSE_PLAYER)
        if ((s16)pause_menu_backdrop(&dl, 1) == 0) {
            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);  // confirm box off (No Mercy's A_PAUSE_CONFIRM)
            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);  // cursor row (No Mercy's A_PAUSE_CURSOR)
        } else {
            s16 confirm = mem_s16(A_PAUSE_CONFIRM);
            u32 pressed = A_PAD_PRESSED + 12u * (u32)(pausing_player - 1);  // the pad's pressed buttons (pad record 0x8009B154 + 2)
            if (confirm == pause_confirm::Menu) {
                if (mem_u16(pressed) & btn::DUp) {
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) - 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor < 0)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Replay);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1033);  // sfx_play(1033), then audio_sfx_start(handle, 0)
                }
                if (mem_u16(pressed) & btn::DDown) {
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) + 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor >= 6)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1033);  // sfx_play(1033), then audio_sfx_start(handle, 0)
                }
                if (mem_u16(pressed) & btn::A) {
                    s16 row = mem_s16(A_PAUSE_CURSOR);
                    if (row == pause_row::Hud) {
                        mem_w8(A_OPT_HUD_OFF, mem_u8(A_OPT_HUD_OFF) ^ 1);  // ? an option byte (No Mercy's row 3 0x800A9469)
                    } else if (row < 4) {
                        if (row == pause_row::Resume)
                            result = pause_result::Resume;
                        else
                            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // rows 1, 2 (and a negative cursor)
                    } else if (row == pause_row::Captions) {
                        mem_w16(A_HUD_CAPTIONS_ON, mem_u16(A_HUD_CAPTIONS_ON) ^ 1);  // ? a halfword option; No Mercy's camera row
                    } else if (row == pause_row::Replay) {
                        mem_w8(A_OPT_REPLAY_OFF, mem_u8(A_OPT_REPLAY_OFF) ^ 1);  // ? an option byte (No Mercy's row 5 0x800A946A)
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // a cursor past 5
                    }
                    host_sfx(1032);  // sfx_play(1032), then audio_sfx_start(handle, 0)
                }
            } else {
                if (mem_u16(pressed) & (btn::DUp | btn::DDown)) {
                    mem_w16(A_PAUSE_CONFIRM, (u16)((((s32)confirm - 1) ^ 1) + 1));
                    host_sfx(1033);  // sfx_play(1033), then audio_sfx_start(handle, 0)
                }
                if (mem_u16(pressed) & btn::A) {
                    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
                        if (mem_s16(A_PAUSE_CURSOR) == pause_row::Restart && (g_match_type & match_type::Championship)) {
                            result = pause_result::Quit;
                        } else {
                            result = (s32)mem_u16(A_PAUSE_CURSOR) + 2;
                            match_abort_draw();
                            mem_w32(A_RESULT_CAUSE, 0);  // No Mercy's A_RESULT_CAUSE (0x800A10EC) at this site
                        }
                        music_master_volume_set(mem_s8(0x801516B2));  // the music volume back to the one saved on opening
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
                    }
                    host_sfx(1032);  // sfx_play(1032), then audio_sfx_start(handle, 0)
                }
            }
            pause_menu_sprites(&dl, 1);  // the menu's sprites (No Mercy's pause_menu_sprites)
        }
    } else if (mem_s8(0x801516B1) != 0) {  // closing slides the backdrop out (No Mercy's A_PAUSE_SLIDE_OUT)
        shut = pause_menu_backdrop(&dl, 0);
    } else {
        pause_menu_backdrop(&dl, 1);
    }
    // End the list and hand it to the node; the next frame writes the next buffer.
    u8 buffer_index = mem_u8(0x801516B0);
    mem_w32(dl, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 4, 0);
    u32 list_buffer = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)(s8)buffer_index);
    dl += 8;
    s32 next_index = (s8)(u8)(buffer_index + 1);
    mem_w8(0x801516B0, (u8)(buffer_index + 1));
    mem_w32(A_PAUSE_NODE_DL, list_buffer);  // node + 16: the display list it draws
    mem_w8(0x801516B0, (u8)(next_index - 3 * (next_index / 3)));
    if ((s16)shut != 0) {
        if (!(mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80))
            music_master_volume_set(mem_s8(0x801516B2));  // the music volume back to the one saved on opening
        u32 draw_entry = mem_u32(A_PAUSE_NODE_DISP);
        mem_w32(draw_entry, mem_u32(draw_entry) | 0x80);
        return (s16)result;
    }
    if (mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80) {
        // The first frame shown: save the music volume, silence the music, stop the crowd, play the pause sound.
        mem_w8(0x801516B2, (u8)music_master_volume_get());
        music_master_volume_set(0);
        crowd_loop_stop(0);
        host_sfx(1037);  // sfx_play(1037), then audio_sfx_start(handle, 0)
    }
    u32 draw_entry = mem_u32(A_PAUSE_NODE_DISP);
    mem_w32(draw_entry, mem_u32(draw_entry) & ~0x80u);
    if ((s16)result == pause_result::Running)
        result = pause_result::Shown;
    return (s16)result;
}

}  // namespace vpw2
