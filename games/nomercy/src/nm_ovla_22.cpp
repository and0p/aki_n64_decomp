// ovl_a 0x800F1B90-0x800F2934 (shared menu / mode code, first overlay slot): the info panels. A page request
// (0x8010660C, an index into the layout table 0x80102BDC) is set each frame by the screen's logic; info_panels_draw
// fades / slides the 13 panel records toward the page's positions and draws each live one (Championship texts, the
// branch map, prompts). Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_ovla_22.h"
#include "nm_ovla_04.h"
#include "nm_ovla_06.h"
#include "nm_main_text.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // Main-segment Championship state (read only here).
    A_CHAMP_WRESTLER = 0x80097ED0,  // u8: id passed to ovla_800F117C (the player's wrestler, guess)
    A_CHAMP_PATH = 0x80097ED1,      // u8: the path (chapter) being played; 0x800ECC70 indexes 14 u16 per path
    A_CHAMP_DONE = 0x80097ED3,      // u8: subtracted from the stage's count (desc +15 low nibble): matches done, guess
    A_CHAMP_STAGE = 0x80097ED4,     // u16: the current stage (node) id
    A_CHAMP_NAME_A = 0x80097EEC,    // u16 name / u8 bank (0x80097EFC): string_get_a, drawn by panel 2
    A_CHAMP_NAME_B = 0x80097EEE,    // u16 name / u8 bank (0x80097EFD): string_get_a, drawn under it on path 1
    A_CHAMP_BANK_A = 0x80097EFC,
    A_CHAMP_BANK_B = 0x80097EFD,
    A_CHAMP_DESC = 0x80097F14,      // u32: the current stage's descriptor: +0 u16 title text id, +4 u16 text id of
                                    // its description, +15 low nibble a count (shown as count - 0x80097ED3)
    A_CHAMP_LINKS = 0x80097F7C,     // u8[10]: per map level, (row taken << 4) | row taken in the next level; 255 = none
    // ovl_a globals.
    A_LEVEL_ROWS = 0x80106374,      // u8[10]: nodes per map level; 0 ends the map
    A_PANELS = 0x80104C50,          // 13 panel records of 8 bytes (P_* below)
    A_LAYOUTS = 0x80102BDC,         // u32[13]: page -> layout list (pages 0 and 12 null)
    A_PAGE = 0x8010660C,            // s16: the page requested this frame; -1 after every info_panels_draw
    A_MAP_SCROLL_X = 0x80106434,    // s16: branch map scroll, subtracted from panel 7's x
    A_MAP_SCROLL_Y = 0x801064D8,    // s16: branch map scroll, subtracted from panel 7's y
    A_TEXT_TOGGLE = 0x801066D8,     // s16: passed to ovla_800EFCC4; champ_screen_frame xors it with 1 on D-pad up / down
    A_LAYER_A_ON = 0x801066E0,      // u16: nonzero = info_overlay_draw calls ovla_800F00C0
    A_LAYER_B = 0x80106674,         // s16: >= 0 = info_overlay_draw calls ovla_800F0748 (an index; -1 = off)
    A_LAYER_B_SHOWN = 0x80104C30,   // s16: ovla_800F0748's last-shown copy of A_LAYER_B
    A_LAYER_B_FLAG = 0x80106158,    // u16: cleared with it (ovla_800F0748 state)
    A_4C48 = 0x80104C48,            // u32: cleared by info_panels_reset (meaning unknown)
    A_6630 = 0x80106630,            // s16: set to -1 by info_panels_reset (meaning unknown)
    // Display lists in ovl_a's data (G_DL with a physical address).
    A_DL_MAP_BARS = 0x00102C90,     // draws the 8 vertices placed below (two edge bars)
    A_DL_MAP_SETUP = 0x00102CF8,
    A_DL_MAP_END = 0x00102D38,
};

