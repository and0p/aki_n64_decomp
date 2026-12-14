// ovl_c (the menus) 0x8012AFB0-0x8012BBB0: menu item drawers for kind 0x6A (a player panel: "1P".."4P" or "Rest",
// Player / Computer, a count and a 5-column grid of entrant names) and kind 0x68 (the edit record's six text fields
// or an empty placeholder), and two Pay Per View card-entry drawers (the result line; the wrestlers' names laid out
// by match kind). Nothing here writes a match-relevant global. Static decomp from the asm (ovl_c IDA build), not yet
// run against a recording.
#include "nm_ovlc_32.h"
#include "nm_main_text_objects.h"  // text_dl_tlut
#include "nm_ovla_01.h"            // tab16_offsets_apply
#include "nm_ovla_04.h"            // text_id_load_bitmap, text_id_resource, text_id_string
#include "nm_ovla_05.h"            // res_acquire
#include "nm_ovla_06.h"            // dl_load_tex_id
#include "nm_ovla_07.h"            // dl_load_text_bitmap, dl_load_text_bitmap_key
#include "nm_ovlc_04.h"            // entrant_name, entrant_byte3
#include "nm_ovlc_19.h"            // gfx_prim_gray, gfx_tex_quad_spans, span_fit_center
#include "nm_strings.h"            // string_get, string_get_a

