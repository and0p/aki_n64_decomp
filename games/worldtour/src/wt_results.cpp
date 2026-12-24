// wt_results.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_results.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800994C0: draws the name banner into *dl, once a frame.
// - Shown (name s16 0x800F0130 >= 0): age (s16 0x800F0132) 0 restarts the panel half-width s16 0x800E66A8 at 0;
//   it widens 24 a frame; the frame it would reach 240 it is held at 239, the name's third text record
//   (0x800F00A0 + 36 name + 24) is shown (+0 = 0) and sfx 1042 plays. The age counts up to 64. Draws the panel
//   (hud_quad_dl: x 239-w .. 240+w, y from s16 0x800E66A4 - 2 to + 26), then the name's three text records
//   (12 bytes each) that are not -1.
// - Not shown: while the panel is open, draws it and narrows it 24 a frame to 0.
// Revenge: banner_text_draw (0x80097BE0). Three text records per name (36 bytes, Revenge one) and the third is
// the one revealed; the age stops at 64 and the name is never dropped (Revenge drops it at age 3); sound 1042
// (Revenge 1040); the panel is drawn by hud_quad_dl with its y taken from 0x800E66A4 (Revenge inline, y 178..206).
void banner_text_draw(u32 *dl) {
    s16 name = mem_s16(A_BANNER_NAME);
    if (name >= 0) {
        s16 age = mem_s16(A_BANNER_AGE);
        if (age == 0)
            mem_w16(0x800E66A8, 0);  // the panel's half-width
        s16 half_width = mem_s16(0x800E66A8);
        if (half_width < 239) {
            half_width = (s16)(half_width + 24);
            if (half_width >= 240) {
                // show the name's third text record (+0 = palette 0)
                mem_w16(0x800F00B8 + 36 * name, text_palette::Normal);
                mem_w16(0x800E66A8, 239);
                host_sfx(1042);  // sfx_play (0x8000D978)
                half_width = mem_s16(0x800E66A8);
                age = mem_s16(A_BANNER_AGE);
            }
        }
        if (age < 64)
            mem_w16(A_BANNER_AGE, (u16)(age + 1));
        s16 y = mem_s16(0x800E66A4);  // the panel's y
        u32 cursor = *dl;
        mem_w16(0x800E66A8, (u16)half_width);
        hud_quad_dl(&cursor, (s16)(239 - half_width), (s16)(y - 2), (s16)(half_width + 240), (s16)(y + 26));
        for (u32 i = 0; i < 3; i++) {
            u32 rec = A_BANNER_PAGES + 36 * name + 12 * i;
            if (mem_s16(rec) != text_palette::Hidden)
                hud_text_dl(&cursor, rec);
        }
        *dl = cursor;
        return;
    }
    s16 half_width = mem_s16(0x800E66A8);
    if (half_width <= 0)
        return;
    s16 y = mem_s16(0x800E66A4);
    u32 cursor = *dl;
    hud_quad_dl(&cursor, (s16)(239 - half_width), (s16)(y - 2), (s16)(half_width + 240), (s16)(y + 26));
    *dl = cursor;
    half_width = (s16)(half_width - 24);
    mem_w16(0x800E66A8, (u16)half_width);
    if (half_width < 0)
        mem_w16(0x800E66A8, 0);
}

// N64 0x8009A108: at match start, builds the screen-space text layer (node 0x800EFEA0, 480 x 240 ortho, hidden)
// with three 4 KB display lists, then sets the name plates and the results texts up.
// - Node 0x800EFEA0 (kind 5, at the origin) attached and in the draw list.
// - Its matrix (+156, 0x800EFF3C): mtx_mul of a view from (0, 240, -1) toward (0, 240, 0), up (0, -1, 0), and
//   an ortho 0..480, 0..240, -1..10 (scale 1).
// - Byte +0x19 = 1; display record hidden, +0x24 = -5000.0, +0x20 = 100.0.
// - Three display lists (pointers at 0x800EFF80), each ended empty (F3D G_ENDDL 0xB8000000, 0); s16 0x800EFF8C = 0.
// - hud_names_init, results_text_init.
// Revenge: text_layer_build (0x800982AC). No texts_init first; 4096-byte lists (Revenge 8192) ended with the F3D
// G_ENDDL; the two text records and the string buffer are not set up inline: hud_names_init and
// results_text_init are called instead.
void text_layer_build() {
    const u32 node = A_TEXT_LAYER_NODE;  // the text layer node
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], view[16], product[16];
    mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_lookat(view, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(view, ortho, product);  // the original's third argument is node + 156 (0x800EFF3C) itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    mem_w8(node + 25, 1);  // node +0x19
    u32 display = mem_u32(node + 20);
    mem_w32(display, mem_u32(display) | node_display::Hidden);  // hidden
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // f32 at 0x800E6A94
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
    for (u32 i = 0; i < 3; i++) {
        u32 list = heap_alloc(4096);
        mem_w32(A_TEXT_LAYER_DLS + 4 * i, list);  // the text layer's display lists
        mem_w32(list + 4, 0);
        mem_w32(list, 0xB8000000);  // G_ENDDL (F3D)
    }
    mem_w16(0x800EFF8C, 0);  // s16 after the list pointers (Revenge's text-layer-drawn flag, 0x800EB1BC)
    hud_names_init();
    results_text_init();
}

