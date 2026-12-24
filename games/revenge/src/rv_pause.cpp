// rv_pause.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_pause.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80098960: appends the pause menu's backdrop at *dl and steps its slide.
// No Mercy: pause_menu_backdrop (0x800DA310). The lower bar (y 183-200) runs x 230 - 3 offset .. 250 + 3 offset
// (No Mercy 240 +- 3 offset), and there is no G_SETOTHERMODE_H cycle-type command (0xE3000A01) after the combine,
// so the list is 88 bytes, not 96; otherwise the same list, at this game's addresses.
// - The step (0x800E2F4F, 0-6) picks the opening `offset` from the s8 table 0x800E2F48.
// - Draws translucent black (prim colour 0x00000080) G_FILLRECTs: a panel x 155-325 that opens from y 115-125 to
//   115 - offset .. 125 + offset (as four quarters), a bar y 183-200 from x 230 - 3 offset to 250 + 3 offset and a
//   bar y 41-58 from x 240 - 2 offset to 240 + 2 offset.
// - `opening` 1 steps the slide up, anything else down.
// - Returns 1 when it was already fully open (clamped at 6) or fully closed (clamped at 0).
s32 pause_menu_backdrop(u32 *dl, s16 opening) {
    s32 done = 0;
    u32 cmd = *dl;
    s32 slide_step = mem_s8(0x800E2F4F);  // slide step
    mem_w32(cmd + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cmd + 4, 0x00000080);  // black, alpha 128
    mem_w32(cmd + 8, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 12, 0x00504240);
    mem_w32(cmd + 16, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cmd + 20, 0xFFFDF6FB);
    // G_FILLRECT: w0 = lrx << 14 | lry << 2 (10.2), w1 = ulx, uly. The offset table (0x800E2F48, s8) is re-read for
    // each word, as the original does.
    mem_w32(cmd + 24, 0xF63C01E0);  // (155, 115 - offset) - (240, 120)
    mem_w32(cmd + 28, (((u32)(115 - mem_s8(0x800E2F48 + (u32)slide_step)) & 0x3FF) << 2) | 0x0026C000);
    mem_w32(cmd + 32, 0xF65141E0);  // (240, 115 - offset) - (325, 120)
    mem_w32(cmd + 36, (((u32)(115 - mem_s8(0x800E2F48 + (u32)slide_step)) & 0x3FF) << 2) | 0x003C0000);
    // (155, 120) - (240, 125 + offset)
    mem_w32(cmd + 44, 0x0026C1E0);
    mem_w32(cmd + 40, (((u32)(mem_s8(0x800E2F48 + (u32)slide_step) + 125) & 0x3FF) << 2) | 0xF63C0000);
    // (240, 120) - (325, 125 + offset)
    mem_w32(cmd + 52, 0x003C01E0);
    mem_w32(cmd + 48, (((u32)(mem_s8(0x800E2F48 + (u32)slide_step) + 125) & 0x3FF) << 2) | 0xF6514000);
    // (230 - 3 offset, 183) - (250 + 3 offset, 200)
    {
        s32 offset = mem_s8(0x800E2F48 + (u32)slide_step);
        mem_w32(cmd + 56, (((u32)(offset * 3 + 250) & 0x3FF) << 14) | 0xF6000320);
    }
    {
        s32 offset = mem_s8(0x800E2F48 + (u32)slide_step);
        mem_w32(cmd + 60, (((u32)(230 - offset * 3) & 0x3FF) << 14) | 0x2DC);
    }
    // (240 - 2 offset, 41) - (240 + 2 offset, 58)
    {
        s32 offset = mem_s8(0x800E2F48 + (u32)slide_step);
        mem_w32(cmd + 64, (((u32)(offset * 2 + 240) & 0x3FF) << 14) | 0xF60000E8);
    }
    {
        s32 offset = mem_s8(0x800E2F48 + (u32)slide_step);
        mem_w32(cmd + 68, (((u32)(240 - offset * 2) & 0x3FF) << 14) | 0xA4);
    }
    mem_w32(cmd + 72, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 76, 0);
    mem_w32(cmd + 80, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 84, 0x0F0A7008);
    *dl = cmd + 88;
    if (opening == 1) {
        u8 step = (u8)(mem_u8(0x800E2F4F) + 1);
        mem_w8(0x800E2F4F, step);
        if ((s8)step < 7)
            return done;
        mem_w8(0x800E2F4F, 6);
        done = 1;
    } else {
        u8 step = (u8)(mem_u8(0x800E2F4F) - 1);
        mem_w8(0x800E2F4F, step);
        if ((s8)step >= 0)
            return done;
        mem_w8(0x800E2F4F, 0);
        done = 1;
    }
    return done;
}

