// ovl_c 0x8011F60C-0x8012096C (menus, match set-up): menu item drawers called from menu_item_draw_kind (0x80106B14)
// by the item's kind byte: 0x32 the roster-group picker, 0x21 the match-category panel, 0x24 nothing, 0x73 / 0x74 the
// post-match results table (one slot's column / the row labels), 0x75 a texture band, 0x79 an empty list loop; plus
// a record-row drawer (a name or team, a date, a rank and a count). Static port from the asm (ovl_c IDA build), not
// yet run against a recording.
#include "nm_ovlc_22.h"
#include "nm_libultra.h"            // virt_to_phys
#include "nm_main_attires.h"        // wrestler_roster_word, string_get, string_get_a
#include "nm_main_text_objects.h"   // text_dl_tlut
#include "nm_ovla_01.h"             // tab16_offsets_apply
#include "nm_ovla_04.h"             // text_id_load_bitmap, text_id_resource, text_id_string, date_text
#include "nm_ovla_05.h"             // res_acquire, res_acquire_number
#include "nm_ovla_06.h"             // dl_load_tex_id, dl_load_tex_id_rows
#include "nm_ovla_07.h"             // dl_load_text_bitmap
#include "nm_ovlc_04.h"             // slot_match_outcome

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_TALLIES = 0x800A3DC0,       // 28 bytes a slot (results tallies, nm_frame.cpp): u8 +0, u8 +1 (both set: the slot's
                                  // stats show "0/0", 0x80138D10), s32 +0x18 the entrant the slot holds
    A_A3EE0 = 0x800A3EE0,         // 52-byte records, u16 +0 a count (read by kind 0x79's empty loop only)
    A_ROSTER_BANK = 0x800A9358,   // u8[101]: each entrant's bank / attire (string_get's second argument)
    A_FRAME_COUNT = 0x800A9580,   // s16 here (lh): the menu loop's frame counter
    A_ROSTER_ID = 0x800BD4D0,     // u16[101]: each entrant's roster name id
    // ovl_c data
    A_SLOT_TEX = 0x80147F62,      // u16[4]: per-slot results banner texture 0x4594-0x4597
    A_BAND_TEX = 0x8014E508,      // u16[4]: kind 0x75's texture by item +98 bits 2-3 (image: 0xFB00, 0, 0xFFFF, 0xFFFF)
    A_PULSE_TAB = 0x8014FC48,     // s32[16]: 1 1 2 2 3 3 2 2 1 1 0 0 0 0 0 0 (category panel pulse)
    A_STR_SLASH = 0x80154E20,     // "/"
    A_STR_DASH = 0x80154E24,      // "#4-#4" (a dash in the menu font; shown for negative stats)
    // ovl_c bss
    A_DL2 = 0x80158328,           // u32: the current second buffer (vertex pool; nm_ovlc_03.cpp)
    A_GROUP_LIST = 0x8015B8A0,    // u16[]: the roster groups listed by the picker (filled at run time)
    A_STATS = 0x8015B930,         // 44 bytes a slot: 10 s32 results-table values (filled by 0x80138D10)
    // Stand-ins for the originals' stack arrays (the callees take N64 addresses). Not overlapping the other
    // stand-ins (0x807FE000.., 0x807FF000..+0x110, 0x807FF480.., 0x807FF600.., 0x807FFA00.., 0x807FFC00, 0x807FFE00).
    A_PK_XS = 0x807FFD00,         // roster_group_picker_draw sp+32 (xs), sp+40 (ys)
    A_PK_YS = 0x807FFD08,
    A_SC_XS = 0x807FFD10,         // results_stat_cell_draw sp+32 (xs), sp+40 (ys), sp+48 (the "/" xs)
    A_SC_YS = 0x807FFD18,
    A_SC_X2 = 0x807FFD20,
    A_SL_XS = 0x807FFD28,         // results_slot_column_draw sp+32 (xs), sp+40 (ys)
    A_SL_YS = 0x807FFD30,
    A_RL_XS = 0x807FFD38,         // results_row_labels_draw sp+32 (xs), sp+40 (ys)
    A_RL_YS = 0x807FFD40,
    A_RF_XS = 0x807FFD48,         // record_row_fields_draw sp+24 (xs)
    A_RR_XS = 0x807FFD50,         // record_row_draw sp+24 (xs), sp+32 (ys)
    A_RR_YS = 0x807FFD58,
};