// N64 0x8009A2F0: each frame, builds the text layer's list.
// - Draws the name banner and the second text record into the list of the current index (s8 0x800E66AC, table
//   0x800EFF80).
// - Hides the node 0x800EFEA0 when nothing was drawn (shows it otherwise).
// - Ends the list, publishes it in the node's list word (+16) and steps the index modulo 3.
// Revenge: text_layer_draw (0x80098560). What differs:
// - No "drawn" flag: the list is built every frame, and there is no match_hud_hidden path.
// - The second record is drawn by results_text_draw (which itself tests the s16 0x800F01BA >= 0).
// - The list ends with the F3D G_ENDDL 0xB8000000.
// - The index is an s8 stepped with a signed modulo; nothing is returned (the original leaves the list pointer in v0).
void text_layer_draw() {
    u32 cursor = mem_u32(A_TEXT_LAYER_DLS + 4 * mem_s8(0x800E66AC));  // this frame's list
    banner_text_draw(&cursor);
    results_text_draw(&cursor);
    s8 list_index = mem_s8(0x800E66AC);
    u32 entry = A_TEXT_LAYER_DLS + 4 * list_index;
    u32 display = mem_u32(A_TEXT_LAYER_NODE + 20);  // the text layer node's display record
    if (cursor == mem_u32(entry))
        mem_w32(display, mem_u32(display) | node_display::Hidden);
    else
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
    s8 next_index = (s8)((s8)(list_index + 1) % 3);
    mem_w32(cursor + 4, 0);
    mem_w32(cursor, 0xB8000000);  // G_ENDDL (F3D)
    mem_w32(A_TEXT_LAYER_NODE + 16, mem_u32(entry));  // the node's list
    mem_w8(0x800E66AC, (u8)next_index);
}