// N64 0x80098C64: appends menu sprite `image` (an archive file id, 714-748) with the palette file `palette` at its
// place from the per-id u16 tables 0x800E290C (x) and 0x800E2954 (y), both biased by -2 x 714.
// No Mercy: pause_menu_item (0x800DA630). No difference found (the tables are biased for ids 714-748 here,
// 1221-1261 there).
void pause_menu_item(u32 *dl, s16 image, s16 palette) {
    // 0x800EA790 = A_PAUSE_FILES - 4 x 714: the loaded files indexed by raw file id.
    f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)(s32)image);
    f32 x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)(s32)image);
    dl_sprite(dl, mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)(s32)image), mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)(s32)palette), x, y);
}

// N64 0x80098CE8: appends the cursor (file 725, palette file 714) 16 pixels left of item `at`'s place.
// No Mercy: pause_menu_cursor (0x800DA6B4). No difference found.
void pause_menu_cursor(u32 *dl, s16 at) {
    s32 x = (s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)(s32)at) - 16;
    f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)(s32)at);
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)x, y);
}

// N64 0x80099628: sets the pause menu up at match load.
// No Mercy: pause_menu_init (0x800DAAE4). What differs:
// - Loads 35 archive files (714-748, not 41 from 1221).
// - The slot count is only the u16 table 0x800E2F50 by match kind (no match-type overrides, no
//   guest-referee + 1); the count of pads counts nonzero words at A_SLOT_PAD_IN.
// - The rows close by other rules (row 1 with match type 0x1000 and a pad in play, row 4 unless 0x100,
//   row 5 with 0x200, from the upper half of g_match_type).
// - There is no camera setup.
// What it does:
// - The screen node 0x800EB1C0 (kind 5, with a display record, on the draw list) gets view x ortho: look-at eye
//   (0, 240, -1) at (0, 240, 0) up (0, -1, 0) times ortho 0-480 x 0-240, near -1, far 10; node +0x19 = 1; its
//   display entry is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
// - Allocates the three 4096-byte display lists (0x800EB29C, each starts G_ENDDL) and loads files 714-748 into
//   A_PAUSE_FILES.
// - Rows (0x800EB2AC, 6 bytes) all open; 0x800EB2B4 = the slot count from 0x800E2F50 by match kind (0x8007E8D0);
//   0x800EB2B2 = how many of the first that many words at A_SLOT_PAD_IN are nonzero.
// - Row 1 closes with type 0x1000 when that count is above 0; row 4 closes unless type 0x100; row 5 closes with 0x200.
void pause_menu_init() {
    const u32 node = 0x800EB1C0;  // the pause menu's screen node (No Mercy 0x80151F00)
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], view[16], view_ortho[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, view_ortho);  // the original's third argument is node + 156 (0x800EB25C) itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4u * i, view_ortho[i]);
    u32 entry = mem_u32(A_PAUSE_NODE_DISP);
    mem_w8(node + 0x19, 1);
    mem_w32(entry, mem_u32(entry) | 0x80);
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x24, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_PAUSE_NODE_DISP) + 0x20, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 buf = heap_alloc(4096);
        mem_w32(A_PAUSE_DLS + 4u * i, buf);  // display-list buffers (No Mercy A_PAUSE_DLS)
        mem_w32(buf, 0xDF000000);  // G_ENDDL
        mem_w32(buf + 4, 0);
    }
    for (u32 i = 0; i < 35; i++) {
        u32 info[4], read_info[4];
        u16 id = (u16)(i + 714);
        file_lookup(info, id);
        u32 buf = heap_alloc(info[2]);
        mem_w32(A_PAUSE_FILES + 4u * i, buf);
        file_read(read_info, id, buf);
    }
    for (u32 i = 0; i < 6; i++)
        mem_w8(A_PAUSE_ROW_OFF + i, 0);  // rows open (No Mercy A_PAUSE_ROW_OFF)
    // Slot count by match kind (0x8007E8D0, s32; No Mercy A_MATCH_KIND) from the u16 table 0x800E2F50.
    u16 slots = mem_u16(0x800E2F50 + 2u * (u32)mem_s32(A_MATCH_KIND));
    mem_w16(A_PAUSE_PRESENT, 0);      // pads in play (No Mercy A_PAUSE_PRESENT)
    mem_w16(0x800EB2B4, slots);  // slot count (No Mercy A_PAUSE_SLOTS)
    s32 n = (s16)slots;
    if (n != 0) {
        for (u32 i = 0; i < (u32)n; i++)  // unsigned compare (sltu)
            if (mem_s32(A_SLOT_PAD_IN + 4u * i) != 0)
                mem_w16(A_PAUSE_PRESENT, (u16)(mem_u16(A_PAUSE_PRESENT) + 1));
    }
    // lhu of the upper half of g_match_type (0x8007E280).
    if ((u16)(g_match_type >> 16) & (match_type::Championship >> 16)) {
        if (mem_s16(A_PAUSE_PRESENT) > 0)
            mem_w8(A_PAUSE_ROW_OFF + 1, 0xFF);
    }
    if (!((u16)(g_match_type >> 16) & (match_type::Singles >> 16)))  // not singles
        mem_w8(A_PAUSE_ROW_OFF + 4, 0xFF);
    if ((u16)(g_match_type >> 16) & (match_type::Tag >> 16))  // tag
        mem_w8(A_PAUSE_ROW_OFF + 5, 0xFF);
}