// An item record (136 bytes; nm_ovlc_02.cpp): the fields this file uses.
enum : u32 {
    IT_SLIDE = 72,      // s16: slide / open amount (kind 0x32: 0 = fully open, else the open fraction of 127)
    IT_84 = 84,         // s16: a per-item counter (low nibble: the category pulse phase)
    IT_ALPHA = 86,      // u8
    IT_87 = 87,         // u8: 128 or 0 (the grey level of the selected text)
    IT_KIND = 96,       // u16: kind (high byte) and parameter (low byte)
    IT_98 = 98,         // u16
    IT_MODEL = 104,     // u32: model; +4 its vertex list (8-byte vertices, s16 x at +0, s16 y at +2)
    IT_COUNT0 = 116,    // s16: kind 0x32: groups in column 0 (column 1 at +118)
    IT_SEL = 122,       // s16: kind 0x32: the selected list index
};

// Model vertex n's x / y (8-byte vertices).
inline s32 vx(u32 verts, u32 n) { return mem_s16(verts + 8u * n + 0); }
inline s32 vy(u32 verts, u32 n) { return mem_s16(verts + 8u * n + 2); }
inline void w32(u32 a, s32 v) { mem_w32(a, (u32)v); }
inline void put2(u32 a, s32 v0, s32 v1) { w32(a, v0); w32(a + 4, v1); }

constexpr f64 K_1_127 = 0.007874015748031496;   // 0x80154DF0 / 0x80154E18 (1 / 127)

} // namespace

