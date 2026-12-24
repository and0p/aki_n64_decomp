// wt_pause.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_pause.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009A900: sets the pause menu up at match load.
// - The screen node 0x800F01C0 (kind 5, with a display record, on the draw list) gets mtx_mul of a look-at
//   (eye (0, 240, -1), at (0, 240, 0), up (0, -1, 0)) and an ortho 0-480 x 0-240, near -1, far 10, into +156;
//   node +0x19 = 1; its display record is hidden (bit 0x80) with +0x24 -5000 and +0x20 100.
// - Three 4096-byte display lists (pointers at 0x800F02A0), each starting F3D G_ENDDL.
// - 13 text items (12 bytes, hud_text_dl's layout) at 0x800F02B0: palette -1 (hidden), centred (align 1), x 240,
//   y from the u16 table 0x800E66E4 (+10 for the first 8), image text_create(table 0x800E66B0, 8).
// - Five row bytes 0x800F03A0 = 0 and five s16 0x800F03A8 = -1.
// - 2 text items at 0x800F0350: hidden, align 0, y 184, images from 0x800E6700; both get x = 240 - half the
//   width of the second item's image.
// - Five s16 at 0x800F03B8 from the u8 table 0x800E6708.
// - 4 text items at 0x800F0368: hidden, centred, x 240, y 42, images from 0x800E6714.
// - s16 0x800F03C4 counts the filled roster slots, s16 0x800F03C2 those of them with a pad.
// - Row 1 (byte 0x800F03A1) closes (-1) with match type 0x1000 when a pad is in play; row 4 (0x800F03A4) always
//   closes; s16 0x800F0398 = 0.
// Revenge: pause_menu_init (0x80099628). The node, matrices and three lists are the same (F3D G_ENDDL here).
// Instead of loading 35 archive files, World Tour builds its menu from text items (text_create, 19 of them) with
// their positions; the slot count is the four roster slots filled (g_roster_slots > 0), the pad count those of
// them with a pad (Revenge counts by a match-kind table); row 1 closes on match type 0x1000 with a pad in play
// as in Revenge, row 4 closes always, and there is no row 5 rule.
void pause_menu_init() {
    const u32 node = 0x800F01C0;  // the pause menu's screen node
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], view[16], product[16];
    mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_lookat(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, product);  // the original's third argument is node + 156 (0x800F025C) itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    mem_w8(node + 25, 1);  // node +0x19
    u32 display = mem_u32(node + 20);
    mem_w32(display, mem_u32(display) | node_display::Hidden);  // hidden
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // f32 at 0x800E6C20
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 list = heap_alloc(4096);
        mem_w32(A_PAUSE_DLS + 4 * i, list);  // the pause menu's display lists
        mem_w32(list + 4, 0);
        mem_w32(list, 0xB8000000);  // G_ENDDL (F3D)
    }
    // 13 menu text items at 0x800F02B0: texts from the u32 table 0x800E66B0, y from the u16 table 0x800E66E4.
    for (u32 i = 0; i < 13; i++) {
        u32 item = A_PAUSE_TEXTS + 12 * i;
        mem_w16(item + 2, 1);    // centred
        mem_w16(item + 4, 240);  // x
        if (0x800E66B0 + 4 * i < 0x800E66D0)  // the first 8 items sit 10 lower
            mem_w16(item + 6, (u16)(mem_u16(0x800E66E4 + 2 * i) + 10));
        else
            mem_w16(item + 6, mem_u16(0x800E66E4 + 2 * i));
        mem_w16(item, (u16)text_palette::Hidden);  // palette -1: not drawn
        mem_w32(item + 8, text_create(mem_u32(0x800E66B0 + 4 * i), 8));
    }
    for (u32 i = 0; i < 5; i++) {
        mem_w16(A_PAUSE_ROW_TEXT + 2 * i, 0xFFFF);
        mem_w8(A_PAUSE_ROW_OFF + i, 0);  // rows open
    }
    // 2 text items at 0x800F0350: texts from the u32 table 0x800E6700.
    for (u32 i = 0; i < 2; i++) {
        u32 item = A_PAUSE_BUTTON_HELP + 12 * i;
        mem_w16(item + 2, 0);    // left aligned
        mem_w16(item + 6, 184);  // y
        mem_w16(item, (u16)text_palette::Hidden);
        mem_w32(item + 8, text_create(mem_u32(0x800E6700 + 4 * i), 8));
    }
    for (u32 i = 0; i < 2; i++) {
        // ? both items take x from the second item's image (0x800F0364), as the original does
        s16 width = mem_s16(mem_u32(A_PAUSE_BUTTON_HELP + 20) + 16);
        mem_w16(A_PAUSE_BUTTON_HELP + 12 * i + 4, (u16)(240 - width / 2));
    }
    for (u32 i = 0; i < 5; i++)
        mem_w16(A_PAUSE_ROW_HINT + 2 * i, mem_u8(0x800E6708 + i));  // u8 table 0x800E6708
    // 4 text items at 0x800F0368: texts from the u32 table 0x800E6714.
    for (u32 i = 0; i < 4; i++) {
        u32 item = A_PAUSE_PLAYER_TEXTS + 12 * i;
        mem_w16(item + 2, 1);    // centred
        mem_w16(item + 4, 240);  // x
        mem_w16(item + 6, 42);   // y
        mem_w16(item, (u16)text_palette::Hidden);
        mem_w32(item + 8, text_create(mem_u32(0x800E6714 + 4 * i), 8));
    }
    mem_w16(0x800F03C2, 0);  // s16: filled slots with a pad
    mem_w16(0x800F03C4, 0);  // s16: filled slots
    for (u32 i = 0; i < 4; i++) {  // unrolled in the original
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) > 0) {
            mem_w16(0x800F03C4, (u16)(mem_s16(0x800F03C4) + 1));
            if (mem_s32(A_SLOT_PAD + 4 * i) != 0)
                mem_w16(0x800F03C2, (u16)(mem_s16(0x800F03C2) + 1));
        }
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Championship) {  // match type bit 0x1000
        if (mem_s16(0x800F03C2) > 0)
            mem_w8(0x800F03A1, 0xFF);  // row 1 closed
    }
    mem_w8(0x800F03A4, 0xFF);  // row 4 closed
    mem_w16(A_PAUSE_WORD_398, 0);
}

