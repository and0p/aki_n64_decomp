// ovl_c 0x80115E0C-0x8011722F (menus, match set-up): the versus card shown before a match (backing panel, the sides'
// names laid out by match category, the VS sprite and the title belt) and one row of a match list / result line
// (two sides' names, end caps, WIN / LOSE words, the finish time and how it ended, or the controller icons).
// Static port from the asm (ovl_c IDA build), not yet run against a recording.
//
// Display lists: `dl` points at a display-list cursor (an N64 address); every function copies it to a local, appends
// words with mem_w32 and stores it back. Segment-0 addresses (0x000F3780 ...) are physical: 0x800F3780 is ovl_a's
// 2D set-up list, 0x800F3748 / 0x800F37B0 its companions (begin / end, as the other ovl_a ports name them).
#include "nm_ovlc_14.h"
#include "nm_ovlc_04.h"             // slot_short_name, slot_name, entrant_name, side_byte3
#include "nm_ovla_02.h"             // vtx_quad_emit
#include "nm_ovla_03.h"             // sprite_file_draw
#include "nm_ovla_04.h"             // text_id_string, text_id_copy, time_mmss_text
#include "nm_ovla_06.h"             // dl_load_tex_id
#include "nm_main_text.h"           // text_next_line
#include "nm_main_text_objects.h"   // text_dl_tlut
#include "nm_strings.h"             // string_get

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_LINEUP_COUNT = 0x800457AC,  // s32: King of the Ring: the match being played (the final is A_ENTRANTS_N - 2)
    A_FALL_MINUTES = 0x800A84C0,  // s16 [12-byte fall records]: +0 minutes, +2 seconds of each fall of the last match
    A_MATCHES = 0x800A84F8,       // 8-byte match records: u8 +0 minutes, u8 +1 seconds, s8 +2 result code,
                                  // u16 +4 result text (+240; < 240 none), s8 +6 / +7 the two entrants
    A_FALL_COUNT = 0x800A8784,    // s16: falls recorded in the last match
    A_NAMES24 = 0x800A87CA,       // 24-byte name records (mode 15's sides; indexed by entrant or via A_SIDE_MAP)
    A_ENTRANTS_N = 0x800A958A,    // s16: entrants in the bracket
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md: 0x01 single, 0x02 tag, 0x04 triple
                                  // threat, 0x08 handicap, 0x10 cage, 0x80 guest referee, 0x200 Royal Rumble)
    A_SIDE_A = 0x800A958E,        // s16: side A's entrant of the match being played
    A_SIDE_B = 0x800A9590,        // s16: side B's entrant
    A_SIDE_MAP = 0x800A9808,      // u8[]: entrant -> name record (mode 15 when A_ENTRANTS_N != 2)
    A_TITLE = 0x800AA084,         // s32: the title at stake (-1 none)
    A_STYLE = 0x800BD5A0,         // u8: the arena / font id elsewhere; here picks the panel layout (0-3) and belt x
    // between ovl_a and the overlay slot (bss; written by the match-return code)
    A_LAST_NAME_ID = 0x80105EA0,  // u16[4]: the last match's four slots' name ids (guess from use: string_get name)
    A_LAST_NAME_BANK = 0x80105A30,  // u8[4]: their name banks
    // ovl_c data
    A_RESULT_TEXT = 0x801582C0,   // s32: the result text index of the last match (ovlc_80109EF8 of the cause word)
    A_RESULT_CODE = 0x8015B810,   // s32: the result code of the last match (ovlc_80138360; 1 side A won, 2 side B, ...)
    A_RESULT_SEEN = 0x8014A5A8,   // u8: set to 1 once a row with a result is drawn (a guess: "results shown")
    A_VS_SPRITE = 0x80147F7A,     // u16: a sprite / texture file id (0x4589 = 17801 in the image): the VS sprite on
                                  // the card and the texture of a row's middle box
    A_RESULT_POS = 0x80148BD8,    // s16 x, s16 y [4]: result word positions (52,0) (428,0) (52,-8) (52,8)
    A_CAP_TEX = 0x00148BEC,       // physical: the 16 x 32 end-cap texture (CI, loaded as 16-bit)
    A_PANEL_LAYOUTS = 0x801497FC, // u32[4]: panel layout per A_STYLE (12-byte records, see vs_card_panel_draw)
    A_PANEL_QUAD_DL = 0x0014A568, // physical: list that draws a flat quad from the 4 modified vertices
    A_BELT_X = 0x80149D68,        // s32 [title][10 by A_STYLE]: the belt sprite's x (0 = none)
    A_BELT_X_KOTR = 0x80149E80,   // the same for King of the Ring's final
};