// N64 0x8011F60C: kind 0x32, the roster-group picker (IDA func_8011F60C). `param` is the kind's low byte.
// Writes G_SETCOMBINE 0xFC5196A3 / 0x112CFE7F, then:
// - param & 0x80 (the list is open): for column c = 0, 1 (s16 counts at +116 / +118) and row r: every listed group
//   except the selected list index (+122; index = count0 * c + r) gets G_SETPRIMCOLOR (128, alpha +86), texture 83
//   (a name plate) and its name drawn by 0x8011F4AC at offset (c * 131.6 * s / 127, r * 16 * s / 127), s = +72 (0 or
//   less: +127), the group from the list 0x8015B8A0 (u16, running index). The selected cell's offset comes from
//   +122 / count0 and +122 % count0; its group is 0x8015B8A0[+122]. Only when +72 is 0 (fully open) the cursor frame
//   0x8011ECC0(+84) goes round model vertices 1-2 moved by that offset.
// - otherwise (closed): G_SETPRIMCOLOR (0, alpha), the two arrows (textures 0x45AD over vertices 0-1, 0x45AC over
//   vertices 2-3) bobbing with the frame counter 0x800A9580 (tab16_offsets_apply), each drawn only once loaded; the
//   group is param & 0x1F at offset 0.
// Finally G_SETPRIMCOLOR (+87, alpha) and the group's name (0x8011F4AC; a2 = +84, not read by it).
void roster_group_picker_draw(u32 *dl, u32 item, s32 param) {
    const u32 verts = mem_u32(mem_u32(item + IT_MODEL) + 4);  // s7
    const u32 g0 = *dl;
    mem_w32(g0 + 4, 0x112CFE7F);  // G_SETCOMBINE
    mem_w32(g0 + 0, 0xFC5196A3);
    u32 g;
    s32 group, dx, dy;  // s5, s0, s1
    if (param & 0x80) {
        g = g0 + 8;
        s32 scale = mem_s16(item + IT_SLIDE);  // s6
        if (scale <= 0)
            scale += 127;
        s32 n = 0;  // s5: running list index
        for (s32 col = 0; col < 2; col++) {
            const u32 cnt_at = item + IT_COUNT0 + 2u * (u32)col;  // s4 + 116
            if (mem_s16(cnt_at) <= 0)
                continue;
            u32 tab = A_GROUP_LIST + 2u * (u32)n;  // s1
            s32 row = 0;                           // s0
            do {
                if (mem_s16(item + IT_COUNT0) * col + row != mem_s16(item + IT_SEL)) {
                    const u32 cmd = g;
                    g += 8;
                    ovlc_8011BD60(cmd, 128, mem_u8(item + IT_ALPHA));
                    dl_load_tex_id(&g, 83);  // result not used
                    const f64 s = (f64)scale;
                    const f64 colw = s * 131.6;          // 0x80154DF8
                    f64 x = (f64)col * colw;
                    const f64 rowh = s * 16.0;           // 0x80154E00
                    x = x * K_1_127;
                    f64 y = (f64)row * rowh;
                    y = y * K_1_127;
                    ovlc_8011F4AC(&g, item, 0, mem_u16(tab), (s32)x, (s32)y);  // trunc.w.d
                }
                row++;
                tab += 2;
                n++;
            } while (row < mem_s16(cnt_at));
        }
        const s32 sel = mem_s16(item + IT_SEL);
        const s32 cnt0 = mem_s16(item + IT_COUNT0);
        const s32 q = sel / cnt0;  // div (the original traps on 0)
        const s32 r = sel % cnt0;
        const f64 s = (f64)scale;
        const f64 colw = s * 131.6;  // 0x80154E08
        f64 x = (f64)q * colw;
        const f64 rowh = s * 16.0;   // 0x80154E10
        x = x * K_1_127;             // 0x80154E18
        f64 y = (f64)r * rowh;
        y = y * K_1_127;
        group = mem_u16(A_GROUP_LIST + (u32)(sel * 2));
        dx = (s32)x;
        dy = (s32)y;
        if (mem_s16(item + IT_SLIDE) == 0) {
            w32(A_PK_XS + 0, vx(verts, 1) + dx);
            w32(A_PK_XS + 4, vx(verts, 2) + dx);
            w32(A_PK_YS + 0, vy(verts, 2) + dy);
            w32(A_PK_YS + 4, vy(verts, 1) + dy);
            ovlc_8011ECC0(&g, mem_s16(item + IT_84), A_PK_XS, A_PK_YS);
        }
    } else {
        g = g0 + 16;
        ovlc_8011BD60(g0 + 8, 0, mem_u8(item + IT_ALPHA));
        if (dl_load_tex_id(&g, 17837) != 0) {  // 0x45AD: an arrow
            w32(A_PK_XS + 0, vx(verts, 0));
            w32(A_PK_YS + 0, vy(verts, 0));
            w32(A_PK_XS + 4, vx(verts, 1));
            w32(A_PK_YS + 4, vy(verts, 1));
            tab16_offsets_apply(mem_s16(A_FRAME_COUNT), A_PK_XS, A_PK_YS);
            ovlc_8011CA60(&g, A_PK_XS, A_PK_YS, 0, 0, 16, 16);
        }
        if (dl_load_tex_id(&g, 17836) != 0) {  // 0x45AC: the other arrow
            w32(A_PK_XS + 0, vx(verts, 2));
            w32(A_PK_YS + 0, vy(verts, 2));
            w32(A_PK_XS + 4, vx(verts, 3));
            w32(A_PK_YS + 4, vy(verts, 3));
            tab16_offsets_apply(mem_s16(A_FRAME_COUNT), A_PK_XS, A_PK_YS);
            ovlc_8011CA60(&g, A_PK_XS, A_PK_YS, 0, 0, 16, 16);
        }
        dy = 0;
        dx = 0;
        group = param & 0x1F;
    }
    const u32 cmd = g;
    g += 8;
    ovlc_8011BD60(cmd, mem_u8(item + IT_87), mem_u8(item + IT_ALPHA));
    ovlc_8011F4AC(&g, item, mem_s16(item + IT_84), group, dx, dy);
    *dl = g;
}

// N64 0x8011FA20: kind 0x21, the match-category panel. Brightness 255 while the kind's low nibble is set, else it
// pulses 255 - 24 * {1 1 2 2 3 3 2 2 1 1 0 ...}[+84 & 0xF] (0x8014FC48); then text_dl_tlut, the panel
// (0x8011649C(+87, alpha, brightness)) and G_SETOTHERMODE_H 0xE3000C00 / 0x00080000 (texture perspective on).
void category_panel_draw(u32 *dl, u32 item) {
    u32 g = *dl;
    s32 bright;  // s1
    if (mem_u16(item + IT_KIND) & 0xF)
        bright = 255;
    else
        bright = 255 - mem_s32(A_PULSE_TAB + 4u * (mem_u16(item + IT_84) & 0xF)) * 24;
    text_dl_tlut(&g);
    ovlc_8011649C(&g, mem_u8(item + IT_87), mem_u8(item + IT_ALPHA), bright);
    const u32 c = g;
    g += 8;
    mem_w32(c + 0, 0xE3000C00);  // G_SETOTHERMODE_H (G_MDSFT_TEXTPERSP)
    mem_w32(c + 4, 0x00080000);  // G_TP_PERSP
    *dl = g;
}