namespace nm {

namespace {

enum : u32 {
    // ovl_c data
    A_PANEL_TEX = 0x80147F60,    // u16[16]: texture per panel (kind & 0xF): 0x54, 0x4594-0x4597 (1P-4P), ...
                                 //   (A_TEX_OF_KIND in nm_ovlc_01.cpp, there indexed by the whole kind word)
    A_REST_STR = 0x80154FB0,     // "Rest": the panel label when the panel number (kind & 0xF) is 0
    A_NAMES_LAYOUT = 0x80154FB8, // u32[16]: ppv_entry_names_draw's jump table on match kind - 1 (read as a switch)
    A_LAYOUT_2 = 0x8014E448,     // 2 x {x0, x1, y0, y1} vertex indices: 0E 0F 0E 0F / 12 13 0E 0F
    A_LAYOUT_RUMBLE = 0x8014E450, // 4 entries
    A_LAYOUT_3 = 0x8014E460,     // 3 entries
    A_LAYOUT_REF1 = 0x8014E46C,  // 3 entries
    A_LAYOUT_REF3 = 0x8014E478,  // 4 entries
    A_LAYOUT_REFH = 0x8014E488,  // 4 entries
    A_LAYOUT_TAG = 0x8014E498,   // 4 entries
    // ovl_c bss
    A_EDIT_NAME = 0x80158170,    // char[]: edit record name buffers, 54 bytes apart (indexed by kind & 3)
    // Stand-ins for the drawers' stack spans (two s32 pairs, sp+32 / sp+40 in 0x8012AFB0, sp+24 / sp+32 in
    // 0x8012B4F0); the callees take N64 addresses and can rewrite them (span_fit_center). Kept clear of the other
    // files' stand-ins (0x807FD800-0x807FFE00).
    A_STK_XS = 0x807FC320,       // s32[2] {x0, x1}
    A_STK_YS = 0x807FC328,       // s32[2] {y0, y1}
};

// Item record fields used here (136 bytes; see nm_ovlc_01.cpp).
enum : u32 {
    IT_COUNT = 76,   // s8: number of entrants in the panel's grid
    IT_84 = 84,      // s16: tab16_offsets_apply index (the box's jiggle phase)
    IT_ALPHA = 86,   // u8
    IT_87 = 87,      // u8: grey level of the first prim colour
    IT_KIND = 96,    // u16 kind word: 0x80 a variant bit; low nibble the panel number (0x6A) / record (0x68, & 3)
    IT_PARAM = 98,   // u16: high byte (+98) a width step for kind 0x6A; low byte (+99) the first entrant index
    IT_FIRST = 99,   // u8
    IT_TMPL = 104,   // u32: the item's template; its +4 is the vertex list
};

// Edit-field ids for ovlc_80127120 (0x510D-0x5112): the six strings of the edit record.
constexpr s32 FIELD_FIRST = 20749;

// Pay Per View card entry (0x800BD5A8, 34 bytes; match_rules.md): +2 s16 wrestlers[4], +10 u8 attires[4], +14 u8
// match kind, +30 u8 result, +32 u16 winner's roster word.
enum : u32 { PE_WRESTLERS = 2, PE_ATTIRES = 10, PE_KIND = 14, PE_RESULT = 30, PE_WINNER = 32 };

// Display-list words.
constexpr u32 G_RDPPIPESYNC = 0xE7000000;
constexpr u32 G_SETCOMBINE_W0 = 0xFC5196A3;  // G_SETCOMBINE (texture x primitive colour)
constexpr u32 G_SETCOMBINE_W1 = 0x112CFE7F;

// Vertex list entries are 8 bytes: s16 x at +0, s16 y at +2, s16 +4 (a width for the edit fields).
inline s32 vx(u32 verts, u32 i) { return mem_s16(verts + 8 * i + 0); }
inline s32 vy(u32 verts, u32 i) { return mem_s16(verts + 8 * i + 2); }
inline u32 item_verts(u32 item) { return mem_u32(mem_u32(item + IT_TMPL) + 4); }

inline void span_set(u32 span, s32 lo, s32 hi) {
    mem_w32(span + 0, (u32)lo);
    mem_w32(span + 4, (u32)hi);
}

}  // namespace

// N64 0x8012AFB0: item kind 0x6A, a player panel. n = kind & 0xF (0 = "Rest", 1-4 = "1P".."4P"), count = s8 +76,
// verts = template +4. Writes G_SETCOMBINE at *dl, then:
// Kind bit 0x80 set (the full panel):
//  1. G_SETPRIMCOLOR (+87 grey, +86 alpha); box (v0.x, v4.x) x (v0.y, v4.y) moved by tab16_offsets_apply(+84):
//     texture 17811 over it (0x80122D88).
//  2. Loads the panel texture A_PANEL_TEX[n]; prim (128 grey, alpha / 2); one quad (0..64 texels) over x v2.x to
//     v2.x + 6 * (+98 high byte), y v3.y-v4.y.
//  3. Prim (black, alpha); one quad per entrant i < count at x (v0.x + 6i, v8.x + 6i), same y.
//  4. Text set-up (text_dl_tlut); row y v0.y-v1.y: n != 0: "1P".."4P" (text 0xF14F + n) over x v0.x-v1.x (32 x 14),
//     then "Player" (0xF18C) when entrant n - 1's byte +3 is set, else "Computer" (0xF18D); n == 0: "Rest". That
//     second label over x v1.x-v5.x (80 x 14); the count (dl_load_text_bitmap_key) over x v5.x-v3.x (32 x 14).
// Kind bit 0x80 clear (the grid): prim (black, alpha), then two passes over header box x v0.x-v6.x, y v6.y-v7.y:
//  pass 0 the panel texture (64 x 64), pass 1 the "nP" label (24 x 14, after text_dl_tlut); then per entrant i <
//  count a cell 5 to a row (column i % 5 at +48 x, row i / 5 at +12 y from the v6 / v7 box): pass 0 the texture
//  quad, pass 1 entrant (+99 + i)'s name (res_acquire flags 48) centred within 80 and drawn by 0x8011CE80.
// Entrant byte +3 set = "Player": it reads as the human-controlled flag (nm_ovlc_04.cpp calls it not known).
void menu_item_draw_player_panel(u32 *dl, u32 item) {
    const u32 verts = item_verts(item);  // s3
    const u32 a2 = *dl;
    const s32 n = mem_u16(item + IT_KIND) & 0xF;  // fp
    mem_w32(a2 + 0, G_SETCOMBINE_W0);
    mem_w32(a2 + 4, G_SETCOMBINE_W1);
    u32 g;  // sp+48
    if ((mem_u16(item + IT_KIND) & 0x80) != 0) {
        g = a2 + 16;
        gfx_prim_gray(a2 + 8, mem_u8(item + IT_87), mem_u8(item + IT_ALPHA));
        span_set(A_STK_XS, vx(verts, 0), vx(verts, 4));
        span_set(A_STK_YS, vy(verts, 0), vy(verts, 4));
        tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
        ovlc_80122D88(&g, 17811, A_STK_XS, A_STK_YS);
        dl_load_tex_id(&g, mem_u16(A_PANEL_TEX + 2u * (u32)n));
        mem_w32(A_STK_YS + 0, (u32)vy(verts, 3));
        mem_w32(A_STK_YS + 4, (u32)vy(verts, 4));
        const s32 x0 = vx(verts, 2);
        mem_w32(A_STK_XS + 0, (u32)x0);
        u32 cmd = g;
        g += 8;
        mem_w32(A_STK_XS + 4, (u32)(x0 + (s32)(mem_u16(item + IT_PARAM) >> 8) * 6));
        gfx_prim_gray(cmd, 128, mem_u8(item + IT_ALPHA) >> 1);
        gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 64, 64);
        cmd = g;
        g += 8;
        gfx_prim_gray(cmd, 0, mem_u8(item + IT_ALPHA));
        if (mem_s8(item + IT_COUNT) > 0) {
            s32 i = 0;    // s1
            s32 off = 0;  // s0
            do {
                mem_w32(A_STK_XS + 0, (u32)(vx(verts, 0) + off));
                mem_w32(A_STK_XS + 4, (u32)(vx(verts, 8) + off));
                gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 64, 64);
                i++;
                off += 6;
            } while (i < mem_s8(item + IT_COUNT));
        }
        text_dl_tlut(&g);
        mem_w32(A_STK_YS + 0, (u32)vy(verts, 0));
        mem_w32(A_STK_YS + 4, (u32)vy(verts, 1));
        if (n != 0) {
            text_id_load_bitmap(&g, (u32)(n + 0xF14F), 48);  // "1P".."4P"
            span_set(A_STK_XS, vx(verts, 0), vx(verts, 1));
            gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 32, 14);
            text_id_load_bitmap(&g, entrant_byte3(n - 1) != 0 ? 0xF18C : 0xF18D, 48);  // "Player" / "Computer"
        } else {
            dl_load_text_bitmap(&g, (s32)A_REST_STR, 48);  // "Rest"
        }
        span_set(A_STK_XS, vx(verts, 1), vx(verts, 5));
        gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 80, 14);
        dl_load_text_bitmap_key(&g, mem_s8(item + IT_COUNT), 48);  // the count as a number
        span_set(A_STK_XS, vx(verts, 5), vx(verts, 3));
        gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 32, 14);
    } else {
        g = a2 + 16;
        gfx_prim_gray(a2 + 8, 0, mem_u8(item + IT_ALPHA));
        const u32 tex = A_PANEL_TEX + 2u * (u32)n;  // sp+68
        for (s32 pass = 0; pass < 2; pass++) {      // s4
            span_set(A_STK_YS, vy(verts, 6), vy(verts, 7));
            span_set(A_STK_XS, vx(verts, 0), vx(verts, 6));
            if (pass != 0) {
                text_dl_tlut(&g);
                text_id_load_bitmap(&g, (u32)(n + 0xF14F), 48);  // "1P".."4P" ("$9" for n == 0)
                gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 24, 14);
            } else {
                dl_load_tex_id(&g, mem_u16(tex));
                gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 64, 64);
            }
            s32 i = 0;                                 // s1
            s32 ent = mem_u8(item + IT_FIRST);         // s2
            if (mem_s8(item + IT_COUNT) <= 0)
                continue;
            do {
                const s32 row = i / 5;
                const s32 dx = (i - row * 5) * 48;
                const s32 dy = row * 12;
                mem_w32(A_STK_XS + 0, (u32)(vx(verts, 6) + dx));
                mem_w32(A_STK_YS + 0, (u32)(vy(verts, 6) + dy));
                mem_w32(A_STK_XS + 4, (u32)(vx(verts, 7) + dx));
                mem_w32(A_STK_YS + 4, (u32)(vy(verts, 7) + dy));
                if (pass == 0) {
                    gfx_tex_quad_spans(&g, A_STK_XS, A_STK_YS, 0, 0, 64, 64);
                } else {
                    const u32 res = res_acquire((s32)entrant_name((u32)ent), 48);
                    if (res != 0) {
                        const s32 width = span_fit_center(res, A_STK_XS, 80);
                        ovlc_8011CE80(&g, res, A_STK_XS, A_STK_YS, 0, width);
                    }
                }
                i++;
                ent++;
            } while (i < mem_s8(item + IT_COUNT));
        }
    }
    *dl = g;
}