// The name layouts of vs_card_names_draw: 4-byte entries {s8 dx, s8 dy, u16 text flags}, ended by flags 0.
enum : u32 {
    T_SINGLE = 0x80148CF8,        // 0x11 single / cage: (-24,35) left, (24,35) right
    T_TRIPLE = 0x80148D04,        // 0x04 triple threat: (-24,45) (0,27) (24,45)
    T_HANDICAP = 0x80148D14,      // 0x08 handicap: (-24,30) (-24,45) left, (24,38) right
    T_TAG = 0x80148D24,           // 0x02 tag: two left (-24,30) (-24,45), two right (24,30) (24,45)
    T_OTHER = 0x80148D38,         // anything else: as tag
    T_MODE15 = 0x80148D4C,        // game mode 15: {dx, dy, u16 extra dy} x 2: (-24,-40,+20) and (24,24,+20)
    T_REF_SINGLE = 0x80148D58,    // guest referee 0x81: referee text (-3,24,0x91), (-24,45) (24,45), (3,24,0xA1)
    T_REF_TRIPLE = 0x80148D6C,    // guest referee, no 0x01 / 0x08: (-3,24) (-24,55) (0,40) (24,55) (3,24)
    T_REF_HANDICAP = 0x80148D84,  // guest referee 0x88: (-3,24) (-24,40) (-24,55) (24,48) (3,24)
};

inline void dl_put(u32 p, u32 w0, u32 w1) {
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}

// A 10.2 screen coordinate in the low half of a G_MODIFYVTX XY word: ((v << 18) >> 16), 14 bits.
inline u32 xy_lo(s32 v) { return ((u32)v << 18) >> 16; }

}  // namespace