// Panel record (8 bytes). target: x in bits 0-8; 0x200 = centre the text (text flag 0x800), 0x400 = right-align
// (0x100), 0x8000 = text flag 1; 0x2000 also occurs (panel 7) and is not read here. state: 0 = hidden; +32 per
// frame while on the page (bit 0x100 set = sliding from cur to target, low byte the progress out of 256); 512 =
// settled; bit 0x800 = on this frame's page (cleared by the draw).
enum : u32 { P_CUR_X = 0, P_TARGET = 2, P_CUR_Y = 4, P_TARGET_Y = 5, P_STATE = 6, P_STATE_LO = 7, P_SIZE = 8 };
enum : s32 { PANELS_N = 13 };

// Text flags (ovla_800F11E0's tflags, text_create's) used by several panels.
enum : u32 { TF_PANEL = 0x8030 };

inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

}  // namespace

// N64 0x800F1B90: the Championship branch map (info panel 7), drawn at (x, y) with alpha 0-255 as the slide-in.
// First G_SETPRIMCOLOR black, alpha 255. left = 480 - alpha * 224 / 255 and right = 480 - alpha * 32 / 255 (C
// division): two 4-px edge bars slide in from the screen's right edge (to 256 and 448 at full alpha). If texture
// file 17539 loads (dl_load_tex_id), G_MODIFYVTX XY of vertices 0-7: bar 1 x left-4..left, bar 2 x right..right+4,
// both y 55..195, then G_DL 0x80102C90. Then, only if texture file 475 loads (the node sprites; otherwise the
// function returns WITHOUT storing the list pointer, dropping everything above): G_DL 0x80102CF8, G_SCISSOR
// (left, 57)-(right, 193) (via (f32)v * 4.0f truncated), prim colour alpha; for levels 0-8 whose link byte
// 0x80097F7C[level] != 255 a link line (ovla_800F1B00) at y + 16 + 32 * level; G_SETCOMBINE, othermode
// (G_SETOTHERMODE_H 0xE3000C00, 0); then for each level (until a row count 0x80106374[level] of 0, at most 10) its
// nodes centred on x, 32 px apart, 32 x 16 px at y + 32 * level: G_TEXRECT with T = 8 (the current stage
// 0x80097ED4), 24 (the row taken at that level, high nibble of the link byte), 16 (a done node, 0x800ECCA0) or not
// drawn; finally G_DL 0x80102D38.
void champ_tree_draw(u32 *dl, s32 x, s32 y, s32 alpha) {
    const s32 left = 480 - (alpha * 224) / 255;   // s3 (mult by 0x80808081: signed / 255)
    const s32 right = 480 - (alpha * 32) / 255;   // s0
    u32 cur = *dl;                                // sp+24
    dl_put(cur, 0xFA000000u, 255);                // G_SETPRIMCOLOR 0, 0, 0, 255
    cur += 8;

    if (dl_load_tex_id(&cur, 17539) != 0) {
        const u32 p = cur;
        const u32 l4 = (u32)(left - 4) << 18;      // x * 4 in the high half
        const u32 l = (u32)left << 18;
        const u32 r = (u32)right << 18;
        const u32 r4 = (u32)(right + 4) << 18;
        dl_put(p + 0, 0x02180000u, l4 | 0xDC);      // G_MODIFYVTX vtx 0 XY (left - 4, 55)
        dl_put(p + 8, 0x02180002u, l | 0xDC);       // vtx 1 (left, 55)
        dl_put(p + 16, 0x02180004u, l4 | 0x30C);    // vtx 2 (left - 4, 195)
        dl_put(p + 24, 0x02180006u, l | 0x30C);     // vtx 3 (left, 195)
        dl_put(p + 32, 0x02180008u, r | 0xDC);      // vtx 4 (right, 55)
        dl_put(p + 40, 0x0218000Au, r4 | 0xDC);     // vtx 5 (right + 4, 55)
        dl_put(p + 48, 0x0218000Cu, r | 0x30C);     // vtx 6 (right, 195)
        dl_put(p + 56, 0x0218000Eu, r4 | 0x30C);    // vtx 7 (right + 4, 195)
        dl_put(p + 64, 0xDE000000u, A_DL_MAP_BARS); // G_DL
        cur = p + 72;
    }
    if (dl_load_tex_id(&cur, 475) == 0)
        return;   // *dl not updated

    {
        const u32 p = cur;
        const f32 fl = (f32)left * 4.0f;
        const f32 fr = (f32)right * 4.0f;
        dl_put(p + 0, 0xDE000000u, A_DL_MAP_SETUP);                                  // G_DL
        dl_put(p + 16, 0xFA000000u, (u32)alpha & 0xFF);                              // G_SETPRIMCOLOR alpha
        dl_put(p + 8, ((u32)((s32)fl & 0xFFF) << 12) | 0xED0000E4u,                  // G_SETSCISSOR (left, 57)
               ((u32)((s32)fr & 0xFFF) << 12) | 0x304);                              // - (right, 193)
        cur = p + 24;
    }

    // Link lines between levels.
    s32 ly = y + 16;   // s5
    for (s32 lv = 0; lv < 9; lv++, ly += 32) {
        const u8 link = mem_u8(A_CHAMP_LINKS + (u32)lv);
        if (link != 255)
            ovla_800F1B00(&cur, x, ly, link, A_LEVEL_ROWS + (u32)lv);
    }

    dl_put(cur, 0xFC5196A3u, 0x112CFE7Fu);   // G_SETCOMBINE
    dl_put(cur + 8, 0xE3000C00u, 0);         // G_SETOTHERMODE_H bit 19 = 0 (texture perspective off)
    cur += 16;

    // Nodes.
    s32 top = y;                 // s5
    s32 bottom4 = y * 4 + 64;    // fp: lry in 10.2
    for (s32 lv = 0; lv < 10; lv++, bottom4 += 128, top += 32) {
        const u32 rows = mem_u8(A_LEVEL_ROWS + (u32)lv);
        if (rows == 0)
            break;
        s32 nx = x - (s32)(rows - 1) * 16;          // s3
        const u32 w0 = ((u32)bottom4 & 0xFFF) | 0xE4000000u;   // s7
        const u32 uly = ((u32)top << 2) & 0xFFF;               // s6
        s32 lrx4 = nx * 4 + 128;                    // s2
        for (s32 row = 0; row < (s32)mem_u8(A_LEVEL_ROWS + (u32)lv); row++, lrx4 += 128, nx += 32) {
            const s32 node = ovla_800ECC70(lv, row);
            u32 t = 8;                                           // the current stage
            if ((u32)node != mem_u16(A_CHAMP_STAGE)) {
                t = 24;                                          // the row taken at this level
                if (row != (s32)(mem_u8(A_CHAMP_LINKS + (u32)lv) >> 4))
                    t = (u32)(ovla_800ECCA0(node) != 0) << 4;    // 16 done, 0 not drawn
            }
            if (t != 0) {
                dl_put(cur, (((u32)lrx4 & 0xFFF) << 12) | w0,          // G_TEXRECT lr = (nx + 32, top + 16)
                       ((((u32)nx << 2) & 0xFFF) << 12) | uly);        // ul = (nx, top), tile 0
                dl_put(cur + 8, 0xE1000000u, t << 5);                  // G_RDPHALF_1: S 0, T t
                dl_put(cur + 16, 0xF1000000u, 0x02000200u);            // G_RDPHALF_2: dsdx = dtdy = 0x200
                cur += 24;
            }
        }
    }
    dl_put(cur, 0xDE000000u, A_DL_MAP_END);   // G_DL
    cur += 8;
    *dl = cur;
}

