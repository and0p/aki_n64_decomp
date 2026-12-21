// wm_pause.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_pause.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E2000: appends the pause menu's translucent backdrop at *dl and steps its slide.
// No Mercy: pause_menu_backdrop (0x800DA310). No difference found (the slide table and step are at 0x8014C6F0 /
// 0x8014C6F7 here).
// - The step (s8 0x8014C6F7, 0-6) picks the opening `offset` from the s8 table 0x8014C6F0.
// - Draws translucent black (prim colour 0x00000080) G_FILLRECTs: a panel x 155-325 that opens from y 115-125 to
//   115 - offset .. 125 + offset (as four quarters), a bar y 183-200 6 x offset wide and a bar y 41-58 4 x offset
//   wide, both centred on x 240.
// - `opening` 1 steps the slide up, anything else down.
// - Returns 1 when it was already fully open (clamped at 6) or fully closed (clamped at 0).
s32 pause_menu_backdrop(u32 *dl, s16 opening) {
    s32 done = 0;
    u32 cmd = *dl;
    s32 step = mem_s8(0x8014C6F7);  // the slide step (No Mercy's A_PAUSE_SLIDE_STEP)
    mem_w32(cmd + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cmd + 4, 0x00000080);  // black, alpha 128
    mem_w32(cmd + 8, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 12, 0x00504240);
    mem_w32(cmd + 16, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cmd + 20, 0xFFFDF6FB);
    mem_w32(cmd + 24, 0xE3000A01);  // G_SETOTHERMODE_H cycle type: 1-cycle
    mem_w32(cmd + 28, 0);
    // G_FILLRECT: w0 = lrx << 14 | lry << 2 (10.2), w1 = ulx, uly. The offset is re-read from the table
    // (s8 0x8014C6F0, No Mercy's A_PAUSE_SLIDE) for every word, as the original does.
    mem_w32(cmd + 32, 0xF63C01E0);  // (155, 115 - offset) - (240, 120)
    mem_w32(cmd + 36, (((u32)(115 - mem_s8(0x8014C6F0 + (u32)step)) & 0x3FF) << 2) | 0x0026C000);
    mem_w32(cmd + 40, 0xF65141E0);  // (240, 115 - offset) - (325, 120)
    mem_w32(cmd + 44, (((u32)(115 - mem_s8(0x8014C6F0 + (u32)step)) & 0x3FF) << 2) | 0x003C0000);
    mem_w32(cmd + 52, 0x0026C1E0);  // (155, 120) - (240, 125 + offset)
    mem_w32(cmd + 48, (((u32)(mem_s8(0x8014C6F0 + (u32)step) + 125) & 0x3FF) << 2) | 0xF63C0000);
    mem_w32(cmd + 60, 0x003C01E0);  // (240, 120) - (325, 125 + offset)
    mem_w32(cmd + 56, (((u32)(mem_s8(0x8014C6F0 + (u32)step) + 125) & 0x3FF) << 2) | 0xF6514000);
    // (240 - 3 offset, 183) - (240 + 3 offset, 200)
    mem_w32(cmd + 64, (((u32)(mem_s8(0x8014C6F0 + (u32)step) * 3 + 240) & 0x3FF) << 14) | 0xF6000320);
    mem_w32(cmd + 68, (((u32)(240 - mem_s8(0x8014C6F0 + (u32)step) * 3) & 0x3FF) << 14) | 0x2DC);
    // (240 - 2 offset, 41) - (240 + 2 offset, 58)
    mem_w32(cmd + 72, (((u32)(mem_s8(0x8014C6F0 + (u32)step) * 2 + 240) & 0x3FF) << 14) | 0xF60000E8);
    mem_w32(cmd + 76, (((u32)(240 - mem_s8(0x8014C6F0 + (u32)step) * 2) & 0x3FF) << 14) | 0xA4);
    mem_w32(cmd + 80, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 84, 0);
    mem_w32(cmd + 88, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 92, 0x0F0A7008);
    *dl = cmd + 96;
    if (opening == 1) {
        u8 next = (u8)(mem_u8(0x8014C6F7) + 1);
        mem_w8(0x8014C6F7, next);
        if ((s8)next < 7)
            return done;
        mem_w8(0x8014C6F7, 6);
        done = 1;
    } else {
        u8 next = (u8)(mem_u8(0x8014C6F7) - 1);
        mem_w8(0x8014C6F7, next);
        if ((s8)next >= 0)
            return done;
        mem_w8(0x8014C6F7, 0);
        done = 1;
    }
    return done;
}