// N64 0x80115E0C: the versus card's names around (x, y), drawn with ovlc_801158A8 (flags 0x11 / 0x21 left / right
// column, 0x01 centred, 0x80 the referee colour; width 150).
//  - Game mode 15 (ovlc_801091F0): two headings from the 24-byte name records A_NAMES24, for side A / B (0x800A958E /
//    0x800A9590; through the map 0x800A9808 unless A_ENTRANTS_N is 2), at T_MODE15's two points (flags 17 / 33),
//    then under each the slots' names (width 172, flags 16 / 32): category bit 0x01 the short names of slots 0 / 1,
//    else the pairs slot 0 + 1 and slot 2 + 3 joined by ovlc_8011298C.
//  - Otherwise up to five names at a table picked by the category: guest referee (0x80) T_REF_SINGLE (0x01),
//    T_REF_HANDICAP (0x08) or T_REF_TRIPLE; else T_SINGLE (0x11), T_TAG (0x02), T_TRIPLE (0x04), T_HANDICAP (0x08),
//    T_OTHER. Entry i shows slot i's short name; with a guest referee entry 0 is text 0xF0EF right-aligned at x-3
//    (the referee label, a guess) and entry i shows slot i - 1, the last (x+3, left-aligned) being the referee.
void vs_card_names_draw(u32 *dl, s32 x, s32 y) {
    u32 cur = *dl;  // sp+24
    if (ovlc_801091F0() == 15) {
        const u32 t = T_MODE15;
        u32 head_a, head_b;
        if (mem_s16(A_ENTRANTS_N) == 2) {
            head_a = (u32)(s32)mem_s16(A_SIDE_A) * 24u + A_NAMES24;
            head_b = (u32)(s32)mem_s16(A_SIDE_B) * 24u + A_NAMES24;
        } else {
            head_a = (u32)mem_u8(A_SIDE_MAP + (u32)(s32)mem_s16(A_SIDE_A)) * 24u + A_NAMES24;
            head_b = (u32)mem_u8(A_SIDE_MAP + (u32)(s32)mem_s16(A_SIDE_B)) * 24u + A_NAMES24;
        }
        ovlc_801158A8(&cur, head_a, x + mem_s8(t + 0), y + mem_s8(t + 1), 150, 17);
        ovlc_801158A8(&cur, head_b, x + mem_s8(t + 4), y + mem_s8(t + 5), 150, 33);
        u32 name_a, name_b;
        if (mem_u32(A_CATEGORY) & 0x1) {
            name_a = slot_short_name(0);
            name_b = slot_short_name(1);
        } else {
            const u32 n0 = slot_name(0);
            const u32 n1 = slot_name(1);
            name_a = ovlc_8011298C(n0, n1);
            const u32 n2 = slot_name(2);
            const u32 n3 = slot_name(3);
            name_b = ovlc_8011298C(n2, n3);
        }
        ovlc_801158A8(&cur, name_a, x + mem_s8(t + 0), y + mem_s8(t + 1) + mem_u16(t + 2), 172, 16);
        ovlc_801158A8(&cur, name_b, x + mem_s8(t + 4), y + mem_s8(t + 5) + mem_u16(t + 6), 172, 32);
        *dl = cur;
        return;
    }

    const u32 cat = mem_u32(A_CATEGORY);
    u32 e;  // s2
    if (cat & 0x80) {
        if (cat & 0x1)
            e = T_REF_SINGLE;
        else if (cat & 0x8)
            e = T_REF_HANDICAP;
        else
            e = T_REF_TRIPLE;
    } else if (cat & 0x11) {
        e = T_SINGLE;
    } else if (cat & 0x2) {
        e = T_TAG;
    } else if (cat & 0x4) {
        e = T_TRIPLE;
    } else if (cat & 0x8) {
        e = T_HANDICAP;
    } else {
        e = T_OTHER;
    }
    const bool referee = ((cat >> 7) & 1) != 0;  // s7
    const u32 ref_bit = cat & 0x80;               // s6 (the same bit)
    for (s32 i = 0; i < 5; i++, e += 4) {
        if (mem_u16(e + 2) == 0)
            break;
        u32 text;
        if (referee && i == 0)
            text = text_id_string(0xF0EF);
        else
            text = slot_short_name(ref_bit ? i - 1 : i);
        ovlc_801158A8(&cur, text, x + mem_s8(e + 0), y + mem_s8(e + 1), 150, mem_u16(e + 2));
    }
    *dl = cur;
}

