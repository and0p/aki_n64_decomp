// rv_results.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_results.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800982AC: at match start, builds the screen-space text layer (node 0x800EB0B0, 480 x 240 ortho, hidden)
// with three 8 KB display lists, and resets the two text records that follow it.
// No Mercy: text_layer_build (0x800DBB88). What differs:
// - texts_init takes no argument.
// - The product of the two matrices is written by mtx_mul straight into the node (+156); the
//   -5000 / 100 are the same.
// - Three display lists are allocated (heap_alloc 8192 each, pointers at 0x800EB18C) instead of two fixed
//   ones.
// - The text records are reset inline (No Mercy calls banner_text_init / text_layer_b_init) and a 256-byte
//   string buffer is allocated (0x800EB1B8).
// What it does:
// - texts_init; node 0x800EB0B0 (kind 5, at the origin) attached and in the draw list.
// - Its matrix: guOrthoF-style 0..480, 0..240, -1..10 (scale 1) times a view from (0, 240, -1) toward (0, 240, 0),
//   up (0, -1, 0).
// - Byte +0x19 = 1; display record hidden, +0x24 = -5000.0, +0x20 = 100.0.
// - Three display lists, each ended empty (0xDF000000, 0).
// - First record (0x800EB198..0x800EB1A8) and second (0x800EB1AC..0x800EB1B4) reset; string buffer allocated
//   and emptied; 0x800EB1BE = -1, 0x800EB1BC = 0.
void text_layer_build() {
    const u32 kNode = 0x800EB0B0;   // the text layer node (No Mercy's 0x801520B0)
    texts_init();
    node_init(kNode, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(kNode, 0);
    draw_list_add_unique(kNode);
    f32 proj[16], view[16];
    mtx_mul4(proj, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    f32 product[16];
    mtx_mul(view, proj, product);  // matrix product into the node's matrix (0x800EB14C)
    for (u32 i = 0; i < 16; i++)
        mem_wf32(kNode + 156 + 4 * i, product[i]);
    mem_w8(0x800EB0C9, 1);  // node +0x19
    u32 disp = mem_u32(A_TEXT_LAYER_NODE_DISP);
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(A_TEXT_LAYER_NODE_DISP) + 36, -5000.0f);  // 0xC59C4000
    mem_wf32(mem_u32(A_TEXT_LAYER_NODE_DISP) + 32, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 list = heap_alloc(8192);
        mem_w32(A_TEXT_LAYER_DLS + 4 * i, list);
        mem_w32(list, 0xDF000000);  // gSPEndDisplayList
        mem_w32(list + 4, 0);
    }
    mem_w16(0x800EB1A2, 180);
    mem_w16(0x800EB198, 0);
    mem_w16(A_BANNER_NAME, banner_name::None);
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(0x800EB19E, 1);
    mem_w16(0x800EB1A0, 240);
    mem_w32(A_BANNER_TEXT, 0);
    mem_w16(0x800EB1AE, 1);
    mem_w16(0x800EB1B0, 240);
    mem_w16(A_TEXT_B_Y, 140);
    mem_w16(A_TEXT_B_REC, 0xFFFF);
    mem_w32(A_TEXT_B_TEXT, 0);
    u32 string_buf = heap_alloc(256);
    mem_w32(A_TEXT_B_BUF, string_buf);  // the string buffer
    mem_w8(string_buf, 0);
    mem_w16(A_TEXT_B_SHOW, 0xFFFF);
    mem_w16(A_TEXT_LAYER_DRAWN, 0);
}

// N64 0x80097BE0: draws the name banner into *dl, once a frame.
// No Mercy: banner_text_draw (0x800DB6C0). What differs:
// - Revenge has no text-only banner (0x2000) and no text y store.
// - The age is counted (and the name dropped at 3) before drawing, not after; banner_text_set re-arms it to 1 in both.
// - The sfx is 1040; the panel is written inline (no hud_quad_dl) and is y 178..206 both opening and
//   closing.
// What it does:
// - Shown (name 0x800EB1A8 >= 0): age 0 restarts the panel width 0x800E2E98 at 0; it widens 24 a frame; the
//   frame it would pass 239 it is held at 239, the text record 0x800EB19C is shown (+0 = 0) and sfx 1040 plays.
//   Age < 3 counts up, else the name is dropped (-1). Draws the panel (prim colour black, alpha 128; fill
//   rectangle x 239-w .. 240+w, y 178..206), then the text record unless it is -1.
// - Not shown: while the panel is open, draws it and narrows it 24 a frame to 0.
void banner_text_draw(u32 *dl) {
    if (mem_s16(A_BANNER_NAME) >= 0) {  // banner name (No Mercy A_BANNER_NAME)
        if (mem_s16(A_BANNER_AGE) == 0)
            mem_w16(0x800E2E98, 0);  // panel half-width (No Mercy A_BANNER_SLIDE)
        s16 half_width = mem_s16(0x800E2E98);
        if (half_width < 239) {
            mem_w16(0x800E2E98, (u16)(half_width + 24));
            if ((s16)(half_width + 24) >= 240) {
                mem_w16(0x800E2E98, 239);
                mem_w16(A_BANNER_REC, 0);  // banner text record (No Mercy A_BANNER_REC)
                host_sfx(1040);  // sfx_play (0x8000DEE4)
            }
        }
        s16 age = mem_s16(A_BANNER_AGE);
        if (age < 3)
            mem_w16(A_BANNER_AGE, (u16)(age + 1));
        else
            mem_w16(A_BANNER_NAME, banner_name::None);
        u32 gfx = *dl;
        u32 width = mem_u16(0x800E2E98);
        mem_w32(gfx + 0, 0xFA000000);  // G_SETPRIMCOLOR black, alpha 128
        mem_w32(gfx + 4, 128);
        mem_w32(gfx + 24, 0xF6000338 | (((width + 240) & 0x3FF) << 14));  // G_FILLRECT lower right (240+w, 206)
        mem_w32(gfx + 28, (((239 - width) & 0x3FF) << 14) | 0x2C8);         // upper left (239-w, 178)
        mem_w32(gfx + 8, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
        mem_w32(gfx + 12, 0x00504240);
        mem_w32(gfx + 16, 0xFCFFFFFF);  // G_SETCOMBINE
        mem_w32(gfx + 20, 0xFFFDF6FB);
        mem_w32(gfx + 32, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(gfx + 36, 0);
        gfx += 40;
        if (mem_s16(A_BANNER_REC) != -1)
            hud_text_dl(&gfx, A_BANNER_REC);
        *dl = gfx;
        return;
    }
    s16 half_width = mem_s16(0x800E2E98);
    if (half_width <= 0)
        return;
    u32 gfx = *dl;
    u32 width = (u32)(s32)half_width;
    mem_w32(gfx + 0, 0xFA000000);  // G_SETPRIMCOLOR black, alpha 128
    mem_w32(gfx + 4, 128);
    mem_w32(gfx + 24, 0xF6000338 | (((width + 240) & 0x3FF) << 14));  // G_FILLRECT lower right (240+w, 206)
    mem_w32(gfx + 28, (((239 - width) & 0x3FF) << 14) | 0x2C8);         // upper left (239-w, 178)
    mem_w32(gfx + 8, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(gfx + 12, 0x00504240);
    mem_w32(gfx + 16, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(gfx + 20, 0xFFFDF6FB);
    mem_w32(gfx + 32, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(gfx + 36, 0);
    gfx += 40;
    *dl = gfx;
    u16 narrowed = (u16)(mem_u16(0x800E2E98) - 24);
    mem_w16(0x800E2E98, narrowed);
    if ((s16)narrowed < 0)
        mem_w16(0x800E2E98, 0);
}

// N64 0x80098560: each frame, draws the text layer's list. Returns 0.
// No Mercy: text_layer_draw (0x800DBD40). What differs:
// - Revenge cycles three lists whose addresses come from the table 0x800EB18C (No Mercy: two halves of
//   one buffer).
// - The second record (0x800EB1AC) is drawn only while 0x800EB1BE >= 0, and drawing it sets the drawn flag
//   0x800EB1BC (No Mercy calls text_layer_b_draw).
// - There is no clear of a 0x80045978-like word.
// What it does:
// - Not marked drawn: builds this frame's list (banner, then the second record); hides the node when nothing was
//   drawn (shows it otherwise); ends the list with G_ENDDL, publishes it in the node's list word 0x800EB0C0 and
//   steps the list index 0x800E2E9A modulo 3.
// - Marked drawn: only hides the node when the HUD is hidden (match_hud_hidden, low byte).
s32 text_layer_draw() {
    if (mem_u16(A_TEXT_LAYER_DRAWN) == 0) {  // drawn flag (No Mercy A_TEXT_LAYER_DRAWN)
        u32 gfx = mem_u32(A_TEXT_LAYER_DLS + (u32)mem_u8(0x800E2E9A) * 4);  // list table, list index
        banner_text_draw(&gfx);
        if (mem_s16(A_TEXT_B_SHOW) >= 0) {
            mem_w16(A_TEXT_LAYER_DRAWN, 1);
            u32 text_gfx = gfx;
            hud_text_dl(&text_gfx, A_TEXT_B_REC);
            gfx = text_gfx;
        }
        if (gfx == mem_u32(A_TEXT_LAYER_DLS + (u32)mem_u8(0x800E2E9A) * 4)) {
            u32 disp = mem_u32(A_TEXT_LAYER_NODE_DISP);
            mem_w32(disp, mem_u32(disp) | 0x80);
        } else {
            u32 disp = mem_u32(A_TEXT_LAYER_NODE_DISP);
            mem_w32(disp, mem_u32(disp) & 0xFFFFFF7Fu);
        }
        u32 list_index = mem_u8(0x800E2E9A);
        mem_w32(gfx, 0xDF000000);  // G_ENDDL
        mem_w32(gfx + 4, 0);
        mem_w8(0x800E2E9A, (u8)(list_index + 1));
        // text layer node's list (No Mercy A_TEXT_LAYER_NODE_DL)
        mem_w32(A_TEXT_LAYER_NODE_DL, mem_u32(A_TEXT_LAYER_DLS + list_index * 4));
        mem_w8(0x800E2E9A, (u8)((u8)(list_index + 1) % 3));
        return 0;
    }
    if ((u8)match_hud_hidden() != 0) {
        u32 disp = mem_u32(A_TEXT_LAYER_NODE_DISP);
        mem_w32(disp, mem_u32(disp) | 0x80);
    }
    return 0;
}

// N64 0x80097EF4: builds the result message once (the winner's name(s) and the result line) and makes it
// a text object. Runs only while 0x800EB1BE is negative; stores the argument there first.
// - Stores the argument in 0x800EB1BE and clears 0x800F9AFA.
// - Scans the four slots of the cause word (A_RESULT_CAUSE): bit 1 << i marks the winner (last one kept);
//   bit 0x10 << i a loser (last one kept), counting the losers with a pad in (A_SLOT_PAD_IN).
// - Team matches (high half of g_match_type 0x0200): an optional prefix (cause 0x400), then the winning
//   pair's names (slots winner & ~1 and winner | 1, joined by 0x800E40F8, with 0x800E4100 between under
//   cause 0x400), or slot 2's name alone when the winner is slot 2 and 0x8007E8D0 is 2.
// - Otherwise: the name shown is the winner's, or the loser's when the winner has no pad in and exactly
//   one loser has; under cause 0x400 a prefix first (0x800E40E0 for the winner, 0x800E4120 otherwise).
// - The result line: 0x800E411C under cause 0x400; else by winner / no winner / whose name is shown.
// - text_create(the buffer at 0x800EB1B8, 0x8008) into 0x800EB1B4, and 0x800EB1AC = 0.
void results_screen(s16 health_gap) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // 0x800EB1BE: s16, the result message is made (negative: not yet)
        return;
    s32 winner = -1;   // s3
    s32 loser = -1;    // t0
    s32 human_losers = 0;  // a3
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_TEXT_B_SHOW, (u16)health_gap);
    mem_w16(A_PANELS_ON, 0);
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i)) {
            winner = (s32)i;
        } else if (cause & (16u << i)) {
            loser = (s32)i;
            if (mem_u32(A_SLOT_PAD_IN + 4 * i) != 0)
                human_losers++;
        }
    }
    u32 cursor = mem_u32(A_TEXT_B_BUF);  // 0x800EB1B8: u32, the message buffer (write cursor)
    s32 shown = 0;  // s2: the slot whose name is shown (singles); set only where read
    u32 line;       // the result line's string
    if (g_match_type & match_type::Tag) {  // teams (lhu: the high half of the match type)
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision) {
            cursor = str_copy(cursor, 0x800E40E0);
            mem_w16(A_TEXT_B_Y, (u16)(mem_u16(A_TEXT_B_Y) - 30));  // 0x800EB1B2: s16, the message's y
        }
        if ((s16)winner >= 0) {
            if ((s16)winner == 2 && mem_u32(A_MATCH_KIND) == match_kind::Handicap) {
                // Slot 2 wins alone: its name only.
                s16 roster = roster_name_id(2);
                u32 name = attire_short_name(roster, mem_u32(0x8007E938));  // 0x8007E930[2]: slot 2's attire
                cursor = str_copy(cursor, name);
            } else {
                s16 first = (s16)(winner & -2);
                s16 roster = roster_name_id(first);
                // 0x8007E930: u32[4], each slot's attire
                u32 name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)first));
                cursor = str_copy(str_copy(cursor, name), 0x800E40F8);
                if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
                    cursor = str_copy(cursor, 0x800E4100);
                s16 second = (s16)(winner | 1);
                roster = roster_name_id(second);
                name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)second));
                cursor = str_copy(cursor, name);
            }
        }
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
            line = 0x800E411C;
        else if ((s16)winner < 0)
            line = 0x800E4114;
        else if ((s16)winner == 2 && mem_u32(A_MATCH_KIND) == match_kind::Handicap)
            line = 0x800E4104;
        else
            line = 0x800E410C;
    } else {
        s16 winner_slot = (s16)winner;
        if (winner_slot >= 0) {
            bool pad_in = mem_u32(A_SLOT_PAD_IN + 4 * (s32)winner_slot) != 0;
            shown = (pad_in || (s16)human_losers != 1) ? winner : loser;
            if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
                cursor = str_copy(cursor, (s16)shown == winner_slot ? 0x800E40E0 : 0x800E4120);
            s16 shown_slot = (s16)shown;
            s16 roster = roster_name_id(shown_slot);
            // 0x8007E930: u32[4], each slot's attire
            u32 name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)shown_slot));
            cursor = str_copy(cursor, name);
        }
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
            line = 0x800E411C;
        else if ((s16)winner < 0)
            line = 0x800E4148;
        else if ((s16)shown == (s16)winner)
            line = 0x800E4104;
        else
            line = 0x800E413C;
    }
    str_copy(cursor, line);
    mem_w32(A_TEXT_B_TEXT, text_create(mem_u32(A_TEXT_B_BUF), 0x8008));  // 0x800EB1B4: the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // 0x800EB1AC: s16, the message's palette (-1 hidden)
}
}  // namespace revenge