// N64 0x8011FADC: kind 0x24, draws nothing (*dl = *dl).
void menu_item_draw_none(u32 *dl, u32 item) {
    (void)item;
    *dl = *dl;
}

// N64 0x8011FAF0: one cell of the results table: `value` in row `row` (0-9) of a slot's column (model vertices
// `verts`; the row's y band is vertices 1-2's y + 12 * row). A positive value with bit 0x1000000 is a pair: a "/"
// (0x80154E20) over vertices 6-7's x, then the low part (value & 0x3FFFF) between vertex 0 and 6's x and the high part
// ((value >> 6) & 0x3FFFF) between 7 and 1's x, each & 0x3F outside row 9, at least 35 wide. Otherwise one value over
// vertices 0-1's x, at least 80 wide: negative shows a dash (0x80154E24). Numbers are text keys n | 0xC0000000; row 9
// shows text id n instead (0x80112BD0). Each text is drawn by 0x8011CA60 with tex s from the width down to 0, t 0-14.
void results_stat_cell_draw(u32 *dl, s32 value, s32 row, u32 verts) {
    u32 g = *dl;  // sp+56
    w32(A_SC_YS + 0, vy(verts, 1) + row * 12);
    w32(A_SC_YS + 4, vy(verts, 2) + row * 12);
    s32 part, end;  // s2, s6
    if (value > 0 && (value & 0x1000000)) {
        w32(A_SC_X2 + 0, vx(verts, 6));
        w32(A_SC_X2 + 4, vx(verts, 7));
        if (dl_load_text_bitmap(&g, (s32)A_STR_SLASH, (s32)0x80000030) != 0)
            ovlc_8011CA60(&g, A_SC_X2, A_SC_YS, 0, 0, 14, 14);
        part = 0;
        end = 2;
    } else {
        part = 2;
        end = 3;
    }
    for (; part < end; part++) {
        w32(A_SC_XS + 0, vx(verts, 0));
        w32(A_SC_XS + 4, vx(verts, 1));
        s32 v;      // s0
        s32 width;  // s1
        if (part == 2) {
            v = value;
            width = 80;
        } else {
            if (part != 0) {
                v = (s32)(((u32)value >> 6) & 0x3FFFF);
                w32(A_SC_XS + 0, mem_s32(A_SC_X2 + 4));
            } else {
                v = value & 0x3FFFF;
                w32(A_SC_XS + 4, mem_s32(A_SC_X2 + 0));
            }
            if (row != 9)
                v &= 0x3F;
            width = 35;
        }
        s32 key;
        if (v < 0)
            key = (s32)A_STR_DASH;
        else if (row == 9)
            key = (s32)ovlc_80112BD0(v);
        else
            key = (s32)((u32)v | 0xC0000000u);
        const u32 slot = dl_load_text_bitmap(&g, key, (s32)0x80000032);
        if (slot == 0)
            continue;
        if (v < 0 || !(mem_s16(slot + 16) < width))
            width = mem_s16(slot + 16);
        ovlc_8011CA60(&g, A_SC_XS, A_SC_YS, width, 0, 0, 14);
    }
    *dl = g;
}