// N64 0x80099734: sets up the results screen's text records and sprites.
// - Record 0x800F0138: hidden, +2 1, at (240, 140), no text, 64-byte string buffer 0x800F0144 (emptied).
// - Record 0x800F0148: hidden, +2 1, at (240, 45), no text, 64-byte string buffer 0x800F0154 (emptied).
// - Six records 0x800F0158 + 12 i: hidden, +2 1, at the s16 tables 0x800E6670 / 0x800E667C, no text, each with
//   a 64-byte string buffer in 0x800F01A0[i] (emptied).
// - s16 0x800F01BA = -1, s16 0x800F01B8 = 1.
// - Four quad sprites 0x800EFFB0 + 40 i (hud_sprite_alloc_b); four texture pairs 0x800EFF90 + 8 i loaded from
//   the texture files in s16 0x800E6690[i] with palette file 1003; two more sprites 0x800F0050 and 0x800F0078.
void results_text_init() {
    mem_w16(A_TEXT_B_REC + 2, 1);
    mem_w16(A_TEXT_B_REC + 4, 240);
    mem_w16(A_TEXT_B_REC + 6, 140);
    mem_w16(A_TEXT_B_REC + 0, (u16)text_palette::Hidden);
    mem_w32(A_TEXT_B_REC + 8, 0);        // no text
    u32 buffer = heap_alloc(64);
    mem_w32(A_TEXT_B_BUF, buffer);
    mem_w8(buffer, 0);
    mem_w16(0x800F0148 + 2, 1);
    mem_w16(0x800F0148 + 4, 240);
    mem_w16(0x800F0148 + 6, 45);
    mem_w16(0x800F0148 + 0, (u16)text_palette::Hidden);
    mem_w32(0x800F0148 + 8, 0);
    buffer = heap_alloc(64);
    mem_w32(A_TEXT_C_BUF, buffer);
    mem_w8(buffer, 0);
    for (s32 i = 0; i < 6; i++) {
        u32 rec = A_RESULT_LINES + 12 * i;
        s16 x = mem_s16(0x800E6670 + 2 * i);  // s16[6] x
        s16 y = mem_s16(0x800E667C + 2 * i);  // s16[6] y
        mem_w16(rec + 2, 1);
        mem_w16(rec + 0, (u16)text_palette::Hidden);
        mem_w32(rec + 8, 0);
        mem_w16(rec + 4, (u16)x);
        mem_w16(rec + 6, (u16)y);
        buffer = heap_alloc(64);
        mem_w32(A_RESULT_LINE_BUFS + 4 * i, buffer);
        mem_w8(buffer, 0);
    }
    mem_w16(A_TEXT_B_SHOW, (u16)-1);
    mem_w16(0x800F01B8, 1);
    for (u32 sprite = A_RESULT_SLOT_QUADS; sprite < A_RESULT_HEADER_QUAD_L; sprite += 40)
        hud_sprite_alloc_b(sprite);
    for (s32 i = 0; i < 4; i++)
        tex_pal_load(A_RESULT_QUAD_TEXTURES + 8 * i, mem_s16(0x800E6690 + 2 * i), 1003);
    hud_sprite_alloc_b(A_RESULT_HEADER_QUAD_L);
    hud_sprite_alloc_b(A_RESULT_HEADER_QUAD_R);
}

// N64 0x800998EC: frees what results_text_init set up: each text record's text (when it has one) and string
// buffer (0x800F0138 / 0x800F0144, 0x800F0148 / 0x800F0154, six records 0x800F0158 with buffers 0x800F01A0),
// the four quad sprites 0x800EFFB0 (sprite_free), the four texture pairs 0x800EFF90 (ptr_pair_free) and the
// sprites 0x800F0050 and 0x800F0078. No pointer is cleared.
void hud_buffers_free() {
    u32 text = mem_u32(A_TEXT_B_TEXT);
    if (text != 0)
        text_release(text);
    heap_free(mem_u32(A_TEXT_B_BUF));
    text = mem_u32(0x800F0150);
    if (text != 0)
        text_release(text);
    heap_free(mem_u32(A_TEXT_C_BUF));
    for (s32 i = 0; i < 6; i++) {
        text = mem_u32(A_RESULT_LINES + 12 * i + 8);
        if (text != 0)
            text_release(text);
        heap_free(mem_u32(A_RESULT_LINE_BUFS + 4 * i));
    }
    for (u32 sprite = A_RESULT_SLOT_QUADS; sprite < A_RESULT_HEADER_QUAD_L; sprite += 40)
        sprite_free(sprite);
    for (u32 pair = A_RESULT_QUAD_TEXTURES; pair != A_RESULT_SLOT_QUADS; pair += 8)
        ptr_pair_free(pair);
    sprite_free(A_RESULT_HEADER_QUAD_L);
    sprite_free(A_RESULT_HEADER_QUAD_R);
}

// N64 0x80099A04: draws the results text record 0x800F0138 (hud_text_dl) into the display list at *dl while
// the s16 at 0x800F01BA is >= 0.
void results_text_draw(u32 *dl) {
    if (mem_s16(A_TEXT_B_SHOW) < 0)
        return;
    u32 cur = *dl;
    hud_text_dl(&cur, A_TEXT_B_REC);
    *dl = cur;
}

// N64 0x80099A50: writes the name of the wrestler in `slot` at `cursor` in a results text buffer and returns the
// new end of the text. The name is looked up from the slot's roster word (g_roster_slots) and the u32 beside it at
// 0x80061838, and copied by str_copy_marked (which drops the <...> / {...} markup).
u32 results_name_text(u32 cursor, s16 slot) {
    // The slot is not checked (both tables are in RDRAM).
    u32 name = roster_name_text_b(mem_u32(A_ROSTER_SLOTS + 4 * (s32)slot),
                             mem_u32(A_SLOT_BANK_IN + 4 * (s32)slot));  // ? u32[4] after g_roster_slots
    return str_copy_marked(cursor, name);
}