// N64 0x8012B4F0: item kind 0x68, the edit record's text fields. r = kind & 3, verts = template +4. Writes
// G_RDPPIPESYNC and G_SETCOMBINE at *dl, then:
// Kind bit 0x80 set: texture 17811 over the box of vertices 2 / 3 (0x80122D88), then edit field 20749's string
//  (ovlc_80127120: the name buffer 0x80158170) as a resource (flags 48) drawn over vertices 0 / 1, width 80.
// Clear: G_SETPRIMCOLOR (+87 grey, +86 alpha); box of vertices 0 / 1 moved by tab16_offsets_apply(+84):
//  - name buffer r (0x80158170 + 54 r) non-empty: texture 64 over the box, prim (black, alpha), text set-up, and
//    for each field k = 0..5 its string (ovlc_80127120(20749 + k), flags 0x8030) drawn over the box of vertices
//    2k+2 / 2k+3 with x1 - 4, width = vertex 2k+3's s16 +4; a field whose resource is not ready is skipped.
//  - empty: texture 67 over the box, prim (black, alpha), text set-up, text 0xF196 (flags 0x8030; empty in the
//    image's pointer table) over the box of vertices 12 / 13 centred within 128.
// A missing resource on the bit-0x80 path or the empty path ends the drawing.
// (The non-empty test indexes by r but the six fields are always ovlc_80127120's, record 0's buffers.)
void menu_item_draw_edit_fields(u32 *dl, u32 item) {
    const u32 a1 = *dl;
    mem_w32(a1 + 0, G_RDPPIPESYNC);
    mem_w32(a1 + 4, 0);
    mem_w32(a1 + 8, G_SETCOMBINE_W0);
    mem_w32(a1 + 12, G_SETCOMBINE_W1);
    const u16 kind = mem_u16(item + IT_KIND);
    const s32 r = kind & 3;  // s0
    u32 g = a1 + 16;         // sp+40
    if ((kind & 0x80) != 0) {
        span_set(A_STK_XS, vx(item_verts(item), 2), vx(item_verts(item), 3));  // sp+24
        span_set(A_STK_YS, vy(item_verts(item), 2), vy(item_verts(item), 3));  // sp+32
        ovlc_80122D88(&g, 17811, A_STK_XS, A_STK_YS);
        const u32 res = res_acquire((s32)ovlc_80127120(FIELD_FIRST), 48);
        if (res != 0) {
            span_set(A_STK_XS, vx(item_verts(item), 0), vx(item_verts(item), 1));
            span_set(A_STK_YS, vy(item_verts(item), 0), vy(item_verts(item), 1));
            ovlc_8011CE80(&g, res, A_STK_XS, A_STK_YS, 0, 80);
        }
    } else {
        g = a1 + 24;
        gfx_prim_gray(a1 + 16, mem_u8(item + IT_87), mem_u8(item + IT_ALPHA));
        span_set(A_STK_XS, vx(item_verts(item), 0), vx(item_verts(item), 1));
        span_set(A_STK_YS, vy(item_verts(item), 0), vy(item_verts(item), 1));
        tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
        if (mem_u8(A_EDIT_NAME + 54u * (u32)r) != 0) {
            ovlc_80122D88(&g, 64, A_STK_XS, A_STK_YS);
            const u32 cmd = g;
            g += 8;
            gfx_prim_gray(cmd, 0, mem_u8(item + IT_ALPHA));
            text_dl_tlut(&g);
            for (s32 k = 0; k < 6; k++) {  // s2
                const u32 res = res_acquire((s32)ovlc_80127120(k + FIELD_FIRST), 0x8030);
                if (res == 0)
                    continue;
                const u32 v = item_verts(item) + 16u * (u32)k;  // vertices 2k+2 (v + 16) and 2k+3 (v + 24)
                mem_w32(A_STK_XS + 0, (u32)(s32)mem_s16(v + 16));
                mem_w32(A_STK_YS + 0, (u32)(s32)mem_s16(v + 18));
                const s32 x1 = mem_s16(v + 24);
                mem_w32(A_STK_XS + 4, (u32)x1);
                mem_w32(A_STK_YS + 4, (u32)(s32)mem_s16(v + 26));
                mem_w32(A_STK_XS + 4, (u32)(x1 - 4));
                ovlc_8011CE80(&g, res, A_STK_XS, A_STK_YS, 0, mem_s16(item_verts(item) + 16u * (u32)k + 28));
            }
        } else {
            ovlc_80122D88(&g, 67, A_STK_XS, A_STK_YS);
            const u32 cmd = g;
            g += 8;
            gfx_prim_gray(cmd, 0, mem_u8(item + IT_ALPHA));
            text_dl_tlut(&g);
            const u32 res = text_id_resource(0xF196, 0x8030);
            if (res != 0) {
                span_set(A_STK_XS, vx(item_verts(item), 12), vx(item_verts(item), 13));
                span_set(A_STK_YS, vy(item_verts(item), 12), vy(item_verts(item), 13));
                const s32 width = span_fit_center(res, A_STK_XS, 128);
                ovlc_8011CE80(&g, res, A_STK_XS, A_STK_YS, 0, width);
            }
        }
    }
    *dl = g;
}