// N64 0x8011FD1C: kind 0x73, one slot's column of the post-match results table (slot = kind & 3; the entrant it held
// is tally +0x18, 0x800A3DD8 + 28 * slot). In order: G_SETCOMBINE; the slot banner (texture 0x4594 + slot, table
// 0x80147F62, alpha * 160 / 256) over vertices 0-5; texture 89 + slot (alpha * 80 / 256) over vertices 8-11; the
// outcome (slot_match_outcome): 1 won text 0xF605 (alpha * 224 / 256), 2 lost 0xF606 (alpha / 2), 3 none; drawn
// rotated 90 degrees (reading downwards) on a 4-vertex quad from the 0x80158328 pool over x vertices 0-1, y vertices
// 1-3; then (prim alpha) text 0xF603 when tally byte +0 is 0, else 0xF604 when byte +1 is set, else 0xF602, over
// vertices 10-11; the entrant's name (0x800BD4D0 / 0x800A9358) over vertices 8-9; the ten stat rows
// (results_stat_cell_draw) from 0x8015B930 + 44 * slot.
// The alpha products are of a u8, so the original's round-toward-zero fix-ups for negatives never apply.
void results_slot_column_draw(u32 *dl, u32 item) {
    const u32 verts = mem_u32(mem_u32(item + IT_MODEL) + 4);           // s2 (reloaded through +104 in places)
    const s32 slot = mem_u16(item + IT_KIND) & 3;                      // s4
    const s32 entrant = mem_s32(A_TALLIES + 0x18 + 28u * (u32)slot);   // s5
    const u32 g0 = *dl;
    mem_w32(g0 + 0, 0xFC5196A3);  // G_SETCOMBINE
    mem_w32(g0 + 4, 0x112CFE7F);
    u32 g = g0 + 16;
    ovlc_8011BD60(g0 + 8, 0, (s32)(((u32)mem_u8(item + IT_ALPHA) * 160) >> 8));
    dl_load_tex_id(&g, mem_u16(A_SLOT_TEX + 2u * (u32)slot));  // result not used
    w32(A_SL_XS + 0, vx(verts, 0));
    w32(A_SL_YS + 0, vy(verts, 0));
    w32(A_SL_XS + 4, vx(verts, 5));
    w32(A_SL_YS + 4, vy(verts, 5));
    ovlc_8011CA60(&g, A_SL_XS, A_SL_YS, 0, 0, 63, 63);
    u32 cmd = g;
    g += 8;
    ovlc_8011BD60(cmd, 0, (s32)(((u32)mem_u8(item + IT_ALPHA) * 80) >> 8));
    dl_load_tex_id(&g, slot + 89);  // result not used
    w32(A_SL_XS + 0, vx(verts, 8));
    w32(A_SL_YS + 0, vy(verts, 8));
    w32(A_SL_XS + 4, vx(verts, 11));
    w32(A_SL_YS + 4, vy(verts, 11));
    ovlc_8011CA60(&g, A_SL_XS, A_SL_YS, 0, 0, 32, 16);
    text_dl_tlut(&g);
    u32 text = 0;
    const s32 outcome = slot_match_outcome((u32)slot);
    if (outcome == 1) {
        cmd = g;
        g += 8;
        ovlc_8011BD60(cmd, 0, (s32)((mem_u8(item + IT_ALPHA) * 224) >> 8));  // sra
        text = 0xF605;
    } else if (outcome == 2) {
        cmd = g;
        g += 8;
        ovlc_8011BD60(cmd, 0, mem_u8(item + IT_ALPHA) >> 1);
        text = 0xF606;
    }
    if (text != 0) {
        const u32 ts = dl_load_text_bitmap(&g, (s32)text_id_string(text), (s32)0x80008000);  // s1
        if (ts != 0) {
            w32(A_SL_XS + 0, vx(verts, 0));
            w32(A_SL_XS + 4, vx(verts, 1));
            w32(A_SL_YS + 0, vy(verts, 1));
            w32(A_SL_YS + 4, vy(verts, 3));
            cmd = g;
            g += 8;
            ovlc_8011BD60(cmd, 0, (s32)(((u32)mem_u8(item + IT_ALPHA) * 80) >> 8));
            const u32 vc = g;
            g += 8;
            mem_w32(vc + 0, 0x01004008);  // G_VTX: 4 vertices to 0-3
            mem_w32(vc + 4, virt_to_phys(mem_u32(A_DL2)));
            const s32 x0 = mem_s32(A_SL_XS + 0), x1 = mem_s32(A_SL_XS + 4);
            const s32 y0 = mem_s32(A_SL_YS + 0), y1 = mem_s32(A_SL_YS + 4);
            // The slot's s16 +14 is its height, +16 its width: s runs down the quad, t across it.
            u32 v = mem_u32(A_DL2);
            mem_w32(A_DL2, v + 16);
            ovlc_8011BF68(v, x0, y0, 0, mem_s16(ts + 14) - 1);
            v = mem_u32(A_DL2);
            mem_w32(A_DL2, v + 16);
            ovlc_8011BF68(v, x1, y0, 0, 0);
            v = mem_u32(A_DL2);
            mem_w32(A_DL2, v + 16);
            ovlc_8011BF68(v, x0, y1, mem_s16(ts + 16) - 1, mem_s16(ts + 14) - 1);
            v = mem_u32(A_DL2);
            mem_w32(A_DL2, v + 16);
            ovlc_8011BF68(v, x1, y1, mem_s16(ts + 16) - 1, 0);
            const u32 q = g;
            g += 8;
            mem_w32(q + 0, 0x07000206);  // F3DEX2 0x07 (two triangles): (0, 1, 3), (0, 3, 2)
            mem_w32(q + 4, 0x00000604);
        }
    }
    cmd = g;
    g += 8;
    ovlc_8011BD60(cmd, 0, mem_u8(item + IT_ALPHA));
    const u32 tally = A_TALLIES + 28u * (u32)slot;
    u32 status;
    if (mem_u8(tally + 0) == 0)
        status = 0xF603;
    else if (mem_u8(tally + 1) == 0)
        status = 0xF602;
    else
        status = 0xF604;
    u32 r = text_id_resource(status, 48);
    if (r != 0) {
        w32(A_SL_XS + 0, vx(verts, 10));
        w32(A_SL_YS + 0, vy(verts, 10));
        w32(A_SL_XS + 4, vx(verts, 11));
        w32(A_SL_YS + 4, vy(verts, 11));
        const s32 w = ovlc_8011CD58(r, A_SL_XS, 96);
        ovlc_8011CE80(&g, r, A_SL_XS, A_SL_YS, 4, w);
    }
    const u32 name = string_get(mem_u16(A_ROSTER_ID + (u32)(entrant * 2)), mem_u8(A_ROSTER_BANK + (u32)entrant));
    r = res_acquire((s32)name, 48);
    if (r != 0) {
        w32(A_SL_XS + 0, vx(verts, 8));
        w32(A_SL_YS + 0, vy(verts, 8));
        w32(A_SL_XS + 4, vx(verts, 9));
        w32(A_SL_YS + 4, vy(verts, 9));
        const s32 w = ovlc_8011CD58(r, A_SL_XS, 96);
        ovlc_8011CE80(&g, r, A_SL_XS, A_SL_YS, 4, w);
    }
    u32 stat = A_STATS + 44u * (u32)slot;
    for (s32 i = 0; i < 10; i++, stat += 4)
        results_stat_cell_draw(&g, mem_s32(stat), i, verts);
    *dl = g;
}