// N64 0x800E2CA8: sets the pause menu up at match load.
// No Mercy: pause_menu_init (0x800DAAE4). What differs:
// - The files are 1320-1360 (No Mercy 1221-1261).
// - The slot count is a u16 table entry (0x8014C6F8 by the s32 0x8009D990) with no match-type adjustment.
// - There is no camera set-up and no pause_rows45_open.
// - Row 1 closes with g_match_type 0x1000, row 4 is never closed (dead store), row 5 closes unless g_match_type
//   has 0x100.
// Steps:
// - The screen node 0x80153F20 (kind 5, with a display record, on the draw list) gets view x ortho: guLookAtF eye
//   (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times guOrthoF 0-480 x 0-240, near -1, far 10; node +0x19 = 1; its
//   display record is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
// - Allocates the three 4096-byte display lists (each starts G_ENDDL) and loads archive files 1320-1360 into
//   A_PAUSE_FILES.
// - Rows all open; the present count 0x80154012 = how many of the first (slot count) words at A_SLOT_PAD_IN are
//   nonzero.
void pause_menu_init() {
    node_init(0x80153F20, 5, 0.0f, 0.0f, 0.0f);  // the menu's screen node (No Mercy's A_PAUSE_NODE)
    node_attach_display(0x80153F20, 0);
    draw_list_add_unique(0x80153F20);
    f32 ortho[16], view[16], view_ortho[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, view_ortho);  // the original writes the product straight into node +156 (0x80153FBC)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80153FBC + 4u * i, view_ortho[i]);
    u32 display = mem_u32(A_PAUSE_NODE_DISP);
    mem_w8(0x80153F39, 1);  // node +0x19
    mem_w32(display, mem_u32(display) | 0x80);
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x24, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x20, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 list = heap_alloc(4096);
        mem_w32(A_PAUSE_DLS + 4u * i, list);
        mem_w32(list, 0xDF000000);  // G_ENDDL
        mem_w32(list + 4, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        u32 info[4], read_info[4];
        u16 file_id = (u16)(i + 1320);
        file_lookup(info, file_id);
        u32 file_buf = heap_alloc(info[2]);  // the file's unpacked size
        mem_w32(A_PAUSE_FILES + 4u * i, file_buf);
        file_read(read_info, file_id, file_buf);
    }
    for (u32 i = 0; i < 6; i++)
        mem_w8(A_PAUSE_ROW_OFF + i, 0);  // s8[6]: the rows' closed flags (No Mercy's A_PAUSE_ROW_OFF)
    // u16 table 0x8014C6F8 by the s32 at 0x8009D990 (No Mercy's A_PAUSE_SLOTS_BY_KIND by A_MATCH_KIND; u8 there).
    u16 slot_count = mem_u16(0x8014C6F8 + 2u * (u32)mem_s32(A_MATCH_KIND));
    mem_w16(0x80154012, 0);           // s16: the present count (No Mercy's A_PAUSE_PRESENT)
    mem_w16(0x80154014, slot_count);  // s16: the slot count (No Mercy's A_PAUSE_SLOTS)
    s32 n = (s16)slot_count;
    if (n != 0) {
        for (u32 i = 0; i < (u32)n; i++)  // unsigned compare (sltu)
            if (mem_s32(A_SLOT_PAD_IN + 4u * i) != 0)
                mem_w16(0x80154012, (u16)(mem_u16(0x80154012) + 1));
    }
    if (g_match_type & match_type::Championship)
        mem_w8(A_PAUSE_ROW1_OFF, 0xFF);  // row 1 closed
    // ? The asm computes g_match_type & 0x20100 and then branches on the constant 256 (li v1, 256; bne v1, zero), so
    // the store closing row 4 (0x80154010 = -1) is never reached. Kept out; the mask is dead in the original too.
    if ((g_match_type & match_type::Singles) != match_type::Singles)
        mem_w8(0x80154011, 0xFF);  // row 5 closed
}