// N64 0x80116194: the versus card's backing panel, offset down by `y`; returns the layout's centre x (the s16 at
// +2 of its terminating record, 240 in every layout). Emits G_DL 0x800F3780 and 0x800F3748, then walks the
// 12-byte records of layout A_PANEL_LAYOUTS[A_STYLE] until u16 +0 == 0:
//  - +0 bit 15 set (0xFFFF): a flat band: G_SETPRIMCOLOR alpha / 2 (once while flat), G_MODIFYVTX XY of vertices
//    0-3 = (+2, y + +4) (+6, y + +4) (+2, y + +8) (+6, y + +8) (x0, x1 = s16 +2 / u16 +6, rows s16 +4 / u16 +8),
//    G_DL 0x8014A568 (the quad).
//  - otherwise a texture: +0 the texture id, centred at x = +2 with width +6, rows y + +4 .. y + +4 + +8. Once per
//    run of textured records G_SETPRIMCOLOR alpha and G_SETCOMBINE 0xFC5196A3 0x112CFE7F; then dl_load_tex_id and,
//    when it loads, vtx_quad_emit over the texture's whole width / height (header u16 +4 / +6).
// Ends with the textured prim colour / combiner again unless the last record was textured.
s32 vs_card_panel_draw(u32 *dl, s32 y, s32 alpha) {
    u32 cur = *dl;  // sp+40
    dl_put(cur, 0xDE000000, 0x000F3780);      // G_DL 0x800F3780
    dl_put(cur + 8, 0xDE000000, 0x000F3748);  // G_DL 0x800F3748
    cur += 16;
    u32 r = mem_u32(A_PANEL_LAYOUTS + 4u * mem_u8(A_STYLE));  // s2
    s32 mode = 0;                                              // s3: 128 flat, 255 textured, 0 none yet
    const u32 half_alpha = (u32)(alpha / 2) & 0xFF;            // s6
    while (mem_s16(r) != 0) {
        const u16 kind = mem_u16(r);
        if (kind & 0x8000) {
            if (mode != 128) {
                mode = 128;
                dl_put(cur, 0xFA000000, half_alpha);  // G_SETPRIMCOLOR 0,0,0,alpha/2
                cur += 8;
            }
            const u32 p = cur;
            mem_w32(p + 0, 0x02180000);  // G_MODIFYVTX XYSCREEN vertex 0
            mem_w32(p + 8, 0x02180002);  // vertex 1
            mem_w32(p + 4, xy_lo(y + mem_s16(r + 4)) | ((u32)(s32)mem_s16(r + 2) << 18));
            mem_w32(p + 16, 0x02180004);  // vertex 2
            mem_w32(p + 12, xy_lo(y + mem_s16(r + 4)) | ((u32)mem_u16(r + 6) << 18));
            mem_w32(p + 24, 0x02180006);  // vertex 3
            mem_w32(p + 20, xy_lo(y + mem_u16(r + 8)) | ((u32)(s32)mem_s16(r + 2) << 18));
            mem_w32(p + 32, 0xDE000000);  // G_DL 0x8014A568: the quad
            mem_w32(p + 36, A_PANEL_QUAD_DL);
            mem_w32(p + 28, xy_lo(y + mem_u16(r + 8)) | ((u32)mem_u16(r + 6) << 18));
            cur = p + 40;
        } else {
            if (mode != 255) {
                mode = 255;
                dl_put(cur, 0xFA000000, (u32)alpha & 0xFF);  // G_SETPRIMCOLOR 0,0,0,alpha
                dl_put(cur + 8, 0xFC5196A3, 0x112CFE7F);     // G_SETCOMBINE (texture x prim alpha)
                cur += 16;
            }
            const u32 tex = dl_load_tex_id(&cur, mem_s16(r));
            if (tex != 0) {
                const u32 half_w = (u32)mem_u16(r + 6) >> 1;
                const s32 cx = mem_s16(r + 2);
                const s32 top = mem_s16(r + 4);
                vtx_quad_emit(&cur, 0, cx - (s32)half_w, y + top, cx + (s32)half_w,
                              y + mem_s16(r + 4) + mem_u16(r + 8), 0, 0, mem_u16(tex + 4), mem_u16(tex + 6));
            }
        }
        r += 12;
    }
    if (mode != 255) {
        dl_put(cur, 0xFA000000, (u32)alpha & 0xFF);  // G_SETPRIMCOLOR 0,0,0,alpha
        dl_put(cur + 8, 0xFC5196A3, 0x112CFE7F);     // G_SETCOMBINE
        cur += 16;
    }
    *dl = cur;
    return mem_s16(r + 2);
}