// N64 0x8009AE40: runs the pause menu for a frame and returns what was chosen.
// - `player` is the pausing pad + 1, or 0 when nobody holds the menu.
// - Writes this frame's display list into buffer 0x800E6730 (cycling 0-2) and hands it to the menu's node
//   (0x800F01C0, +0x10).
// Revenge: pause_menu_update (0x80099968). What differs:
// - No pausing-player global is written; the index byte 0x800E6730 is stored back unchanged on entry.
// - While the backdrop is still opening (pause_menu_backdrop returns 0) the confirm and cursor are cleared, the four
//   12-byte text records' first s16 at 0x800F0368 / 0374 / 0380 / 038C are set to -1 and the one of `player`
//   (0x800F035C + 12 * player) to 0, and the menu is not built that frame.
// - Five rows (0-4), not six; the selecting button is looked up per row (u16 table 0x800E6710 indexed by the s16
//   at 0x800F03B8 + 2 * row), but both its entries are A. Row 0 returns 2, row 3 toggles the byte 0x80061FEE,
//   row 4 the s16 0x800EFE82, rows 1 / 2 open the confirm box on 2.
// - Confirm accept: cursor + 2, match_abort_draw, g_match_result = 0, music volume from the saved byte 0x800E6738.
// - Sounds 1040 (move) / 1026 (select) / 1041 (first frame shown), by sfx_play alone.
// - Closed (player 0): the backdrop slides shut only when the byte 0x800E6734 is set; pause_menu_sprites's result is
//   stored to 0x800E6734.
// - The list ends with 0xB8000000 (F3D G_ENDDL), not 0xDF000000.
s16 pause_menu_update(s32 player) {
    s16 result = pause_result::Running;  // sp+56
    s16 shut = 0;    // sp+58
    s8 list_index = mem_s8(0x800E6730);           // this frame's display-list buffer (Revenge 0x800E2F58)
    u32 entry = A_PAUSE_DLS + 4 * (s32)list_index;  // the buffer pointers (Revenge A_PAUSE_DLS)
    u32 dl = mem_u32(entry);
    if ((s16)player != 0) {
        mem_w8(0x800E6730, (u8)list_index);  // stored back unchanged
        s32 opened = pause_menu_backdrop(&dl, 1);
        list_index = mem_s8(0x800E6730);
        s16 pad = (s16)player;
        if (opened == 0) {
            // Still opening: cursor and confirm cleared, the text records reset. (entry is not recomputed.)
            mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);  // confirm box (Revenge A_PAUSE_CONFIRM)
            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);  // cursor row (Revenge A_PAUSE_CURSOR)
            mem_w16(A_PAUSE_PLAYER_TEXTS, (u16)text_palette::Hidden);
            mem_w16(0x800F0374, (u16)text_palette::Hidden);
            mem_w16(0x800F0380, (u16)text_palette::Hidden);
            mem_w16(0x800F038C, (u16)text_palette::Hidden);
            mem_w16(0x800F035C + 12 * (s32)pad, text_palette::Normal);  // the pausing player's record
        } else {
            s16 confirm = mem_s16(A_PAUSE_CONFIRM);
            // The pad's newly pressed buttons (g_pads[pad - 1].pressed).
            u32 pressed_at = A_PADS + 12 * (s32)pad - 6;
            if (confirm == pause_confirm::Menu) {
                if (mem_u16(pressed_at) & btn::DUp) {
                    do {
                        mem_w16(A_PAUSE_CURSOR, (u16)(mem_s16(A_PAUSE_CURSOR) - 1));
                        if (mem_s16(A_PAUSE_CURSOR) < 0)
                            mem_w16(A_PAUSE_CURSOR, 4);
                        // again while the row is closed (Revenge A_PAUSE_ROW_OFF)
                    } while (mem_s8(A_PAUSE_ROW_OFF + (s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1040);
                }
                if (mem_u16(pressed_at) & btn::DDown) {
                    do {
                        mem_w16(A_PAUSE_CURSOR, (u16)(mem_s16(A_PAUSE_CURSOR) + 1));
                        if (!(mem_s16(A_PAUSE_CURSOR) < 5))
                            mem_w16(A_PAUSE_CURSOR, pause_row::Resume);
                    } while (mem_s8(A_PAUSE_ROW_OFF + (s32)mem_s16(A_PAUSE_CURSOR)) < 0);
                    host_sfx(1040);
                }
                s16 row = mem_s16(A_PAUSE_CURSOR);
                // The row's select button: u16 table 0x800E6710 (two entries, both 0x8000 = A) by the s16 at
                // 0x800F03B8[row].
                u16 select_button = mem_u16(0x800E6710 + 2 * (s32)mem_s16(A_PAUSE_ROW_HINT + 2 * (s32)row));
                if (mem_u16(pressed_at) & select_button) {
                    if (row == pause_row::Resume) {
                        result = pause_result::Resume;  // resume
                    } else if (row == pause_row::Hud) {
                        mem_w8(A_OPT_HUD_OFF, mem_u8(A_OPT_HUD_OFF) ^ 1);  // ? an option byte
                    } else if (row == 4) {
                        mem_w16(0x800EFE82, (u16)(mem_s16(0x800EFE82) ^ 1));  // ? an option flag
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Cancel);  // rows 1 / 2: the confirm box opens on 2
                    }
                    host_sfx(1026);
                }
            } else {
                if (mem_u16(pressed_at) & (btn::DUp | btn::DDown)) {
                    // Swap 1 / 2.
                    mem_w16(A_PAUSE_CONFIRM, (u16)(confirm - 1));
                    mem_w16(A_PAUSE_CONFIRM, (u16)(mem_s16(A_PAUSE_CONFIRM) ^ 1));
                    mem_w16(A_PAUSE_CONFIRM, (u16)(mem_s16(A_PAUSE_CONFIRM) + 1));
                    host_sfx(1040);
                }
                if (mem_u16(pressed_at) & btn::A) {
                    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
                        result = (s16)(mem_s16(A_PAUSE_CURSOR) + 2);
                        match_abort_draw();
                        mem_w32(A_MATCH_RESULT, 0);
                        music_volume_set(mem_s8(A_PAUSE_SAVED_VOLUME));  // music volume set from the saved byte
                    } else {
                        mem_w16(A_PAUSE_CONFIRM, pause_confirm::Menu);
                    }
                    host_sfx(1026);
                }
            }
            pause_menu_sprites(&dl, 1);
            list_index = mem_s8(0x800E6730);
            entry = A_PAUSE_DLS + 4 * (s32)list_index;
        }
    } else {
        if (mem_s8(0x800E6734) != 0)  // slide shut (Revenge 0x800E2F59)
            shut = (s16)pause_menu_backdrop(&dl, 0);
        else
            pause_menu_backdrop(&dl, 1);
        s32 built = pause_menu_sprites(&dl, 0);
        list_index = mem_s8(0x800E6730);
        entry = A_PAUSE_DLS + 4 * (s32)list_index;
        mem_w8(0x800E6734, (u8)built);
    }
    // End the list and hand it to the node; the next frame writes the next buffer.
    s32 next_index = (s8)(list_index + 1);
    u32 end_command = dl;
    dl += 8;
    mem_w32(end_command + 4, 0);
    mem_w32(end_command, 0xB8000000);                 // G_ENDDL (F3D)
    mem_w32(A_PAUSE_NODE_DL, mem_u32(entry));      // node +0x10: the list it draws
    mem_w8(0x800E6730, (u8)(next_index % 3));
    if (shut != 0) {
        u32 display = mem_u32(0x800F01D4);  // node +0x14: its display record
        if (!(mem_u32(display) & node_display::Hidden)) {
            music_volume_set(mem_s8(A_PAUSE_SAVED_VOLUME));  // restore the saved music volume
            display = mem_u32(0x800F01D4);
        }
        mem_w32(display, mem_u32(display) | node_display::Hidden);  // hidden
        return result;
    }
    u32 display = mem_u32(0x800F01D4);
    if (mem_u32(display) & node_display::Hidden) {
        // First frame shown: save the music volume, play at half of it, pause sound.
        s32 volume = music_volume_get();
        mem_w8(A_PAUSE_SAVED_VOLUME, (u8)volume);
        music_volume_set((s8)(volume / 2));
        host_sfx(1041);
        display = mem_u32(0x800F01D4);
    }
    mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);  // shown
    if (result == pause_result::Running)
        result = pause_result::Shown;
    return result;
}