// N64 0x80099968: runs the pause menu for a frame and returns what was chosen. `player` is the pausing pad + 1, or 0
// when nobody holds the menu (closing). Writes this frame's display list into buffer 0x800E2F58 (cycling 0-2) and
// hands it to the node (+0x10, 0x800EB1D0).
// No Mercy: pause_menu_update (0x800DAF18). What differs:
// - Row 4 toggles the byte 0x8007EF2E and the u16 0x800F9AA2 (No Mercy: the camera row).
// - The confirm accept always returns row + 2 after match_abort_draw (no championship case) and sets the
//   music volume from the saved byte 0x800E2F5A.
// - The menu sounds are 1033 (move) / 1032 (select).
// - Shut frames restore the saved volume when the node was shown; the first shown frame saves
//   music_master_volume_get to 0x800E2F5A, sets half of it and plays sound 1040 (No Mercy: a 4-frame
//   sfx_stop_all wait, sound 1036, volume 0 each frame).
// What it does:
// - player != 0: 0x800EB2B6 = player - 1; the backdrop slides open; until it is fully open, confirm and cursor are 0.
//   Then, reading the pad's newly pressed buttons (u16 at 0x8006E17E + 12 (player - 1)):
//   - Main menu: D-up (0x800) / D-down (0x400) move the cursor round rows 0-5, skipping closed rows (sound 1033);
//     A (0x8000): row 0 returns 2, rows 1 / 2 (and a cursor past 5) open the confirm box on 2, row 3 toggles
//     0x8007EF2F, row 4 toggles 0x8007EF2E and 0x800F9AA2, row 5 toggles 0x8007EF33 (sound 1032).
//   - Confirm box: D-up / D-down swap 1 / 2 (sound 1033); A on 1 returns cursor + 2 after match_abort_draw, clears
//     A_RESULT_CAUSE and sets the music volume from 0x800E2F5A; A on 2 goes back to the main menu (sound 1032).
//   - Then the sprites (pause_menu_sprites, No Mercy pause_menu_sprites).
// - player == 0: the backdrop slides shut when 0x800E2F59 is set (still opens otherwise).
// - Fully shut: if the node was shown, the saved volume is restored; the node is hidden; returns the result (0).
// - Otherwise: the first frame shown saves and halves the music volume and plays 1040; the node is unhidden; returns
//   1 if nothing else.
s16 pause_menu_update(s32 player) {
    s32 result = pause_result::Running;  // s1
    s32 shut = 0;    // s3
    u32 dl = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)mem_s8(0x800E2F58));  // this frame's display-list buffer
    s16 pad_plus_one = (s16)player;
    if (pad_plus_one != 0) {
        mem_w16(A_PAUSE_PLAYER, (u16)(player - 1));  // pausing pad 0-3 (No Mercy A_PAUSE_PLAYER)
        if ((s16)pause_menu_backdrop(&dl, 1) == 0) {
            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
        } else {
            s16 confirm = mem_s16(A_PAUSE_CONFIRM);
            if (confirm == pause_confirm::Menu) {
                // The pad's buttons newly pressed (12-byte pad records from 0x8006E178, +6).
                if (mem_u16(A_PAD_PRESSED + 12u * (u32)(s32)(pad_plus_one - 1)) & btn::DUp) {  // D-up
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) - 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor < 0)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Replay);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    sfx_reverb_set(sfx_play(1033), 0);
                }
                if (mem_u16(A_PAD_PRESSED + 12u * (u32)(s32)((s16)player - 1)) & btn::DDown) {  // D-down
                    do {
                        u16 cursor = (u16)(mem_u16(A_PAUSE_CURSOR) + 1);
                        mem_w16(A_PAUSE_CURSOR, cursor);
                        if ((s16)cursor >= 6)
                            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (u32)(s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    sfx_reverb_set(sfx_play(1033), 0);
                }
                if (mem_u16(A_PAD_PRESSED + 12u * (u32)(s32)((s16)player - 1)) & btn::A) {  // A
                    s16 row = mem_s16(A_PAUSE_CURSOR);
                    if (row == pause_row::Hud) {
                        mem_w8(A_OPT_HUD_OFF, mem_u8(A_OPT_HUD_OFF) ^ 1);
                    } else if (row < 4) {
                        if (row == pause_row::Resume)
                            result = pause_result::Resume;  // resume
                        else
                            // rows 1, 2 (and a negative cursor): the box opens on 2
                            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);
                    } else if (row == pause_row::Captions) {
                        mem_w8(A_OPT_CAPTIONS_OFF, mem_u8(A_OPT_CAPTIONS_OFF) ^ 1);
                        mem_w16(A_HUD_CAPTIONS_ON, mem_u16(A_HUD_CAPTIONS_ON) ^ 1);  // the HUD count display flag
                    } else if (row == pause_row::Replay) {
                        mem_w8(A_OPT_REPLAY_OFF, mem_u8(A_OPT_REPLAY_OFF) ^ 1);
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // a cursor past 5
                    }
                    sfx_reverb_set(sfx_play(1032), 0);
                }
            } else {
                u32 pad = A_PAD_PRESSED + 12u * (u32)(s32)(pad_plus_one - 1);
                if (mem_u16(pad) & (btn::DUp | btn::DDown)) {  // D-up / D-down
                    mem_w16(A_PAUSE_CONFIRM, (u16)((((s32)confirm - 1) ^ 1) + 1));
                    sfx_reverb_set(sfx_play(1033), 0);
                }
                if (mem_u16(pad) & btn::A) {  // A
                    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
                        result = (s32)mem_u16(A_PAUSE_CURSOR) + 2;
                        match_abort_draw();
                        s8 volume = mem_s8(0x800E2F5A);  // music volume saved when the menu opened
                        mem_w32(A_RESULT_CAUSE, 0);
                        music_master_volume_set(volume);  // music volume set
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
                    }
                    sfx_reverb_set(sfx_play(1032), 0);
                }
            }
            pause_menu_sprites(&dl, 1);  // the menu sprites
        }
    } else if (mem_s8(0x800E2F59) != 0) {  // slide out (No Mercy A_PAUSE_SLIDE_OUT)
        shut = pause_menu_backdrop(&dl, 0);
    } else {
        pause_menu_backdrop(&dl, 1);
    }
    // End the list and hand it to the node; the next frame writes the next buffer.
    u8 dl_index = mem_u8(0x800E2F58);
    mem_w32(dl, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 4, 0);
    u32 buf = mem_u32(A_PAUSE_DLS + 4u * (u32)(s32)(s8)dl_index);
    dl += 8;
    s32 next_index = (s8)(u8)(dl_index + 1);
    mem_w8(0x800E2F58, (u8)(dl_index + 1));
    mem_w32(A_PAUSE_NODE_DL, buf);  // node +0x10: the list it draws
    mem_w8(0x800E2F58, (u8)(next_index - 3 * (next_index / 3)));
    if ((s16)shut != 0) {
        if (!(mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80))
            music_master_volume_set(mem_s8(0x800E2F5A));  // restore the saved music volume
        u32 entry = mem_u32(A_PAUSE_NODE_DISP);
        mem_w32(entry, mem_u32(entry) | 0x80);
        return (s16)result;
    }
    if (mem_u32(mem_u32(A_PAUSE_NODE_DISP)) & 0x80) {
        // First frame shown: save the music volume, play at half of it, pause sound.
        s32 volume = music_master_volume_get();
        mem_w8(0x800E2F5A, (u8)volume);
        music_master_volume_set((s8)((s8)volume / 2));
        sfx_reverb_set(sfx_play(1040), 0);
    }
    u32 entry = mem_u32(A_PAUSE_NODE_DISP);
    mem_w32(entry, mem_u32(entry) & ~0x80u);
    if ((s16)result == pause_result::Running)
        result = pause_result::Shown;
    return (s16)result;
}