// N64 0x8012B894: a Pay Per View card entry's result line (entry = 0x800BD5A8 + 34 i, verts the item's vertex
// list), on row y v4.y-v5.y, each piece through 0x8011D5C8 centred (0x8000):
//  - result +30 == 5: "Draw" (text 0xF1B0, flags 48) over x v2.x-v9.x, width 144;
//  - otherwise the winner's name, string_get_a(+32 roster word, (result & 7) - 1 as the attire), flags 0x30 |
//    0x400 when result bit 0x08 is set, over x v3.x-v9.x, width 144; then text 0xF65A (flags 48; a string-file
//    text, not read) over x v14.x-v2.x, width 96.
// So result's low 3 bits hold the winner's attire + 1 (0 = no result yet, see nm_ovlc_17.cpp's +30 test) and 5 a
// draw; what bit 0x08's text flag 0x400 changes is not known.
void ppv_entry_result_draw(u32 *dl, u32 verts, u32 entry) {
    u32 g = *dl;  // sp+48
    mem_w32(A_STK_YS + 0, (u32)vy(verts, 4));  // sp+40
    mem_w32(A_STK_YS + 4, (u32)vy(verts, 5));
    const u32 res = mem_u8(entry + PE_RESULT);  // s0
    if (res == 5) {
        span_set(A_STK_XS, vx(verts, 2), vx(verts, 9));  // sp+32
        ovlc_8011D5C8(&g, (s32)text_id_string(0xF1B0), 48, A_STK_XS, A_STK_YS, 0x8000, 144);  // "Draw"
    } else {
        const s32 tflags = ((res & 8) != 0 ? 0x430 : 0) | 0x30;
        span_set(A_STK_XS, vx(verts, 3), vx(verts, 9));
        const u32 name = string_get_a(mem_u16(entry + PE_WINNER), (s32)(res & 7) - 1);
        ovlc_8011D5C8(&g, (s32)name, tflags, A_STK_XS, A_STK_YS, 0x8000, 144);
        span_set(A_STK_XS, vx(verts, 14), vx(verts, 2));
        ovlc_8011D5C8(&g, (s32)text_id_string(0xF65A), 48, A_STK_XS, A_STK_YS, 0x8000, 96);
    }
    *dl = g;
}