// N64 0x80120288: kind 0x74, the row labels of the results table: G_RDPPIPESYNC, G_SETPRIMCOLOR (0, alpha * 96 /
// 256), G_SETCOMBINE 0xFC51FEA3 / 0x44FE773B, then ten shaded bars (vertices 0-2's x, y + 12 * i - 60; 4 vertices
// each from the 0x80158328 pool, grey 255 at the top-left / bottom-right corners and 0 at the other two), then
// G_RDPPIPESYNC, G_SETCOMBINE 0xFC5196A3 / 0x112CFE7F, G_SETPRIMCOLOR (0, alpha) and the ten labels: texts
// 0xF150-0xF159 over vertices 0-1 at the same y offsets, at most 80 wide.
void results_row_labels_draw(u32 *dl, u32 item) {
    const u32 verts = mem_u32(mem_u32(item + IT_MODEL) + 4);  // reloaded through +104 each time in the original
    const u32 g0 = *dl;
    mem_w32(g0 + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(g0 + 4, 0);
    u32 g = g0 + 16;
    ovlc_8011BD60(g0 + 8, 0, (s32)(((u32)mem_u8(item + IT_ALPHA) * 96) >> 8));
    mem_w32(g + 0, 0xFC51FEA3);  // G_SETCOMBINE
    mem_w32(g + 4, 0x44FE773B);
    g += 8;
    w32(A_RL_XS + 0, vx(verts, 0));
    w32(A_RL_XS + 4, vx(verts, 2));
    s32 d = -60;  // s2
    u32 last = 0; // a3
    for (s32 i = 0; i < 10; i++) {
        w32(A_RL_YS + 0, vy(verts, 0) + d);
        const u32 vc = g;
        g += 8;
        w32(A_RL_YS + 4, vy(verts, 2) + d);
        mem_w32(vc + 0, 0x01004008);  // G_VTX: 4 vertices to 0-3
        mem_w32(vc + 4, virt_to_phys(mem_u32(A_DL2)));
        const u32 v = mem_u32(A_DL2);
        mem_w32(A_DL2, v + 16);
        ovlc_8011C128(v, mem_s32(A_RL_XS + 0), mem_s32(A_RL_YS + 0), mem_s32(A_RL_XS + 4), mem_s32(A_RL_YS + 4), 0,
                      255);
        d += 12;
        mem_w32(A_DL2, mem_u32(A_DL2) + 48);
        last = g;
        g += 8;
        mem_w32(last + 4, 0x00000604);
        mem_w32(last + 0, 0x07000206);  // F3DEX2 0x07 (two triangles): (0, 1, 3), (0, 3, 2)
    }
    mem_w32(last + 8, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(last + 12, 0);
    mem_w32(last + 16, 0xFC5196A3);  // G_SETCOMBINE
    mem_w32(last + 20, 0x112CFE7F);
    g = last + 32;
    ovlc_8011BD60(last + 24, 0, mem_u8(item + IT_ALPHA));
    d = -60;  // s0
    for (s32 i = 0; i < 10; i++, d += 12) {
        const u32 ts = text_id_load_bitmap(&g, (u32)(i + 0xF150), 48);
        if (ts != 0) {
            w32(A_RL_XS + 0, vx(verts, 0));
            w32(A_RL_XS + 4, vx(verts, 1));
            w32(A_RL_YS + 0, vy(verts, 0) + d);
            w32(A_RL_YS + 4, vy(verts, 1) + d);
            ovlc_8011CE80(&g, ts, A_RL_XS, A_RL_YS, 4, 80);
        }
    }
    *dl = g;
}

// N64 0x80120530: kind 0x75: G_SETCOMBINE, a 64-row band (rows (+98 & 3) * 64) of texture 0x8014E508[(+98 >> 2) & 3]
// (dl_load_tex_id_rows; result not used), then a quad on vertices already loaded: 0-3 when the kind's bit 0 is set
// (0x07000206 / 0x604: (0, 1, 3), (0, 3, 2)), else 4-7 (0x07080A0E / 0x00080E0C: (4, 5, 7), (4, 7, 6)).
void tex_band_quad_draw(u32 *dl, u32 item) {
    const u32 g0 = *dl;
    const u32 w98 = mem_u16(item + IT_98);
    u32 g = g0 + 8;
    mem_w32(g0 + 4, 0x112CFE7F);  // G_SETCOMBINE
    mem_w32(g0 + 0, 0xFC5196A3);
    dl_load_tex_id_rows(&g, (s32)((w98 & 3) << 6), 64, mem_u16(A_BAND_TEX + ((w98 >> 1) & 6)));
    const u32 c = g;
    g += 8;
    if (mem_u16(item + IT_KIND) & 1) {
        mem_w32(c + 0, 0x07000206);
        mem_w32(c + 4, 0x00000604);
    } else {
        mem_w32(c + 0, 0x07080A0E);
        mem_w32(c + 4, 0x00080E0C);
    }
    *dl = g;
}

// N64 0x8012060C: the fields of a record row (y band `ys`, an N64 address of two s32 words): the rank text
// (0x80112F1C(rank): empty for 0, "--" from 100) over x vertices 0 / 10, at most 32 wide; the date rec u16 +0
// (date_text) over x vertices 6-7, at most 64 wide; and when rec u16 +6 is non-zero its number over x vertices 8-9,
// at most 32 wide. Each one only once its resource is ready.
void record_row_fields_draw(u32 *dl, u32 verts, u32 ys, u32 rec, s32 rank) {
    u32 g = *dl;  // sp+32
    u32 r = res_acquire((s32)ovlc_80112F1C(rank), 48);
    if (r != 0) {
        w32(A_RF_XS + 0, vx(verts, 0));
        w32(A_RF_XS + 4, vx(verts, 10));
        ovlc_8011CE80(&g, r, A_RF_XS, ys, 0, 32);
    }
    r = res_acquire((s32)date_text(mem_u16(rec + 0), 0), 48);
    if (r != 0) {
        w32(A_RF_XS + 0, vx(verts, 6));
        w32(A_RF_XS + 4, vx(verts, 7));
        ovlc_8011CE80(&g, r, A_RF_XS, ys, 0, 64);
    }
    const u32 n = mem_u16(rec + 6);
    if (n != 0) {
        r = res_acquire_number((s32)n, 2224);
        if (r != 0) {
            w32(A_RF_XS + 0, vx(verts, 8));
            w32(A_RF_XS + 4, vx(verts, 9));
            ovlc_8011CE80(&g, r, A_RF_XS, ys, 0, 32);
        }
    }
    *dl = g;
}

// N64 0x8012073C: one record row (no direct caller in ovl_c; perhaps through a pointer, or unused). `rec` is an 8-byte
// record: u16 +0 a date, u8 +2 / +3 wrestlers (+3 = 0: a single), u8 +4 / +5 their banks, u16 +6 a count. The row's y
// band is vertices 0 / 9's y + dy. Writes G_SETCOMBINE; when mark >= 0 a highlight bar (G_SETPRIMCOLOR (128, alpha),
// texture 0x4593 for mark 0, else 76, over x vertices 0 / 9; then G_RDPPIPESYNC and G_SETPRIMCOLOR (0, alpha));
// text_dl_tlut; the rank, date and count (record_row_fields_draw); the name (one wrestler's short name, or both names
// joined by 0x8011298C) over x vertices 3-5, at most 96 wide. A title-history row is a guess.
void record_row_draw(u32 *dl, u32 item, u32 verts, u32 rec, s32 dy, s32 rank, s32 mark) {
    const u32 g0 = *dl;
    mem_w32(g0 + 0, 0xFC5196A3);  // G_SETCOMBINE
    mem_w32(g0 + 4, 0x112CFE7F);
    w32(A_RR_YS + 0, vy(verts, 0) + dy);
    w32(A_RR_YS + 4, vy(verts, 9) + dy);
    u32 g = g0 + 8;  // sp+40
    if (mark >= 0) {
        g = g0 + 16;
        ovlc_8011BD60(g0 + 8, 128, mem_u8(item + IT_ALPHA));
        w32(A_RR_XS + 0, vx(verts, 0));
        w32(A_RR_XS + 4, vx(verts, 9));
        ovlc_80122D88(&g, mark == 0 ? 17811 : 76, A_RR_XS, A_RR_YS);  // 0x4593 / 76
        const u32 c = g;
        mem_w32(c + 0, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(c + 4, 0);
        g = c + 16;
        ovlc_8011BD60(c + 8, 0, mem_u8(item + IT_ALPHA));
    }
    text_dl_tlut(&g);
    record_row_fields_draw(&g, verts, A_RR_YS, rec, rank);
    u32 name;
    if (mem_u8(rec + 3) != 0) {
        const u32 a = string_get(wrestler_roster_word(mem_u8(rec + 2)), mem_u8(rec + 4));
        const u32 b = string_get(wrestler_roster_word(mem_u8(rec + 3)), mem_u8(rec + 5));
        name = ovlc_8011298C(a, b);
    } else {
        name = string_get_a(wrestler_roster_word(mem_u8(rec + 2)), mem_u8(rec + 4));
    }
    const u32 r = res_acquire((s32)name, 48);
    if (r != 0) {
        w32(A_RR_XS + 0, vx(verts, 3));
        w32(A_RR_XS + 4, vx(verts, 5));
        ovlc_8011CE80(&g, r, A_RR_XS, A_RR_YS, 0, 96);
    }
    *dl = g;
}

// N64 0x80120918: kind 0x79: a loop with an empty body over min(n, 6) entries, n = u16 +0 of the 52-byte record
// 0x800A3EE0 + 52 * (kind & 0x7F); *dl is written back unchanged when n != 0. Draws nothing (its body was compiled
// out).
void menu_item_draw_empty_list(u32 *dl, u32 item) {
    const u32 n = mem_u16(A_A3EE0 + 52u * (mem_u16(item + IT_KIND) & 0x7Fu));
    const u32 g = *dl;
    if (n != 0) {
        s32 i = (n < 7) ? (s32)n - 1 : 5;
        while (i >= 0)
            i--;
        *dl = g;
    }
}

}  // namespace nm