// N64 0x80099AA4: lays out the results screen: resets the two header quads (0x800F0050 / 0x800F0078) and places them
// either side of the centre (x 240) by the wider of the two header texts, then places the quad of each of the four
// result lines whose record (12 bytes at 0x800F0158) is in use, left or right of centre by its text's width.
// - Header half-width: the larger s16 +0x10 (width) of the text records at 0x800F0190 / 0x800F019C, halved, + 5.
// - Header quads at x 240 - half and 240 + half, y the s16 0x800F019A, scale 1 x 1.5.
// - Per line i (record 0x800F0158 + 12 i, first s16 0 = shown): its x (+4) left of 240 becomes 240 - (half + 14)
//   with +2 = 2, otherwise 240 + (half + 14) with +2 = 0; its quad (0x800EFFB0 + 40 i) is placed at x -/+ (text
//   width + 12), y = text height / 2 + line y (+6) + 2, scale 1 x 0.7.
void results_screen_layout() {
    hud_quad_bind_texture(A_RESULT_HEADER_QUAD_L, 0x800EFFA0);
    hud_quad_bind_texture(A_RESULT_HEADER_QUAD_R, 0x800EFFA8);
    s16 half = mem_s16(mem_u32(0x800F0190) + 16);  // left header text's width
    s16 right_width = mem_s16(mem_u32(0x800F019C) + 16);
    if (half < right_width)
        half = right_width;
    half = (s16)(half / 2 + 5);
    hud_sprite_place(A_RESULT_HEADER_QUAD_L, (s16)(240 - half), mem_s16(0x800F019A), 0.5f, 0.5f, 1.0f, 1.5f, 255, 255, 255, 255);
    hud_sprite_place(A_RESULT_HEADER_QUAD_R, (s16)(half + 240), mem_s16(0x800F019A), 0.5f, 0.5f, 1.0f, 1.5f, 255, 255, 255, 255);
    half = (s16)(half + 14);
    for (s32 i = 0; i < 4; i++) {
        u32 line = A_RESULT_LINES + 12 * (u32)i;
        if (mem_s16(line) != text_palette::Normal)
            continue;
        u32 quad = A_RESULT_SLOT_QUADS + 40 * (u32)i;
        if (mem_s16(line + 4) < 240) {
            mem_w16(line + 4, (u16)(240 - half));
            mem_w16(line + 2, 2);
        } else {
            mem_w16(line + 4, (u16)(half + 240));
            mem_w16(line + 2, 0);
        }
        u32 text = mem_u32(line + 8);
        s16 line_y = mem_s16(line + 6);
        s16 x = mem_s16(line + 4);
        s16 offset = (s16)(mem_s16(text + 16) + 12);  // text width + 12
        s16 y = (s16)(mem_s16(text + 14) / 2 + line_y + 2);  // text height / 2 (signed, toward zero)
        if (x < 240)
            x = (s16)(x - offset);
        else
            x = (s16)(x + offset);
        hud_sprite_place(quad, x, y, 0.5f, 0.5f, 1.0f, 0.7f /* f32 0x800E6A90 */, 255, 255, 255, 255);
    }
}