// N64 0x8009A3D0: writes the pause menu's backdrop into the display list at *dl, then steps the backdrop.
// - The backdrop: a translucent primitive colour and three filled rectangles whose size follows the open step,
//   s8 0x800E672C, through the s8 table 0x800E6724.
// - `opening` 1: opens it a step (capped at 6, returns 1 once fully open).
// - Otherwise: closes a step (floored at 0, returns 1 once shut).
// - Returns 0 while moving.
// Revenge: pause_menu_backdrop (0x80098960).
s32 pause_menu_backdrop(u32 *dl, s16 opening) {
    u32 cur = *dl;
    s8 step = mem_s8(0x800E672C);  // backdrop open step
    u32 size_at = 0x800E6724 + (s32)step;  // s8 table of rectangle sizes by step (index not checked)
    mem_w32(cur + 4, 0x00008080);  // G_SETPRIMCOLOR 0, 0, 0x80, 0x80
    mem_w32(cur + 0, 0xFA000000);
    mem_w32(cur + 8, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode
    mem_w32(cur + 12, 0x00504240);
    mem_w32(cur + 16, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(cur + 20, 0xFFFDF6FB);
    // G_FILLRECT: the band, height by the table value.
    mem_w32(cur + 24, 0xF6550000u | ((u32)(mem_s8(size_at) + 120) & 0x3FF) << 2);
    mem_w32(cur + 28, 0x00230000u | ((u32)(120 - mem_s8(size_at)) & 0x3FF) << 2);
    // G_FILLRECT: x 240 -/+ 3 x the table value.
    mem_w32(cur + 32, 0xF6000000u | ((u32)(mem_s8(size_at) * 3 + 240) & 0x3FF) << 14 | 0x320);
    mem_w32(cur + 36, ((u32)(240 - mem_s8(size_at) * 3) & 0x3FF) << 14 | 0x2D8);
    // G_FILLRECT: x 240 -/+ 2 x the table value.
    mem_w32(cur + 40, 0xF6000000u | ((u32)(mem_s8(size_at) * 2 + 240) & 0x3FF) << 14 | 0xE8);
    mem_w32(cur + 44, ((u32)(240 - mem_s8(size_at) * 2) & 0x3FF) << 14 | 0xA0);
    mem_w32(cur + 48, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 52, 0);
    *dl = cur + 56;
    if (opening == 1) {
        step = (s8)(step + 1);
        mem_w8(0x800E672C, (u8)step);
        if (step < 7)
            return 0;
        mem_w8(0x800E672C, 6);
        return 1;
    }
    step = (s8)(step - 1);
    mem_w8(0x800E672C, (u8)step);
    if (step >= 0)
        return 0;
    mem_w8(0x800E672C, 0);
    return 1;
}

// N64 0x8009A590: sets which pause-menu texts are shown and, for `mode` 1, writes them into the display list at *dl.
// Always returns 1.
// - Hides all 13 item texts (12-byte records at 0x800F02B0, first s16 = -1) and the 2 at 0x800F0350.
// - Confirm box closed (s16 0x800F039A == 0): the row -> text list (s16 0x800F03A8) is 0, 1, 2 and 4 (byte
//   0x80061FEE clear) or 5; each of rows 0-4 with a text shows it with palette 0 (row open, s8 0x800F03A0[row] >= 0)
//   or 5 (closed) - row 4's text (s16 0x800F03B0) is not set here; the cursor row's text (s16 0x800F039C) gets
//   palette 1, and the text 0x800F0350 + 12 x (s16 0x800F03B8[cursor]) is shown.
// - Confirm box open: text 8 (cursor row 1) or 9 is shown; texts 11 / 12 get palettes 1 / 0 (confirm 1) or 0 / 1;
//   the text 0x800F0350 + 12 x (s16 0x800F03B8[0]) is shown.
// - mode 1: hud_text_dl for the 13 item texts, the 2 at 0x800F0350 and the 4 at 0x800F0368.
// Revenge: pause_menu_sprites (0x80098D54). Medium confidence.
s32 pause_menu_sprites(u32 *dl, s16 mode) {
    for (u32 item = A_PAUSE_TEXTS; item < A_PAUSE_TEXTS_END; item += 12)
        mem_w16(item, (u16)text_palette::Hidden);
    for (u32 item = A_PAUSE_BUTTON_HELP; item < A_PAUSE_PLAYER_TEXTS; item += 12)
        mem_w16(item, (u16)text_palette::Hidden);
    s16 confirm = mem_s16(A_PAUSE_CONFIRM);  // confirm box
    if (confirm == pause_confirm::Menu) {
        mem_w16(A_PAUSE_ROW_TEXT, 0);  // row -> item text
        mem_w16(0x800F03AA, 1);
        mem_w16(0x800F03AC, 2);
        if (mem_u8(A_OPT_HUD_OFF) == 0)  // ? an option byte (toggled by pause row 3)
            mem_w16(0x800F03AE, 4);
        else
            mem_w16(0x800F03AE, 5);
        // five rows (unrolled in the asm); row 4's text 0x800F03B0 is not written here
        for (s32 row = 0; row < 5; row++) {
            s16 text = mem_s16(A_PAUSE_ROW_TEXT + 2 * (u32)row);
            if (text < 0)
                continue;
            if (mem_s8(A_PAUSE_ROW_OFF + (u32)row) >= 0)  // row open
                mem_w16(A_PAUSE_TEXTS + 12 * (s32)text, text_palette::Normal);
            else
                mem_w16(A_PAUSE_TEXTS + 12 * (s32)text, text_palette::Greyed);
        }
        s16 cursor = mem_s16(A_PAUSE_CURSOR);  // cursor row
        mem_w16(A_PAUSE_TEXTS + 12 * (s32)mem_s16(A_PAUSE_ROW_TEXT + 2 * (s32)cursor), text_palette::Highlight);
        mem_w16(A_PAUSE_BUTTON_HELP + 12 * (s32)mem_s16(A_PAUSE_ROW_HINT + 2 * (s32)cursor), text_palette::Normal);
    } else {
        if (mem_s16(A_PAUSE_CURSOR) == pause_row::Restart)
            mem_w16(0x800F0310, text_palette::Normal);  // item text 8
        else
            mem_w16(0x800F031C, text_palette::Normal);  // item text 9
        if (confirm != pause_confirm::Accept) {
            mem_w16(0x800F0334, text_palette::Normal);     // item text 11
            mem_w16(0x800F0340, text_palette::Highlight);  // item text 12
        } else {
            mem_w16(0x800F0334, text_palette::Highlight);
            mem_w16(0x800F0340, text_palette::Normal);
        }
        mem_w16(A_PAUSE_BUTTON_HELP + 12 * (s32)mem_s16(A_PAUSE_ROW_HINT), text_palette::Normal);
    }
    if (mode == 1) {
        for (u32 item = A_PAUSE_TEXTS; item < A_PAUSE_TEXTS_END; item += 12)
            hud_text_dl(dl, item);
        for (u32 item = A_PAUSE_BUTTON_HELP; item < A_PAUSE_PLAYER_TEXTS; item += 12)
            hud_text_dl(dl, item);
        for (u32 item = A_PAUSE_PLAYER_TEXTS; item != A_PAUSE_WORD_398; item += 12)
            hud_text_dl(dl, item);
    }
    return 1;
}
}  // namespace wt