// N64 0x8011649C: the versus card before a match. a1 is not read; `alpha` fades the panel, `scale` sizes the VS
// sprite. vs_card_panel_draw(200 below the top) gives the centre x; then G_DL 0x800F3780, the text set-up
// (text_dl_tlut), the heading ovlc_80115C28 at (cx, 170) and the names vs_card_names_draw at (cx, 160). The VS
// sprite (file A_VS_SPRITE, flags 0x0C00) at (cx, 160 + dy), dy = 57 with a guest referee and triple threat, 48
// with a guest referee, 43 triple threat, else 35; scale (s16)(s32)(scale * 0.8) (double; 0.8 at 0x80154B30). When a
// title is at stake (0x800AA084 >= 0) the belt sprite 17806 at (x, 170), scale 192, prim colour alpha 255, with x =
// A_BELT_X[title][A_STYLE] (King of the Ring, game mode 3: only in the final, A_BELT_X_KOTR), none when 0.
// Ends with G_DL 0x800F37B0.
void vs_card_draw(u32 *dl, s32 unused, s32 alpha, s32 scale) {
    (void)unused;
    u32 cur = *dl;  // sp+32
    const s32 cx = vs_card_panel_draw(&cur, 200, alpha);
    dl_put(cur, 0xDE000000, 0x000F3780);  // G_DL 0x800F3780
    cur += 8;
    text_dl_tlut(&cur);
    ovlc_80115C28(&cur, cx, 170);
    vs_card_names_draw(&cur, cx, 160);

    const u32 cat = mem_u32(A_CATEGORY);
    s32 dy;
    if (cat & 0x80)
        dy = (s32)(((cat & 0x4) ? 0x39u : 0u) | 0x30u);  // 57 / 48
    else
        dy = (cat & 0x4) ? 43 : 35;
    const f64 sc = (f64)scale * 0.8;  // cvt.d.w, mul.d by the double at 0x80154B30
    sprite_file_draw(&cur, mem_u16(A_VS_SPRITE), (s16)cx, dy + 160, (s16)(s32)sc, 0, 3072);

    s32 belt_x = 0;  // s0
    if (mem_s32(A_TITLE) >= 0) {
        u32 table = 0;
        if (ovlc_801091F0() == 3) {
            if (mem_s32(A_LINEUP_COUNT) == (s32)mem_s16(A_ENTRANTS_N) - 2)
                table = A_BELT_X_KOTR;
        } else {
            table = A_BELT_X;
        }
        if (table != 0)
            belt_x = mem_s32(table + (u32)mem_s32(A_TITLE) * 40u + 4u * mem_u8(A_STYLE));
    }
    if (belt_x != 0) {
        dl_put(cur, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR alpha 255
        cur += 8;
        sprite_file_draw(&cur, 17806, (s16)belt_x, 170, 192, 0, 3072);
    }
    dl_put(cur, 0xDE000000, 0x000F37B0);  // G_DL 0x800F37B0
    cur += 8;
    *dl = cur;
}

// N64 0x801166BC: loads the 16 x 32 CI4 end-cap texture (physical 0x148BEC, 256 bytes) into tile 0: seven commands,
// 56 bytes (a leaf). The palette is whatever TLUT is loaded (text_dl_tlut's, in match_row_draw's callers: a guess).
void row_cap_tex_load(u32 *dl) {
    const u32 p = *dl;
    dl_put(p + 0, 0xFD500000, A_CAP_TEX);    // G_SETTIMG CI 16-bit
    dl_put(p + 8, 0xF5500000, 0x07000000);   // G_SETTILE tile 7 CI 16-bit (the load tile)
    dl_put(p + 16, 0xE6000000, 0);           // G_RDPLOADSYNC
    dl_put(p + 24, 0xF3000000, 0x0707F800);  // G_LOADBLOCK tile 7, 128 words of 16 bits, dxt 0x800
    dl_put(p + 32, 0xE7000000, 0);           // G_RDPPIPESYNC
    dl_put(p + 40, 0xF5400200, 0);           // G_SETTILE tile 0 CI 4-bit, line 8 bytes, palette 0
    dl_put(p + 48, 0xF2000000, 0x0003C07C);  // G_SETTILESIZE tile 0: 16 x 32
    *dl = p + 56;
}

// N64 0x80116774: a row's two end caps around (x, y): G_SETOTHERMODE_H texture perspective off, the cap texture
// (row_cap_tex_load), then G_TEXRECT x-64..x-48, y-16..y+16 (S 0, step 1) and x+48..x+64 mirrored (S 16, step -1).
void row_caps_draw(u32 *dl, s32 x, s32 y) {
    u32 cur = *dl;  // sp+16
    dl_put(cur, 0xE3000C00, 0);  // G_SETOTHERMODE_H G_TP_NONE
    cur += 8;
    row_cap_tex_load(&cur);
    const u32 lry = 0xE4000000u | (((u32)(y + 16) << 2) & 0xFFF);  // a2
    const u32 uly = ((u32)(y - 16) << 2) & 0xFFF;                   // s1
    const u32 p = cur;
    dl_put(p + 0, ((((u32)(x - 48) << 2) & 0xFFF) << 12) | lry,  // G_TEXRECT left cap
           ((((u32)(x - 64) << 2) & 0xFFF) << 12) | uly);
    dl_put(p + 8, 0xE1000000, 0);           // G_RDPHALF_1: S 0, T 0
    dl_put(p + 16, 0xF1000000, 0x04000400); // G_RDPHALF_2: dsdx 1, dtdy 1
    dl_put(p + 24, ((((u32)(x + 64) << 2) & 0xFFF) << 12) | lry,  // G_TEXRECT right cap
           ((((u32)(x + 48) << 2) & 0xFFF) << 12) | uly);
    dl_put(p + 32, 0xE1000000, 0x02000000); // G_RDPHALF_1: S 16
    dl_put(p + 40, 0xF1000000, 0xFC000400); // G_RDPHALF_2: dsdx -1, dtdy 1
    *dl = p + 48;
}

// N64 0x801168C4: result word `word` (text 0xF1C6 + word: 0 / 1 / 2, the WIN / LOSE / DRAW kind of words, a guess
// from result_words_layout) at position `pos` of A_RESULT_POS (x, y + dy), width 24, flags 0 (centred).
void result_word_draw(u32 *dl, s32 word, s32 pos, s32 y) {
    u32 cur = *dl;  // sp+24
    const u32 text = text_id_string((u32)word + 0xF1C6);
    const u32 e = A_RESULT_POS + 4u * (u32)pos;
    ovlc_801158A8(&cur, text, mem_s16(e), y + mem_s16(e + 2), 24, 0);
    *dl = cur;
}

// N64 0x80116950: lays out a result code's words: out[0] / out[1] the two words (result_word_draw's 0 / 1 / 2),
// out[2] / out[3] their positions. Both words start -1.
//  - Two sides (triple == 0): positions 0 (left) and 1 (right); code 1 -> words 0, 1 (side A won); 2 -> 1, 0; any
//    other -> 2, 2.
//  - Triple threat (triple != 0): code 15 -> words stay -1 (positions untouched). Else words 0, 1 and positions by
//    the code's two fields: code & 3 = 1 -> 2, 2 -> 3, else 1; code & 0xC = 4 -> 2, 8 -> 3, else 1.
void result_words_layout(s32 *out, s32 code, s32 triple) {
    out[1] = -1;
    out[0] = -1;
    if (triple != 0) {
        if (code == 15)
            return;
        const s32 lo = code & 3;
        out[0] = 0;
        out[1] = 1;
        out[2] = lo == 1 ? 2 : lo == 2 ? 3 : 1;
        const s32 hi = code & 0xC;
        out[3] = hi == 4 ? 2 : hi == 8 ? 3 : 1;
        return;
    }
    out[2] = 0;
    out[3] = 1;
    if (code == 1) {
        out[0] = 0;
        out[1] = 1;
    } else if (code == 2) {
        out[0] = 1;
        out[1] = 0;
    } else {
        out[1] = 2;
        out[0] = 2;
    }
}

// N64 0x80116A18: one row of a match list at height y (alpha fades the band). `match` & 0x80: the match just played
// (names from the last match's slots 0x80105EA0 / 0x80105A30, time from its last fall record 0x800A84C0, result code
// 0x8015B810, result text 0x801582C0 + 240); else match record A_MATCHES[match] (names = entrant_name of its +6 / +7
// entrants, or of 2e / 2e + 1 in team categories; icons side_byte3 of +6 / +7, + 2 in team categories).
//  1. A band: G_DL 0x800F3780 / 0x800F3748, render mode, prim alpha / 2, combiner, env white alpha 0, G_MODIFYVTX
//     colour 0x4000FF80 on vertices 0-3 and XY (32, y-18) (448, y-18) (32, y+18) (448, y+18), G_QUAD, G_DL 0x800F37B0.
//  2. Names (width 120): left at x 176 (flags 16), right at x 304 (flags 32); one name centred on y with category
//     0x11 (left) / 0x15 (right), else two at y-8 / y+8.
//  3. End caps around x 240 (row_caps_draw).
//  4. With a result code: result_words_layout (triple = category 0x04) and its words (triple-threat code 15: three
//     words 2 at positions 2, 3, 1); sets A_RESULT_SEEN; then the result text (ovlc_80112C34): if any, the time (mm:ss,
//     x 240, width 112) above it and the text's first line below (flags 64), its second line, if any, at y+12.
//     Without a result: the middle box texture A_VS_SPRITE as a 32 x 32 G_TEXRECT at x 224..256, and, when the
//     left icon value is >= 0, the two icons (ovlc_80115B34) at x 192 and 288.
// The match-just-played path never sets the icon values (sp+60 / sp+68) but reads them when its result code is 0:
// stale_icon_a / stale_icon_b stand for whatever the stack held.
void match_row_draw(u32 *dl, s32 match, s32 y, s32 alpha, s32 stale_icon_a, s32 stale_icon_b) {
    const u32 p = *dl;
    dl_put(p + 0, 0xDE000000, 0x000F3780);     // G_DL 0x800F3780
    dl_put(p + 8, 0xDE000000, 0x000F3748);     // G_DL 0x800F3748
    dl_put(p + 16, 0xE200001C, 0x00504240);    // G_SETOTHERMODE_L render mode
    dl_put(p + 24, 0xFA000000, (u32)(alpha / 2) & 0xFF);  // G_SETPRIMCOLOR alpha / 2
    dl_put(p + 32, 0xFC51FEA3, 0x44FE773B);    // G_SETCOMBINE
    dl_put(p + 40, 0xFB000000, 0xFFFFFF00);    // G_SETENVCOLOR white, alpha 0
    dl_put(p + 48, 0x02100000, 0x4000FF80);    // G_MODIFYVTX RGBA vertex 0: 0x40,0x00,0xFF,0x80
    dl_put(p + 56, 0x02100002, 0x4000FF80);    // vertex 1
    dl_put(p + 64, 0x02100004, 0x4000FF80);    // vertex 2
    dl_put(p + 72, 0x02100006, 0x4000FF80);    // vertex 3
    const u32 ya = xy_lo(y - 18);
    const u32 yb = xy_lo(y + 18);
    dl_put(p + 80, 0x02180000, ya | 0x00800000);   // G_MODIFYVTX XYSCREEN vertex 0: (32, y-18)
    dl_put(p + 88, 0x02180002, ya | 0x07000000);   // vertex 1: (448, y-18)
    dl_put(p + 96, 0x02180004, yb | 0x00800000);   // vertex 2: (32, y+18)
    dl_put(p + 104, 0x02180006, yb | 0x07000000);  // vertex 3: (448, y+18)
    dl_put(p + 112, 0x07000206, 0x00000604);       // G_QUAD (0,1,3) (0,3,2)
    dl_put(p + 120, 0xDE000000, 0x000F37B0);       // G_DL 0x800F37B0
    u32 cur = p + 128;  // sp+40

    const u32 cat = mem_u32(A_CATEGORY);  // s6
    u32 name_a1 = 0, name_a2 = 0, name_b1 = 0, name_b2 = 0;  // s1, s5, s4, fp
    s32 result;     // s7
    s32 mins, secs; // sp+76, sp+84
    s32 text_code;  // sp+92
    s32 icon_a = stale_icon_a, icon_b = stale_icon_b;  // sp+60, sp+68
    if (match & 0x80) {
        result = mem_s32(A_RESULT_CODE);
        const u32 fall = (u32)((s32)mem_s16(A_FALL_COUNT) - 1) * 12u;
        mins = mem_s16(A_FALL_MINUTES + fall);
        text_code = mem_s32(A_RESULT_TEXT) + 240;
        secs = mem_s16(A_FALL_MINUTES + fall + 2);
        if (cat & 0x11) {
            name_a1 = string_get(mem_u16(A_LAST_NAME_ID + 0), mem_u8(A_LAST_NAME_BANK + 0));
            name_b1 = string_get(mem_u16(A_LAST_NAME_ID + 2), mem_u8(A_LAST_NAME_BANK + 1));
        } else {
            name_a1 = string_get(mem_u16(A_LAST_NAME_ID + 0), mem_u8(A_LAST_NAME_BANK + 0));
            name_a2 = string_get(mem_u16(A_LAST_NAME_ID + 2), mem_u8(A_LAST_NAME_BANK + 1));
            name_b1 = string_get(mem_u16(A_LAST_NAME_ID + 4), mem_u8(A_LAST_NAME_BANK + 2));
            name_b2 = string_get(mem_u16(A_LAST_NAME_ID + 6), mem_u8(A_LAST_NAME_BANK + 3));
        }
    } else {
        const u32 rec = A_MATCHES + ((u32)match << 3);
        mins = mem_u8(rec + 0);
        result = mem_s8(rec + 2);
        secs = mem_u8(rec + 1);
        text_code = mem_u16(rec + 4);
        icon_a = side_byte3(mem_s8(rec + 6));
        icon_b = side_byte3(mem_s8(rec + 7));
        if (cat & 0x11) {
            name_a1 = entrant_name((u32)(s32)mem_s8(rec + 6));
            name_b1 = entrant_name((u32)(s32)mem_s8(rec + 7));
        } else {
            name_a1 = entrant_name((u32)mem_s8(rec + 6) << 1);
            name_a2 = entrant_name(((u32)mem_s8(rec + 6) << 1) | 1);
            icon_a += 2;
            name_b1 = entrant_name((u32)mem_s8(rec + 7) << 1);
            icon_b += 2;
            name_b2 = entrant_name(((u32)mem_s8(rec + 7) << 1) | 1);
        }
    }

    if (cat & 0x11) {
        ovlc_801158A8(&cur, name_a1, 176, y, 120, 16);
    } else {
        ovlc_801158A8(&cur, name_a1, 176, y - 8, 120, 16);
        ovlc_801158A8(&cur, name_a2, 176, y + 8, 120, 16);
    }
    if (cat & 0x15) {
        ovlc_801158A8(&cur, name_b1, 304, y, 120, 32);
    } else {
        ovlc_801158A8(&cur, name_b1, 304, y - 8, 120, 32);
        ovlc_801158A8(&cur, name_b2, 304, y + 8, 120, 32);
    }
    row_caps_draw(&cur, 240, y);

    if (result != 0) {
        s32 words[4];  // sp+24
        result_words_layout(words, result, (s32)((cat >> 2) & 1));
        if (mem_u8(A_RESULT_SEEN) == 0)
            mem_w8(A_RESULT_SEEN, 1);
        if (words[0] < 0) {
            result_word_draw(&cur, 2, 2, y);
            result_word_draw(&cur, 2, 3, y);
            result_word_draw(&cur, 2, 1, y);
        } else {
            result_word_draw(&cur, words[0], words[2], y);
            result_word_draw(&cur, words[1], words[3], y);
        }
        const u32 text = ovlc_80112C34(text_code);  // s1
        if (text != 0) {
            const u32 line2 = text_next_line(text);  // s5
            const s32 time_y = mem_u8(line2) == 0 ? y - 8 : y - 12;
            const u32 time = time_mmss_text(mins, secs);
            ovlc_801158A8(&cur, time, 240, time_y, 112, 0);
            const s32 text_y = mem_u8(line2) != 0 ? y : y + 8;
            ovlc_801158A8(&cur, text, 240, text_y, 112, 64);
            if (mem_u8(line2) != 0)
                ovlc_801158A8(&cur, line2, 240, y + 12, 112, 64);
        }
    } else {
        dl_put(cur, 0xE3000C00, 0);  // G_SETOTHERMODE_H G_TP_NONE
        cur += 8;
        if (dl_load_tex_id(&cur, mem_u16(A_VS_SPRITE)) != 0) {
            const u32 q = cur;
            dl_put(q + 0, 0xE4400000u | (((u32)(y + 16) << 2) & 0xFFF),  // G_TEXRECT x 224..256, y-16..y+16
                   0x00380000u | (((u32)(y - 16) << 2) & 0xFFF));
            dl_put(q + 8, 0xE1000000, 0);            // G_RDPHALF_1: S 0, T 0
            dl_put(q + 16, 0xF1000000, 0x04000400);  // G_RDPHALF_2: dsdx 1, dtdy 1
            cur = q + 24;
        }
        if (icon_a >= 0) {
            ovlc_80115B34(&cur, icon_a, 192, y);
            ovlc_80115B34(&cur, icon_b, 288, y);
        }
    }
    *dl = cur;
}

// N64 0x801171AC: writes at `out`: text ids[0]'s string (when ids[0] != 0) followed by text_id_copy of 0x80154B38
// (an address passed as a text id: copies "" - see the report), then ovlc_80112920(name, suffix), then text
// ids[1]'s string when ids[1] != 0; terminates and returns the end. `ids` points at two u16 text ids.
u32 name_with_texts_format(u32 out, u32 ids, u32 name, u32 suffix) {
    u32 p = out;  // v0
    if (mem_u16(ids + 0) != 0) {
        p = text_id_copy(out, mem_u16(ids + 0));
        p = text_id_copy(p, 0x80154B38);  // the bytes there are SJIS 0x8140 (a full-width space)
    }
    p = ovlc_80112920(p, name, suffix);
    if (mem_u16(ids + 2) != 0)
        p = text_id_copy(p, mem_u16(ids + 2));
    mem_w8(p, 0);
    return p;
}

}  // namespace nm