// N64 0x80099D40: builds the result message once (the winner's name(s) and the result line) and loads it as a
// text object. Runs only while 0x800F01BA is negative; stores the margin there first.
// Revenge: results_screen (0x80097EF4). Same shape, with these differences: each winner's and loser's HUD
// quad (0x800EFFB0 + 40 x slot) is reset with hud_quad_bind_texture (texture pair 0x800EFF90 for a winner, 0x800EFF98
// for a loser); the human-loser count reads g_slot_pad; a team win shows both partners when the winner's
// partner slot (winner | 1) holds a wrestler (g_roster_slots > 0), else the winner alone (Revenge: slot 2
// alone in a handicap match); the names come from results_name_text; the text is loaded with
// text_create(.., 264). As there, the decision prefix moves the message up 30 only in team matches.
// - Stores the margin in 0x800F01BA and clears 0x800EFE88.
// - Scans the four slots of g_match_result: bit 1 << i marks the winner (last one kept); otherwise bit
//   0x10 << i a loser (last one kept), counting the losers with a pad.
// - Teams (g_match_type 0x200): an optional prefix (result 0x400), then the winning pair's names joined by
//   0x800E6A18 (with 0x800E6A1C after it under result 0x400), or the winner's name alone; then the result line.
// - Otherwise: the name shown is the winner's, or the loser's when the winner has no pad and exactly one loser
//   has; under result 0x400 a prefix first (0x800E6A3C when the winner is shown, 0x800E6A54 otherwise); then
//   the result line.
// - text_create(the buffer at 0x800F0144, 264) into 0x800F0140, and 0x800F0138 = 0.
void results_screen(s16 margin) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // s16: the result message is made (negative: not yet)
        return;
    mem_w16(A_TEXT_B_SHOW, (u16)margin);
    mem_w16(A_PANELS_ON, 0);  // ? s16 cleared (Revenge clears 0x800F9AFA here, its panels-on word)
    s16 winner = -1;       // s2
    s16 loser = -1;        // sp+48
    s16 human_losers = 0;  // s1
    u32 result = mem_u32(A_MATCH_RESULT);
    for (s32 i = 0; i < 4; i++) {
        if ((1u << i) & result) {
            winner = (s16)i;
            hud_quad_bind_texture(A_RESULT_SLOT_QUADS + 40 * i, A_RESULT_QUAD_TEXTURES);  // the winner's texture
            result = mem_u32(A_MATCH_RESULT);
        } else if ((16u << i) & result) {
            loser = (s16)i;
            if (mem_s32(A_SLOT_PAD + 4 * i) != 0)
                human_losers = (s16)(human_losers + 1);
            hud_quad_bind_texture(A_RESULT_SLOT_QUADS + 40 * i, 0x800EFF98);  // the loser's texture
            result = mem_u32(A_MATCH_RESULT);
        }
    }
    u32 cursor = mem_u32(A_TEXT_B_BUF);  // u32: the message buffer (write cursor)
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams
        if (result & result_cause::Decision) {  // decision
            cursor = str_copy(cursor, 0x800E6A00);
            mem_w16(0x800F013E, (u16)(mem_s16(0x800F013E) - 30));  // s16: the message's y?
        }
        if (winner >= 0) {
            s16 partner = (s16)(winner | 1);
            if (mem_s32(A_ROSTER_SLOTS + 4 * partner) > 0) {  // the partner slot holds a wrestler
                cursor = results_name_text(cursor, (s16)(winner & 0xFFFE));
                cursor = str_copy(cursor, 0x800E6A18);
                if (mem_u32(A_MATCH_RESULT) & result_cause::Decision)
                    cursor = str_copy(cursor, 0x800E6A1C);
                cursor = results_name_text(cursor, partner);
            } else {
                cursor = results_name_text(cursor, winner);
            }
        }
        if (mem_u32(A_MATCH_RESULT) & result_cause::Decision)
            str_copy(cursor, 0x800E6A38);
        else if (winner < 0)
            str_copy(cursor, 0x800E6A30);
        else if (mem_s32(A_ROSTER_SLOTS + 4 * (winner | 1)) > 0)
            str_copy(cursor, 0x800E6A20);  // "Win"
        else
            str_copy(cursor, 0x800E6A28);
    } else {
        // sp+44: the slot whose name is shown; uninitialised in the original when there is no winner, and
        // read only when there is one.
        s16 shown = 0;
        if (winner >= 0) {
            if (mem_s32(A_SLOT_PAD + 4 * winner) != 0 || human_losers != 1)
                shown = winner;
            else
                shown = loser;
            if (result & result_cause::Decision)  // decision
                cursor = str_copy(cursor, shown == winner ? 0x800E6A3C : 0x800E6A54);
            cursor = results_name_text(cursor, shown);
            result = mem_u32(A_MATCH_RESULT);
        }
        if (result & result_cause::Decision)
            str_copy(cursor, 0x800E6A8C);
        else if (winner < 0)
            str_copy(cursor, 0x800E6A84);
        else if (shown == winner)
            str_copy(cursor, 0x800E6A70);  // "Wins"
        else
            str_copy(cursor, 0x800E6A78);
    }
    mem_w32(A_TEXT_B_TEXT, text_create(mem_u32(A_TEXT_B_BUF), 264));  // the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // ? s16 cleared
}
}  // namespace wt