// N64 0x800F2028: draws the info panels. `unused` is the caller's a1 (0), not read.
// 1. If the page request s16 0x8010660C > 0: for each entry {u8 panel < 13, u8 y, u16 target} of the layout
//    0x80102BDC[page] (until a panel byte >= 13): the panel's target / target y are set; a hidden panel (state 0)
//    snaps its position to them; state += 32; once >= 256 and at the target it is set to 512; state >= 512 (before or
//    after) snaps to the target and settles at 512. Then 0x800 marks it on the page.
//    Layouts (read from the ovl_c image; ovl_a data): 1 and 3: panels 7, 1, 0, 2, 3; 2: the same plus 12; 4: 4, 5;
//    5: 6; 6: 1, 3; 7: 1; 8: 9, 10; 9: 9; 10: 11; 11: 3. Pages 0 and 12 are null (page 0 is not loaded: > 0 test).
// 2. For each panel i (0-12) at record 0x80104C50 + 8 * i: one not on the page fades (state over 512 drops to 0,
//    else state = max(state low byte - 32, 0)); state &= 0x7FF (0x800 cleared); 0 = skipped. Position: while bit
//    0x100 is set (sliding) cur + (target - cur) * low byte / 256 with alpha 255, else cur with alpha = low byte
//    (255 from 256 up). Text flags from the target: 0x200 -> 0x800 (centre), 0x400 -> 0x100 (right), 0x8000 -> 1.
//    G_SETPRIMCOLOR (0, 0, 0, alpha), G_SETENVCOLOR (255, 255, 255, 0), then the panel's contents by i:
//     0 path title: text 0xF6A8 + path (0x80097ED1), fitted to x 240 (ovla_800F1240)
//     1 the name ovla_800F117C(0x80097ED0)
//     2 string_get_a(0x80097EEC, 0x80097EFC); on path 1 also string_get_a(0x80097EEE, 0x80097EFD) 24 px lower
//       (drawn first), both fitted to x 240
//     3 ovla_800F1760 (textured box)
//     4 the name ovla_800F117C(0x80097ED0) at scale 336 / 256
//     5 the stage's title (descriptor +0 text id) at scale 256 / 256
//     6 the stage's description (descriptor +4 text id), one line per 16 px on a half-alpha black band across the
//       screen; if the descriptor's count (+15 & 15) is nonzero, 8 px lower text 0xF6A7 and the number
//       count - 0x80097ED3 (colour 304 when 0, else 48)
//     7 the branch map (champ_tree_draw) at the position minus the map scroll (0x80106434, 0x801064D8)
//     8 nothing
//     9 text 0xF6A1, centred
//    10 text 0xF6A2; 10 px lower text 0xF6A3 and the number count - 0x80097ED3; the box text 0xF6A4 32 px lower
//    11 text 0xF6A5 at scale 512 / 256, centred both ways
//    12 a half-alpha black full-screen fill, texts 0xF69C and 0xF69D (24 px lower) centred, box text 0xF6A4 44 px
//       lower
//    QUIRK (original): panel 6 reuses the loop index (s6) as its line counter, so after it the loop goes on with
//    i = lines + 1 (no count) or count - 0x80097ED3 + 1, while the record pointer only steps one panel. The next
//    records are then drawn with other panels' contents, or out-of-range i values are skipped after their colour
//    commands (sltiu 13), and a small / negative i walks records past the 13 (reads beyond 0x80104CB8).
// 3. 0x8010660C = -1; the list pointer is stored back.
void info_panels_draw(u32 *dl, s32 unused) {
    (void)unused;
    u32 cur = *dl;   // sp+32

    const s16 page = mem_s16(A_PAGE);
    if (page > 0) {
        u32 e = mem_u32(A_LAYOUTS + ((u32)(s32)page << 2));   // a2
        u32 id = mem_u8(e);
        while (id < (u32)PANELS_N) {
            const u32 rec = A_PANELS + (id << 3);   // s4
            mem_w16(rec + P_TARGET, mem_u16(e + 2));
            mem_w8(rec + P_TARGET_Y, mem_u8(e + 1));
            bool snap = true;
            if (mem_u16(rec + P_STATE) < 512) {
                if (mem_u16(rec + P_STATE) == 0) {
                    mem_w16(rec + P_CUR_X, mem_u16(rec + P_TARGET) & 0x1FF);
                    mem_w8(rec + P_CUR_Y, mem_u8(rec + P_TARGET_Y));
                }
                const u16 st = (u16)(mem_u16(rec + P_STATE) + 32);
                mem_w16(rec + P_STATE, st);
                if (st >= 256 && mem_u16(rec + P_CUR_X) == (mem_u16(rec + P_TARGET) & 0x1FF) &&
                    mem_u8(rec + P_CUR_Y) == mem_u8(rec + P_TARGET_Y))
                    mem_w16(rec + P_STATE, 512);   // beql delay slot
                snap = mem_u16(rec + P_STATE) >= 512;
            }
            if (snap) {   // L800F2130
                const u16 tx = mem_u16(rec + P_TARGET);
                const u8 ty = mem_u8(rec + P_TARGET_Y);
                mem_w16(rec + P_STATE, 512);
                mem_w16(rec + P_CUR_X, tx & 0x1FF);
                mem_w8(rec + P_CUR_Y, ty);
            }
            mem_w16(rec + P_STATE, mem_u16(rec + P_STATE) | 0x800);
            e += 4;
            id = mem_u8(e);
        }
    }

    s32 i = 0;              // s6
    u32 rec = A_PANELS;     // s4 (s7 = rec + 2)
    do {
        u16 st = mem_u16(rec + P_STATE);
        if (!(st & 0x800)) {   // not on the page: fade out
            if (st >= 513)
                mem_w16(rec + P_STATE, 0);   // beql delay slot
            s32 v = (s32)mem_u8(rec + P_STATE_LO) - 32;
            if (v < 0) v = 0;
            mem_w16(rec + P_STATE, (u16)v);
            st = mem_u16(rec + P_STATE);
        }
        const u32 life = st & 0x7FF;
        mem_w16(rec + P_STATE, (u16)life);
        s32 next = i + 1;
        if (life != 0) {
            s32 alpha = st & 0xFF;   // s3
            s32 x, y;                // s2, s1
            if (st & 0x100) {
                const s32 cx = mem_u16(rec + P_CUR_X);
                x = cx + (((s32)(mem_u16(rec + P_TARGET) & 0x1FF) - cx) * alpha) / 256;   // bltzl +255, sra 8
                const s32 cy = mem_u8(rec + P_CUR_Y);
                y = cy + (((s32)mem_u8(rec + P_TARGET_Y) - cy) * alpha) / 256;
                alpha = 255;
            } else {
                x = mem_u16(rec + P_CUR_X);
                y = mem_u8(rec + P_CUR_Y);
                if (life >= 256)
                    alpha = 255;
            }
            const u16 tgt = mem_u16(rec + P_TARGET);
            u32 flags = ((u32)tgt << 2) & 0x800;   // s0
            if (tgt & 0x400) flags |= 0x100;
            if (tgt & 0x8000) flags |= 0x1;

            dl_put(cur, 0xFA000000u, (u32)alpha);          // G_SETPRIMCOLOR 0, 0, 0, alpha
            dl_put(cur + 8, 0xFB000000u, 0xFFFFFF00u);     // G_SETENVCOLOR 255, 255, 255, 0
            cur += 16;

            if ((u32)i < 13) {   // sltiu: a negative i is skipped too
                switch (i) {
                case 0: {
                    const u32 s = text_id_string(0xF6A8u + mem_u8(A_CHAMP_PATH));
                    ovla_800F1240(&cur, s, x, y, 240, TF_PANEL, flags);
                    break;
                }
                case 1: {
                    const u32 s = ovla_800F117C(mem_u8(A_CHAMP_WRESTLER));
                    ovla_800F11E0(&cur, s, x, y, TF_PANEL, flags);
                    break;
                }
                case 2: {
                    if (mem_u8(A_CHAMP_PATH) == 1) {
                        const u32 s = string_get_a(mem_u16(A_CHAMP_NAME_B), mem_u8(A_CHAMP_BANK_B));
                        ovla_800F1240(&cur, s, x, y + 24, 240, TF_PANEL, flags);
                    }
                    const u32 s = string_get_a(mem_u16(A_CHAMP_NAME_A), mem_u8(A_CHAMP_BANK_A));
                    ovla_800F1240(&cur, s, x, y, 240, TF_PANEL, flags);
                    break;
                }
                case 3:
                    ovla_800F1760(&cur, x, y, flags);
                    break;
                case 4: {
                    const u32 s = ovla_800F117C(mem_u8(A_CHAMP_WRESTLER));
                    ovla_800F0EA0(&cur, s, x, y, 336, flags);
                    break;
                }
                case 5: {
                    const u32 s = text_id_string(mem_u16(mem_u32(A_CHAMP_DESC) + 0));
                    ovla_800F0EA0(&cur, s, x, y, 256, flags);
                    break;
                }
                case 6: {
                    u32 s = text_id_string(mem_u16(mem_u32(A_CHAMP_DESC) + 4));   // s0 (flags lost)
                    if (s == 0)
                        break;   // beql: i + 1
                    const s32 lines = text_line_count(s);   // s5
                    s32 band_bottom = y + lines * 16;       // t2
                    if (mem_u8(mem_u32(A_CHAMP_DESC) + 15) & 0xF)
                        band_bottom += 24;
                    dl_put(cur, 0xFCFFFFFFu, 0xFFFDF6FBu);            // G_SETCOMBINE (prim colour)
                    dl_put(cur + 8, 0xFA000000u, (u32)alpha >> 1);    // G_SETPRIMCOLOR 0, 0, 0, alpha / 2
                    cur += 16;
                    dl_fill_rect_strips(&cur, 0, y - 2, 479, band_bottom + 2);
                    dl_put(cur, 0xE7000000u, 0);                      // G_RDPPIPESYNC
                    dl_put(cur + 8, 0xFA000000u, (u32)alpha);         // G_SETPRIMCOLOR 0, 0, 0, alpha
                    cur += 16;
                    s32 k = 0;   // the loop index register, reused
                    if (lines > 0) {
                        do {
                            if (k != 0)
                                s = text_next_line(s);
                            ovla_800F11E0(&cur, s, x, y, 49, 2048);
                            k++;
                            y += 16;
                        } while (k < lines);
                    }
                    const u32 count = mem_u8(mem_u32(A_CHAMP_DESC) + 15) & 0xF;
                    if (count == 0) {
                        next = k + 1;   // QUIRK: see the header
                        break;
                    }
                    y += 8;
                    const s32 left = (s32)count - (s32)mem_u8(A_CHAMP_DONE);
                    ovla_800F11E0(&cur, text_id_string(0xF6A7), x + 64, y, 48, 256);
                    ovla_800F11E0(&cur, (u32)left | 0xC0000000u, x + 72, y, left != 0 ? 48 : 304, 0);   // a number
                    next = left + 1;    // QUIRK: see the header
                    break;
                }
                case 7:
                    champ_tree_draw(&cur, x - mem_s16(A_MAP_SCROLL_X), y - mem_s16(A_MAP_SCROLL_Y), alpha);
                    break;
                case 8:
                    break;
                case 9:
                    ovla_800F11E0(&cur, text_id_string(0xF6A1), x, y, 0x8000, 2048);
                    break;
                case 10: {
                    ovla_800F11E0(&cur, text_id_string(0xF6A2), x, y, TF_PANEL, 256);
                    const s32 y2 = y + 10;   // s0
                    ovla_800F11E0(&cur, text_id_string(0xF6A3), x + 8, y2, 48, 0);
                    const s32 left =
                        (s32)(mem_u8(mem_u32(A_CHAMP_DESC) + 15) & 0xF) - (s32)mem_u8(A_CHAMP_DONE);
                    ovla_800F11E0(&cur, (u32)left | 0xC0000000u, x + 48, y2, 48, 0);   // a number
                    const u32 s = text_id_string(0xF6A4);
                    ovla_800EFCC4(&cur, s, x, y + 32, mem_s16(A_TEXT_TOGGLE), 0);
                    break;
                }
                case 11:
                    ovla_800F0EA0(&cur, text_id_string(0xF6A5), x, y, 512, 3072);
                    break;
                case 12: {
                    dl_put(cur, 0xFCFFFFFFu, 0xFFFDF6FBu);            // G_SETCOMBINE (prim colour)
                    dl_put(cur + 8, 0xFA000000u, (u32)alpha >> 1);    // G_SETPRIMCOLOR 0, 0, 0, alpha / 2
                    cur += 16;
                    dl_fill_rect_strips(&cur, 0, 0, 479, 239);
                    dl_put(cur, 0xE7000000u, 0);                      // G_RDPPIPESYNC
                    dl_put(cur + 8, 0xFA000000u, (u32)alpha);
                    cur += 16;
                    ovla_800F11E0(&cur, text_id_string(0xF69C), x, y, TF_PANEL, 3072);
                    ovla_800F11E0(&cur, text_id_string(0xF69D), x, y + 24, TF_PANEL, 3072);
                    const u32 s = text_id_string(0xF6A4);
                    ovla_800EFCC4(&cur, s, x, y + 44, mem_s16(A_TEXT_TOGGLE), 0);
                    break;
                }
                }
            }
        }
        i = next;
        rec += P_SIZE;
    } while (i < PANELS_N);

    mem_w16(A_PAGE, (u16)-1);
    *dl = cur;
}