// N64 0x8012B9E8: a Pay Per View card entry's wrestler names (entry = 0x800BD5A8 + 34 i; called by 0x8012C85C,
// the card list row). The match kind (+14, match_rules.md's PPV kinds) picks a layout of 4-byte {x0, x1, y0, y1}
// vertex-index entries and a name count (jump table 0x80154FB8 on kind - 1):
//   1 tag, 7 ladder tag, 14 ironman tag               -> 0x8014E498, 4 names
//   2 Royal Rumble                                    -> 0x8014E450, 4
//   3 triple threat, 4 handicap, 8 / 9 ladder triple / handicap, 15 / 16 ironman triple / handicap
//                                                     -> 0x8014E460, 3
//   10 guest referee single                           -> 0x8014E46C, 3
//   11 guest referee triple                           -> 0x8014E478, 4
//   12 guest referee handicap                         -> 0x8014E488, 4
//   anything else (0 single, 5 cage, 6 ladder, 13 ironman single) -> 0x8014E448, 2
// Name k: string_get(wrestlers[k] (s16 +2 + 2k), attires[k] & 3 (+10 + k)), box x (v[e0].x, v[e1].x), y
// (v[e2].y, v[e3].y), drawn by 0x8011D5C8 (flags 48, centred 0x8000 within 96).
void ppv_entry_names_draw(u32 *dl, u32 verts, u32 entry) {
    u32 g = *dl;  // sp+48
    u32 layout;   // s2
    s32 count;    // s3
    switch (mem_u8(entry + PE_KIND)) {
    case 1: case 7: case 14:
        layout = A_LAYOUT_TAG; count = 4; break;
    case 2:
        layout = A_LAYOUT_RUMBLE; count = 4; break;
    case 3: case 4: case 8: case 9: case 15: case 16:
        layout = A_LAYOUT_3; count = 3; break;
    case 10:
        layout = A_LAYOUT_REF1; count = 3; break;
    case 11:
        layout = A_LAYOUT_REF3; count = 4; break;
    case 12:
        layout = A_LAYOUT_REFH; count = 4; break;
    default:  // 5, 6, 13 and out of range (0 or above 16)
        layout = A_LAYOUT_2; count = 2; break;
    }
    for (s32 k = 0; k < count; k++) {  // s1 (the original also tests count == 0 first)
        const u32 e = layout + 4u * (u32)k;
        mem_w32(A_STK_XS + 0, (u32)vx(verts, mem_u8(e + 0)));  // sp+32
        mem_w32(A_STK_XS + 4, (u32)vx(verts, mem_u8(e + 1)));
        mem_w32(A_STK_YS + 0, (u32)vy(verts, mem_u8(e + 2)));  // sp+40
        mem_w32(A_STK_YS + 4, (u32)vy(verts, mem_u8(e + 3)));
        const u32 name = string_get(mem_s16(entry + PE_WRESTLERS + 2u * (u32)k), mem_u8(entry + PE_ATTIRES + (u32)k) & 3);
        ovlc_8011D5C8(&g, (s32)name, 48, A_STK_XS, A_STK_YS, 0x8000, 96);
    }
    *dl = g;
}

}  // namespace nm