// N64 0x800E2F68: frees the pause menu: clears the node's display list, then frees and clears the three
// display-list buffers and the 41 loaded files.
// No Mercy: pause_menu_free (0x800DAE9C). No difference found.
void pause_menu_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_PAUSE_DLS + 4u * i));  // heap_free
        mem_w32(A_PAUSE_DLS + 4u * i, 0);
    }
    for (u32 i = 0; i < 41; i++) {
        heap_free(mem_u32(A_PAUSE_FILES + 4u * i));
        mem_w32(A_PAUSE_FILES + 4u * i, 0);
    }
}

// N64 0x800E2FE4: runs the pause menu for a frame and returns what was chosen (0 shut, 1 shown, 2 resume, 3 / 4 row
// 1 / 2 confirmed, 5 row 1 confirmed with g_match_type 0x1000). `player` is the pausing pad + 1, or 0 when nobody
// holds the menu. Writes this frame's display list into buffer 0x8014C700 (cycling 0-2) and hands it to the node.
// No Mercy: pause_menu_update (0x800DAF18). What differs:
// - Row 4 toggles an option byte (0x8009E996) and the halfword 0x80166E66 instead of the camera row and
//   camera_mode_set.
// - Sounds 1033 move / 1032 confirm / 1040 pause (No Mercy 1030 / 1029 / 1036).
// - Confirming restores the music to a saved volume (s8 0x8014C702) instead of music_option_volume().
// - When shown there is no 4-frame wait: the first shown frame saves music_option_volume() into 0x8014C702,
//   sets the volume 0, calls crowd_loop_stop(0) and plays 1040 once, and later frames do nothing to the music.
// Each frame:
// - player != 0: the backdrop slides open (pause_menu_backdrop 1); until it is fully open the cursor stays at row 0
//   of the main menu. Then:
//   - Main menu: D-up (0x800) / D-down (0x400) move the cursor round rows 0-5, skipping closed rows; A (0x8000):
//     row 0 returns 2, rows 1 / 2 (and any cursor past 5) open the confirm box on 2, row 3 toggles A_OPT_HUD_OFF,
//     row 4 toggles 0x8009E996 and 0x80166E66, row 5 toggles A_OPT_REPLAY_OFF.
//   - Confirm box: D-up / D-down swap 1 / 2; A on 1 returns cursor + 2 after match_abort_draw and clearing
//     A_RESULT_CAUSE (5 without them for row 1 with g_match_type 0x1000) and restores the music volume; A on 2 goes
//     back to the main menu.
//   - Then the sprites (pause_menu_sprites, No Mercy's pause_menu_sprites).
// - player == 0: the backdrop slides shut when 0x8014C701 is set (still opens otherwise).
// - Fully shut: the first such frame (node not hidden yet) restores the music volume; the node is hidden; returns 0.
// - Otherwise the node is shown; returns 1 if nothing else.
s16 pause_menu_update(s32 player) {
    s32 result = 0;  // s1
    s32 shut = 0;    // s3
    u32 dl = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)mem_s8(0x8014C700));  // s8: this frame's buffer (No Mercy's A_PAUSE_DL_INDEX)
    s32 pad_plus_one = (s16)player;
    if (pad_plus_one != 0) {
        mem_w16(A_PAUSE_PLAYER, (u16)(player - 1));  // s16: the pausing pad (No Mercy's A_PAUSE_PLAYER)
        // u16 pressed buttons of the pad (records of 12 bytes from 0x80095184, +2; No Mercy's g_pads[].pressed)
        u32 pressed_at = A_PADS_PRESSED + 12u * (u32)(pad_plus_one - 1);
        if ((s16)pause_menu_backdrop(&dl, 1) == 0) {
            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
        } else {
            s16 confirm = mem_s16(A_PAUSE_CONFIRM);
            if (confirm == pause_confirm::Menu) {
                if (mem_u16(pressed_at) & btn::DUp) {  // D-up
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) - 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor < 0)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Replay);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1033);  // sfx_play(1033), then audio_sfx_start(handle, 0)
                }
                if (mem_u16(pressed_at) & btn::DDown) {  // D-down
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) + 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor >= 6)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1033);
                }
                if (mem_u16(pressed_at) & btn::A) {  // A
                    s16 row = mem_s16(A_PAUSE_CURSOR);
                    if (row == pause_row::Hud) {
                        mem_w8(A_OPT_HUD_OFF, mem_u8(A_OPT_HUD_OFF) ^ 1);
                    } else if (row < 4) {
                        if (row == pause_row::Resume)
                            result = pause_result::Resume;  // resume
                        else
                            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // rows 1, 2 (and a negative cursor): the box opens on 2
                    } else if (row == pause_row::Captions) {
                        u8 option = mem_u8(A_OPT_CAPTIONS_OFF);  // u8 option next to A_OPT_HUD_OFF (No Mercy's camera row?)
                        u16 captions_on = mem_u16(A_HUD_CAPTIONS_ON);  // u16, unnamed
                        mem_w8(A_OPT_CAPTIONS_OFF, option ^ 1);
                        mem_w16(A_HUD_CAPTIONS_ON, captions_on ^ 1);
                    } else if (row == pause_row::Replay) {
                        mem_w8(A_OPT_REPLAY_OFF, mem_u8(A_OPT_REPLAY_OFF) ^ 1);
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // a cursor past 5
                    }
                    host_sfx(1032);
                }
            } else {
                if (mem_u16(pressed_at) & (btn::DUp | btn::DDown)) {  // D-up or D-down
                    mem_w16(A_PAUSE_CONFIRM, (u16)((((s32)confirm - 1) ^ 1) + 1));
                    host_sfx(1033);
                }
                if (mem_u16(pressed_at) & btn::A) {  // A
                    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
                        if (mem_s16(A_PAUSE_CURSOR) == pause_row::Restart && (g_match_type & match_type::Championship)) {
                            result = pause_result::Quit;
                        } else {
                            result = (s32)mem_u16(A_PAUSE_CURSOR) + 2;
                            match_abort_draw();
                            mem_w32(A_RESULT_CAUSE, 0);
                        }
                        music_master_volume_set(mem_s8(0x8014C702));  // music volume set (No Mercy's music_volume_set): the saved volume
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
                    }
                    host_sfx(1032);
                }
            }
            pause_menu_sprites(&dl, 1);  // the menu sprites (No Mercy's pause_menu_sprites)
        }
    } else if (mem_s8(0x8014C701) != 0) {  // s8: closing slides the backdrop out (No Mercy's A_PAUSE_SLIDE_OUT)
        shut = pause_menu_backdrop(&dl, 0);
    } else {
        pause_menu_backdrop(&dl, 1);
    }
    // End the list and hand it to the node; the next frame writes the next buffer.
    u8 dl_index = mem_u8(0x8014C700);
    mem_w32(dl, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 4, 0);
    u32 list = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)(s8)dl_index);
    dl += 8;  // stored back to the stack cursor; not used again
    s32 next_index = (s8)(u8)(dl_index + 1);
    mem_w8(0x8014C700, (u8)(dl_index + 1));
    mem_w32(A_PAUSE_NODE_DL, list);
    mem_w8(0x8014C700, (u8)(next_index - 3 * (next_index / 3)));
    if ((s16)shut != 0) {
        if (!(mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80))
            music_master_volume_set(mem_s8(0x8014C702));  // restore the saved music volume
        u32 display = mem_u32(A_PAUSE_NODE_DISP);
        mem_w32(display, mem_u32(display) | 0x80);  // hide the node
        return (s16)result;
    }
    if (mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80) {
        // First shown frame: save the music volume option's volume, silence the music, stop the sounds, pause sound.
        mem_w8(0x8014C702, (u8)music_option_volume());  // s8: the saved music volume
        music_master_volume_set(0);
        crowd_loop_stop(0);  // No Mercy's sfx_stop_all?
        host_sfx(1040);
    }
    u32 display = mem_u32(A_PAUSE_NODE_DISP);
    mem_w32(display, mem_u32(display) & ~0x80u);  // show the node
    if ((s16)result == pause_result::Running)
        result = pause_result::Shown;
    return (s16)result;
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
}  // namespace wm2000