// N64 0x800F2860: requests info page `page` for this frame (s16 0x8010660C; see info_panels_draw). Called every
// frame by the Championship screen (champ_screen_frame: 1, 2, 3, 5, 6, 8, 9, 11 by step) and the prompt of
// nm_ovla_16 (10, 11).
void info_panels_page_set(s32 page) {
    mem_w16(A_PAGE, (u16)page);
}

// N64 0x800F286C: resets the info panels and overlay layers: 0x80106158 = 0, 0x801066E0 = 0, 0x80104C30 = -1,
// 0x80106674 = -1, 0x80104C48 = 0, page 0x8010660C = -1, 0x80106630 = -1, and every panel's state = 0 (last
// first). Returns -1 (v0 is left at -1).
s32 info_panels_reset() {
    mem_w16(A_LAYER_B_FLAG, 0);
    mem_w16(A_LAYER_A_ON, 0);
    mem_w16(A_LAYER_B_SHOWN, (u16)-1);
    mem_w16(A_LAYER_B, (u16)-1);
    mem_w32(A_4C48, 0);
    mem_w16(A_PAGE, (u16)-1);
    mem_w16(A_6630, (u16)-1);
    for (s32 off = 96; off >= 0; off -= 8)
        mem_w16(A_PANELS + P_STATE + (u32)off, 0);
    return -1;
}

// N64 0x800F28CC: the overlay draw: ovla_800F00C0 when u16 0x801066E0 != 0, the info panels (info_panels_draw,
// a1 = 0), then ovla_800F0748 when s16 0x80106674 >= 0. Called from ovl_c (0x80117C20) and ovl_b (0x801076D8).
void info_overlay_draw(u32 *dl) {
    u32 cur = *dl;   // sp+16
    if (mem_u16(A_LAYER_A_ON) != 0)
        ovla_800F00C0(&cur);
    info_panels_draw(&cur, 0);
    if (mem_s16(A_LAYER_B) >= 0)
        ovla_800F0748(&cur);
    *dl = cur;
}

}  // namespace nm