// N64 0x80098D54: appends the pause menu's sprites at *dl (mode 1 only; any other mode appends nothing). Each
// sprite is dl_sprite with a file of A_PAUSE_FILES and its palette file, at the place from the u16 tables
// 0x800E2EAC (x) and 0x800E2EF4 (y), entry j.
// - List start: render mode 0x0F0A7008, combine 0xFCFFFFFF / 0xFFFCF279, G_TF_POINT, G_TP_NONE.
// - Main menu (A_PAUSE_CONFIRM 0):
//   - file 12 at entry 6; file 14 at 8 (palette file 1 with match type 0x1000 and a pad in play,
//     0x800EB2B2 > 0); file 13 at 7;
//   - HUD row: file 18 at 12 (HUD on) or 17 at 11;
//   - row 4: with type 0x100, file 16 at 10 (0x800F9AA2 on) or 15 at 9, else 15 at 9 with palette file 1;
//   - row 5: unless type 0x200, file 20 at 14 (replays on) or 19 at 13, else 19 at 13 with palette file 1;
//   - the cursor row's item (u16 table 0x800E2F30 by cursor, as pause_menu_item) and the cursor (file 11, 16 left
//     of the item from 0x800E2F3C).
// - Confirm box: files 27 at 21 and 28 at 22; file 25 at 19 (cursor 1) or 26 at 20; the cursor (file 11) 16 left
//   of entry 21 (confirm 1) or 22; file 23 at 17.
// - Then files 32 / 34 / 30 with palettes 31 / 33 / 29 at entries 26 / 28 / 24; files 21 at 15 and 22 at 16;
//   file 6 at entry 0 with palette file 716 + player (0x800EB2B6); the player's number (file 721 + player) at its
//   place in 0x800E290C / 0x800E2954 with the same palette.
// - List end: G_TP_PERSP, G_TF_BILERP.
// Returns 1 either way (the caller ignores it).
// No Mercy: pause_menu_sprites (0x800DA720).
s32 pause_menu_sprites(u32 *dl, s16 mode) {
    if (mode != 1)
        return 1;
    u32 cmd = *dl;
    mem_w32(cmd + 0, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 4, 0x0F0A7008);
    mem_w32(cmd + 8, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(cmd + 12, 0xFFFCF279);
    mem_w32(cmd + 16, 0xE3001201);  // G_SETOTHERMODE_H G_TF_POINT
    mem_w32(cmd + 20, 0);
    mem_w32(cmd + 24, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_NONE
    mem_w32(cmd + 28, 0);
    *dl = cmd + 32;
    // The item places: u16 x at 0x800E2EAC + 2 j, u16 y at 0x800E2EF4 + 2 j.
    u16 type_hi = (u16)(g_match_type >> 16);  // lhu of g_match_type's upper half (re-read each time; it cannot change)
    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Menu) {
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x30), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EB8),
                  (f32)(s32)mem_u16(0x800E2F00));
        if ((type_hi & (match_type::Championship >> 16)) && mem_s16(A_PAUSE_PRESENT) > 0)  // pads in play
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x38), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EBC),
                      (f32)(s32)mem_u16(0x800E2F04));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x38), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBC),
                      (f32)(s32)mem_u16(0x800E2F04));
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x34), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBA),
                  (f32)(s32)mem_u16(0x800E2F02));
        if (mem_u8(A_OPT_HUD_OFF) == 0)
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x48), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC4),
                      (f32)(s32)mem_u16(0x800E2F0C));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x44), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC2),
                      (f32)(s32)mem_u16(0x800E2F0A));
        if (type_hi & (match_type::Singles >> 16)) {
            if (mem_s16(A_HUD_CAPTIONS_ON) != 0)  // the count display option
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x40), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC0),
                          (f32)(s32)mem_u16(0x800E2F08));
            else
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x3C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBE),
                          (f32)(s32)mem_u16(0x800E2F06));
        } else {
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x3C), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EBE),
                      (f32)(s32)mem_u16(0x800E2F06));
        }
        if (!(type_hi & (match_type::Tag >> 16))) {
            if (mem_u8(A_OPT_REPLAY_OFF) == 0)
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x50), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC8),
                          (f32)(s32)mem_u16(0x800E2F10));
            else
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x4C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC6),
                          (f32)(s32)mem_u16(0x800E2F0E));
        } else {
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x4C), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EC6),
                      (f32)(s32)mem_u16(0x800E2F0E));
        }
        // The cursor row's item: s16 file id per row (0x800E2F30); places by file id (0x800E290C x / 0x800E2954 y)
        // and files by id (0x800EA790 = A_PAUSE_FILES - 4 x 714), as pause_menu_item.
        s32 item = mem_s16(0x800E2F30 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR));
        f32 item_y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)item);
        f32 item_x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)item);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)item), mem_u32(A_PAUSE_FILES), item_x, item_y);
        // The cursor: 16 left of the place of the row's id in 0x800E2F3C.
        s32 cursor_item = mem_s16(0x800E2F3C + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR));
        s32 cursor_x = (s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)cursor_item) - 16;
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                  (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)cursor_item));
    } else {
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x6C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED6),
                  (f32)(s32)mem_u16(0x800E2F1E));
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x70), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED8),
                  (f32)(s32)mem_u16(0x800E2F20));
        if (mem_s16(A_PAUSE_CURSOR) == mode)  // mode is 1 here (the asm compares with the argument's register)
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x64), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED2),
                      (f32)(s32)mem_u16(0x800E2F1A));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x68), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED4),
                      (f32)(s32)mem_u16(0x800E2F1C));
        if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
            s32 cursor_x = (s32)mem_u16(0x800E2ED6) - 16;
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                      (f32)(s32)mem_u16(0x800E2F1E));
        } else {
            s32 cursor_x = (s32)mem_u16(0x800E2ED8) - 16;
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                      (f32)(s32)mem_u16(0x800E2F20));
        }
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x5C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECE),
                  (f32)(s32)mem_u16(0x800E2F16));
    }
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x80), mem_u32(A_PAUSE_FILES + 0x7C), (f32)(s32)mem_u16(0x800E2EE0),
              (f32)(s32)mem_u16(0x800E2F28));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x88), mem_u32(A_PAUSE_FILES + 0x84), (f32)(s32)mem_u16(0x800E2EE4),
              (f32)(s32)mem_u16(0x800E2F2C));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x78), mem_u32(A_PAUSE_FILES + 0x74), (f32)(s32)mem_u16(0x800E2EDC),
              (f32)(s32)mem_u16(0x800E2F24));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x54), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECA),
              (f32)(s32)mem_u16(0x800E2F12));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x58), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECC),
              (f32)(s32)mem_u16(0x800E2F14));
    // The pausing player (0x800EB2B6, 0-3): palette file 716 + player.
    {
        u16 player = mem_u16(A_PAUSE_PLAYER);
        s32 palette = (s16)(player + 716);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x18), mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)palette),
                  (f32)(s32)mem_u16(0x800E2EAC), (f32)(s32)mem_u16(0x800E2EF4));
    }
    {
        u16 player = mem_u16(A_PAUSE_PLAYER);
        s32 number_id = (s16)(player + 721);  // the player's number sprite
        s32 palette = (s16)(player + 716);
        f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)number_id);
        f32 x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)number_id);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)number_id), mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)palette), x, y);
    }
    cmd = *dl;
    mem_w32(cmd + 0, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_PERSP
    mem_w32(cmd + 4, 0x00080000);
    mem_w32(cmd + 8, 0xE3001201);  // G_SETOTHERMODE_H G_TF_BILERP
    mem_w32(cmd + 12, 0x00002000);
    *dl = cmd + 16;
    return 1;
}
}  // namespace revenge
