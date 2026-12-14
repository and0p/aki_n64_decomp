// ovl_c (the menus) 0x80122FBC-0x8012412C: the pulsing cursor frame (texture 17795) drawn around a selected item, the
// green cursor sparkles of the select screens (item kind 0x87), the drawer of item kinds 0x85xx (the Championship
// title screen: title icons, the focused title's belt, its progress bar and percent, its holders' portraits and
// names) and the lookup of the focused title item. Static decomp from the asm (ovl_c IDA build), not yet run against a
// recording; nothing calls these yet.
#include "nm_ovlc_25.h"
#include "nm_libultra.h"            // virt_to_phys
#include "nm_main_attires.h"        // wrestler_roster_word, roster_block_lookup, attire_appearance_byte60
#include "nm_main_text_objects.h"   // text_dl_tlut
#include "nm_strings.h"             // string_get_a
#include "nm_ovla_01.h"             // tab16_offsets_get, tab16_offsets_apply
#include "nm_ovla_05.h"             // res_acquire
#include "nm_ovla_06.h"             // dl_load_tex_id
#include "nm_ovla_17.h"             // champ_path_percent
#include "nm_ovlc_03.h"             // game_mode_get
#include "nm_ovlc_19.h"             // gfx_prim_gray, vtx_quad_st_spans, gfx_quad_from_corners, gfx_fill_quad,
                                    // span_fit_center

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN      = 0x800457A4,  // s16: the current menu screen (index of the 312-byte records at 0x80158360)
    A_TITLES      = 0x800A3EB0,  // 7 title records of 52 bytes: u8 +2 / +3 the holders' wrestler indexes, +4 / +5
                                 //   their attires (title 1 is the tag title: two holders)
    // ovl_c data / bss
    A_KIND_TEX    = 0x80147F80,  // {u16 texture, u16 corner set} by kind low byte (kinds 0x8500-0x851F); corner set
                                 //   0 = the item's own vertices, else an index into A_CORNER_SETS
    A_BELT_TEX    = 0x801480FC,  // u16[7]: the belt texture of each title (17951, 17952, 17954-17957, 17953)
    A_CORNER_SETS = 0x8014BE64,  // u32[]: corner (vertex) lists; [2] = 0x8014AA58 is the cursor frame's
    A_FRAME_CORNERS = 0x8014BE6C,  // = A_CORNER_SETS[2]
    A_PULSE       = 0x8014FCFC,  // s32: the cursor frame's pulse 0..10 (0 in the image)
    A_PULSE_UP    = 0x8014FD00,  // s32: 1 while A_PULSE counts up (1 in the image)
    A_TITLE_KINDS = 0x8014FD04,  // u16[8]: the title items' kind words 0x8510-0x8517
    A_VTX_POOL    = 0x80158328,  // u32: the menu vertex pool's write pointer
    A_SCREENS     = 0x80158360,  // 43 x 312-byte screen records: s16 +4 cursor, u32 +20 the items (136 bytes each)
    A_SPARKLES    = 0x8015B7D0,  // 7 x 8 bytes: s8 +0 age (0 free), s8 +1 screen, s8 +2..+5 random 10..24, u16 +6
                                 //   the d-pad direction of the move that spawned it (nm_ovlc_05 menu_sparkle_spawn)
    // Stand-ins for the original's stack arrays {s32 x0, x1} / {s32 y0, y1} (the callees take N64 addresses):
    // menu_cursor_frame_draw sp+48 / sp+56, champ_title_item_draw sp+40 / sp+48. Not overlapping the other
    // stand-ins (0x807FF000..+0x110 nm_match, 0x807FF480 / 4C0 nm_ovla_17, 0x807FF600.. nm_ovla_10, 0x807FFA00..,
    // 0x807FFC00, 0x807FFE00). The original never writes these words.
    A_STK_XS      = 0x807FF3A0,
    A_STK_YS      = 0x807FF3A8,
};

// Item record (136 bytes; the fields used here).
enum : u32 {
    IT_FLAGS = 74,     // u16: bit 0x8 = half-fade (prim grey at half alpha)
    IT_84 = 84,        // s16: wobble phase (index into the 16-entry offset table of tab16_offsets_*)
    IT_ALPHA = 86,     // u8
    IT_87 = 87,        // u8: 0 = drawn bright (gets the cursor frame), else the grey level (128)
    IT_KIND = 96,      // u16: kind (high byte) and parameter (low byte)
    IT_MODEL = 104,    // u32: model; +4 the vertex list (8-byte vertices: s16 x, y, +4, +6)
    IT_SIZE = 136,
};
enum : u32 { SCR_CURSOR = 4, SCR_ITEMS = 20, SCR_SIZE = 312 };

// Texture header (resource cache; nm_ovla_06): +4 u16 width, +6 u16 height.
enum : u32 { TEX_W = 4, TEX_H = 6 };

// Textures / texts (resource ids).
enum : s32 {
    TEX_CURSOR_FRAME = 17795,  // the cursor frame (4-bit, drawn by ovlc_8011D894)
    TEX_TITLE_PANEL  = 17805,  // the three panels behind the focused title (kinds 0x8518 / 0x8519)
    TEX_PORTRAIT_FRAME = 17818,  // the frame around a holder's portrait
    TEX_PORTRAIT_BASE = 17843,   // + attire_appearance_byte60: a wrestler's portrait
    TEX_BELT_ALT_B   = 17958,  // title 0's belt when the holder's roster block field 41 is set (guess: a variant)
    TEX_BELT_ALT_A   = 17959,  // title 0's belt when the holder's roster word is 2
    TEX_BELT_LABEL   = 17961,  // drawn under the belt (kind 0x8518)
    TEX_PERCENT_LABEL = 17962, // drawn beside the progress bar (kind 0x8519)
};

constexpr u32 G_VTX_4 = 0x01004008;      // G_VTX: 4 vertices to slot 0
constexpr u32 G_QUAD_0132_0 = 0x07000206;  // G_QUAD (F3DEX2): (0, 1, 3) (0, 3, 2)
constexpr u32 G_QUAD_0132_1 = 0x00000604;
constexpr u32 G_PIPESYNC = 0xE7000000;
constexpr u32 G_SETPRIMCOLOR = 0xFA000000;
constexpr u32 G_SETCOMBINE_HI = 0xFC5196A3;  // the textured-quad combiner (texture x prim)
constexpr u32 G_SETCOMBINE_LO = 0x112CFE7F;

inline void dl_put(u32 &g, u32 w0, u32 w1) {
    mem_w32(g, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

inline void st_spans(u32 xs, u32 ys, s32 x0, s32 x1, s32 y0, s32 y1) {
    mem_w32(xs + 0, (u32)x0);
    mem_w32(xs + 4, (u32)x1);
    mem_w32(ys + 0, (u32)y0);
    mem_w32(ys + 4, (u32)y1);
}

// The textured quad emitted after a G_VTX: vtx_quad_st_spans at the pool (pool += 16 before the call, += 48 after,
// as the original does), then G_QUAD.
inline void pool_quad(u32 &g, u32 xs, u32 ys, s32 s0, s32 t0, s32 s1, s32 t1) {
    const u32 pool = mem_u32(A_VTX_POOL);
    mem_w32(A_VTX_POOL, pool + 16);
    vtx_quad_st_spans(pool, xs, ys, s0, t0, s1, t1);
    mem_w32(A_VTX_POOL, mem_u32(A_VTX_POOL) + 48);
    dl_put(g, G_QUAD_0132_0, G_QUAD_0132_1);
}

// Vertex `i` of the item's model (8 bytes each; reloaded through item +104 as the original does).
inline u32 item_vtx(u32 item, s32 i) { return mem_u32(mem_u32(item + IT_MODEL) + 4) + 8u * (u32)i; }

}  // namespace

// N64 0x80122FBC: the pulsing cursor frame around rectangle `corners` (vertex 0 = top-left, vertex 1 = bottom-right,
// s16 x / y). Each call steps the pulse 0x8014FCFC one way between 0 and 10 (direction 0x8014FD00, turning at the
// ends; it is stepped once per call, so per drawn item, not per frame). The rectangle grows by pulse * 1.5 + 3 in x
// and pulse * 0.5 + 1 in y (doubles, truncated), then is wobbled by the item's phase (+84, tab16_offsets_apply).
// Texture 17795 (TLUT 10, alpha 255, mode -1) is loaded by ovlc_8011D894; when it is ready the quad goes out as G_VTX
// (pool 0x80158328) + vtx_quad_st_spans (S 0..w, T 0..h) + G_QUAD. Always ends with G_PIPESYNC and
// G_SETOTHERMODE_H (0xE3001001: text LUT = 0x8000, G_TT_RGBA16).
// The original also fills a dead 16-byte stack record (sp+32: x0, y0, 0, 0, x1, y1, 128, 32 as s16) nothing reads.
void menu_cursor_frame_draw(u32 *dl, u32 item, u32 corners) {
    u32 g = *dl;  // sp+64
    if (mem_s32(A_PULSE_UP) != 0) {
        const s32 p = mem_s32(A_PULSE) + 1;
        mem_w32(A_PULSE, (u32)p);
        if (!(p < 11)) {
            mem_w32(A_PULSE_UP, 0);
            mem_w32(A_PULSE, 10);
        }
    } else {
        const s32 p = mem_s32(A_PULSE) - 1;
        mem_w32(A_PULSE, (u32)p);
        if (p <= 0) {
            mem_w32(A_PULSE_UP, 1);
            mem_w32(A_PULSE, 0);
        }
    }
    const f64 c = (f64)mem_s32(A_PULSE);
    f64 gx = c * 1.5;  // 0x80154E88
    f64 gy = c * 0.5;  // 0x80154E90
    gx = gx + 3.0;     // 0x80154E98
    gy = gy + 1.0;     // 0x80154EA0
    const s16 x0 = (s16)(s32)((f64)mem_s16(corners + 0) - gx);
    const s16 y0 = (s16)(s32)((f64)mem_s16(corners + 2) - gy);
    const s16 x1 = (s16)(s32)((f64)mem_s16(corners + 8) + gx);
    const s16 y1 = (s16)(s32)((f64)mem_s16(corners + 10) + gy);
    st_spans(A_STK_XS, A_STK_YS, x0, x1, y0, y1);
    tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
    u32 w, h;  // sp+68 / sp+72
    if (ovlc_8011D894(&g, mem_u32(A_VTX_POOL), TEX_CURSOR_FRAME, &w, &h, 10, 255, -1) != 0) {
        const u32 at = g;
        g += 8;
        mem_w32(at, G_VTX_4);
        mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
        pool_quad(g, A_STK_XS, A_STK_YS, 0, 0, (s32)w, (s32)h);
    }
    dl_put(g, G_PIPESYNC, 0);
    dl_put(g, 0xE3001001, 0x8000);  // G_SETOTHERMODE_H: G_MDSFT_TEXTLUT = G_TT_RGBA16
    *dl = g;
}

// N64 0x801232A4: item kind 0x87 (0x8700 + slot): draws cursor sparkle `slot` (0x8015B7D0 + 8 * slot; spawned by
// menu_sparkle_spawn on screens 2-4 when the cursor moves, freed by menu_sparkles_update at age 11). Nothing while
// its age (s8 +0) is 0 or less. Otherwise four 1-unit-wide green lines (gfx_fill_quad, RGB 63 / 255 / 63, alpha
// 255 - 16 * (age - 1) held to 0..255, no fade) along the edges of the item's rectangle (model vertex 0 top-left,
// vertex 1 bottom-right; item-local coordinates), one per random byte r = s8 +2+i:
//  i = 1 / 3 (odd): a vertical line just right of vertex 1's x (i = 1) or just left of vertex 0's x (i = 3), with
//    L = (3r / 10) * age: d-pad up (0x800) y 0..L, down (0x400) y -L..0, else y -l..l with l = (3r / 10) * (age / 2).
//  i = 0 / 2 (even): a horizontal line just above vertex 0's y (i = 0) or just below vertex 1's y (i = 2), with
//    L = (7r / 10) * age: d-pad left (0x200) x 0..L, right (0x100) x -L..0, else x -l..l, l = (7r / 10) * (age / 2).
// So the streaks lengthen as the sparkle ages and fade out; the direction (u16 +6) picks which way they trail.
// Then the age is incremented (u8 store).
void menu_sparkle_draw(u32 *dl, u32 item, s32 slot) {
    u32 g = *dl;  // sp+40
    const u32 sp = A_SPARKLES + ((u32)slot << 3);  // s4
    const u32 vtx = mem_u32(mem_u32(item + IT_MODEL) + 4);  // s5
    const s32 age = mem_s8(sp + 0);  // s3
    if (age > 0) {
        const s32 half = age / 2;  // s6
        for (s32 i = 0; i < 4; i++) {
            const s32 r = mem_s8(sp + 2 + (u32)i);
            s32 x0, y0, x1, y1;  // a1, a2, a3, a0
            if (i & 1) {
                if (i & 2) {
                    const s32 v = mem_s16(vtx + 0);
                    x0 = v - 1;
                    x1 = v;
                } else {
                    x0 = mem_s16(vtx + 8);
                    x1 = x0 + 1;
                }
                const u16 dir = mem_u16(sp + 6);
                y0 = 0;
                if (dir & 0x800) {
                    y1 = ((r * 3) / 10) * age;
                } else if (dir & 0x400) {
                    y1 = 0;
                    y0 = -(((r * 3) / 10) * age);
                } else {
                    const s32 l = ((r * 3) / 10) * half;
                    y0 = -l;
                    y1 = l;
                }
            } else {
                if (i & 2) {
                    y0 = mem_s16(vtx + 10);
                    y1 = y0 + 1;
                } else {
                    const s32 v = mem_s16(vtx + 2);
                    y0 = v - 1;
                    y1 = v;
                }
                const u16 dir = mem_u16(sp + 6);
                x0 = 0;
                if (dir & 0x200) {
                    x1 = ((r * 7) / 10) * age;
                } else if (dir & 0x100) {
                    x1 = 0;
                    x0 = -(((r * 7) / 10) * age);
                } else {
                    const s32 l = ((r * 7) / 10) * half;
                    x0 = -l;
                    x1 = l;
                }
            }
            s32 alpha = 255 - (mem_s8(sp + 0) - 1) * 16;  // sll 4
            if (!(alpha < 256))
                alpha = 255;
            if (alpha < 0)
                alpha = 0;
            gfx_fill_quad(&g, x0, y0, x1, y1, 63, 255, 63, alpha, 0);
        }
        mem_w8(sp + 0, (u8)(mem_u8(sp + 0) + 1));
    }
    *dl = g;
}

// N64 0x80123588: item kinds 0x85xx: the Championship mode's title screen (the seven titles, records 0x800A3EB0;
// which one is focused comes from champ_focus_title_index, the cursor item's kind 0x8510-0x8516 -> 0-6).
// Prim colour first: a grey item (+87 != 0): with flags 0x8 gfx_prim_gray(128, alpha / 2), else prim alpha only; a
// bright item (+87 == 0): the cursor frame (menu_cursor_frame_draw with corners 0x8014AA58) unless the screen is 1,
// then prim RGB 0x00 0x6F 0xFF with the alpha. Then by the kind word:
//  0x8518 / 0x8519: with a focused title, three textured panels (texture 17805) over vertex pairs (0, 1), (2, 3),
//    (4, 5) with their S / T from the vertices' +4 / +6, then G_PIPESYNC. (Each pair's G_VTX goes out even when the
//    texture is not ready.)
//    0x8518: the focused title's belt (0x801480FC[title]; for title 0 outside Championship mode (game mode != 8) a
//      variant: 17959 when the holder's roster word is 2, else 17958 when its roster block field 41 is non-zero)
//      as a quad on corners from vertex 6 (gfx_quad_from_corners, wobbled by the +84 phase), then texture 17961 over
//      vertices 10 / 11.
//    0x8519: the title's progress (champ_path_percent): a blue bar (0, 0, 255, alpha / 2) over vertices 8 / 9, a red
//      fill (255, 0, 0) of `percent` units from vertex 8's x, texture 17962 over vertices 10 / 11 and the number
//      percent * 10 (text flags 176, centred, width 48) over vertices 12 / 13.
//  0x851A: the holders' portraits (two for title 1, the tag title; one otherwise): per holder, frame texture 17818
//    (TLUT 3, alpha / 2, mode 2) over its rectangle grown by 6, then the portrait 17843 + attire_appearance_byte60
//    over the rectangle. Rectangle = vertices (0, 1) for one holder; (2, 3) and (4, 5) for two.
//  0x851B: the holders' names (string_get_a of the holder's roster word and attire; text flags 48), centred in the
//    same rectangles (span_fit_center to vertex b's +4 width), drawn by ovlc_8011CE80.
//  any other: (0x8530 first sets prim alpha only) the texture 0x80147F80[param] as a wobbled quad on the item's own
//    vertices or on corner set 0x8014BE64[0x80147F82[param]], padded by 2 units when the item is bright.
// Always ends with G_PIPESYNC. `param` is the kind word's low byte.
void champ_title_item_draw(u32 *dl, u32 item, s32 param) {
    u32 g = *dl;  // sp+56
    s32 bright;   // s4 (pad mode for gfx_quad_from_corners on the default path)
    if (mem_u8(item + IT_87) != 0) {
        bright = 0;
        if (mem_u16(item + IT_FLAGS) & 0x8) {
            const u32 at = g;
            g += 8;
            gfx_prim_gray(at, 128, mem_u8(item + IT_ALPHA) >> 1);
        } else {
            dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
        }
    } else {
        bright = 1;
        if (mem_s16(A_SCREEN) != 1)
            menu_cursor_frame_draw(&g, item, mem_u32(A_FRAME_CORNERS));
        dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA) | 0x006FFF00u);
    }

    const u32 kind = mem_u16(item + IT_KIND);
    const u32 xs = A_STK_XS;  // sp+40 {x0, x1}
    const u32 ys = A_STK_YS;  // sp+48 {y0, y1}

    if (kind == 0x851A || kind == 0x851B) {
        dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
        s32 holders = 1;  // s6
        const s32 title = champ_focus_title_index();  // s2
        if (title == 1)
            holders = 2;
        if ((u32)title < 7) {
            const u32 rec = A_TITLES + 52u * (u32)title;  // s4
            for (s32 h = 0; h < holders; h++) {  // s5
                const s32 roster = wrestler_roster_word(h == 0 ? mem_u8(rec + 2) : mem_u8(rec + 3));
                const s32 attire = h == 0 ? mem_u8(rec + 4) : mem_u8(rec + 5);
                s32 va, vb;  // the rectangle's corner vertices
                if (kind == 0x851A) {
                    const s32 tex = (s8)attire_appearance_byte60(roster & 0xFFFF, attire) + TEX_PORTRAIT_BASE;  // s7
                    if (holders == 1) {
                        va = 0;
                        vb = 1;
                    } else if (h == 0) {
                        va = 2;
                        vb = 3;
                    } else {
                        va = 4;
                        vb = 5;
                    }
                    st_spans(xs, ys, mem_s16(item_vtx(item, va) + 0) - 6, mem_s16(item_vtx(item, vb) + 0) + 6,
                             mem_s16(item_vtx(item, va) + 2) - 6, mem_s16(item_vtx(item, vb) + 2) + 6);
                    u32 w, h2;  // sp+60 / sp+64
                    if (ovlc_8011D894(&g, mem_u32(A_VTX_POOL), TEX_PORTRAIT_FRAME, &w, &h2, 3,
                                      mem_u8(item + IT_ALPHA) >> 1, 2) != 0) {
                        const u32 at = g;
                        g += 8;
                        mem_w32(at, G_VTX_4);
                        mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
                        pool_quad(g, xs, ys, 0, 0, (s32)w, (s32)h2);
                        dl_put(g, 0xE3001001, 0x8000);  // G_SETOTHERMODE_H: G_MDSFT_TEXTLUT = G_TT_RGBA16
                    }
                    st_spans(xs, ys, mem_s16(item_vtx(item, va) + 0), mem_s16(item_vtx(item, vb) + 0),
                             mem_s16(item_vtx(item, va) + 2), mem_s16(item_vtx(item, vb) + 2));
                    const u32 at = g;
                    g += 8;
                    mem_w32(at, G_VTX_4);
                    mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
                    dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
                    const u32 t = dl_load_tex_id(&g, tex & 0xFFFF);
                    if (t != 0)
                        pool_quad(g, xs, ys, 0, 0, mem_u16(t + TEX_W), mem_u16(t + TEX_H));
                } else {
                    const u32 name = string_get_a(roster & 0xFFFF, attire);
                    if (name == 0)
                        continue;
                    const u32 text = res_acquire((s32)name, 48);  // s0
                    if (text == 0)
                        continue;
                    text_dl_tlut(&g);
                    if (holders == 1) {
                        va = 0;
                        vb = 1;
                    } else if (h == 0) {
                        va = 2;
                        vb = 3;
                    } else {
                        va = 4;
                        vb = 5;
                    }
                    st_spans(xs, ys, mem_s16(item_vtx(item, va) + 0), mem_s16(item_vtx(item, vb) + 0),
                             mem_s16(item_vtx(item, va) + 2), mem_s16(item_vtx(item, vb) + 2));
                    // The original also stores vertex b's +4 / +6 at sp+60 / sp+64; nothing reads them.
                    const s32 width = span_fit_center(text, xs, mem_s16(item_vtx(item, vb) + 4));
                    ovlc_8011CE80(&g, text, xs, ys, 0, width);
                }
            }
        }
    } else if (kind == 0x8518 || kind == 0x8519) {
        dl_put(g, G_SETCOMBINE_HI, G_SETCOMBINE_LO);
        const u32 vtx = mem_u32(mem_u32(item + IT_MODEL) + 4);  // s4
        const s32 title = champ_focus_title_index();             // s2
        if ((u32)title < 7) {
            for (s32 k = 0; k < 3; k++) {  // s5
                const u32 v = vtx + 16u * (u32)k;  // s1: vertices 2k, 2k + 1
                mem_w32(xs + 0, (u32)(s32)mem_s16(v + 0));
                mem_w32(ys + 0, (u32)(s32)mem_s16(v + 2));
                mem_w32(xs + 4, (u32)(s32)mem_s16(v + 8));
                mem_w32(ys + 4, (u32)(s32)mem_s16(v + 10));
                const u32 at = g;
                g += 8;
                mem_w32(at, G_VTX_4);
                mem_w32(at + 4, virt_to_phys(mem_u32(A_VTX_POOL)));
                if (dl_load_tex_id(&g, TEX_TITLE_PANEL) != 0)
                    pool_quad(g, xs, ys, mem_s16(v + 4), mem_s16(v + 6), mem_s16(v + 12), mem_s16(v + 14));
            }
            dl_put(g, G_PIPESYNC, 0);
        }
        if (mem_u16(item + IT_KIND) == 0x8518) {
            tab16_offsets_get(mem_s16(item + IT_84), xs, ys);
            if ((u32)title < 7) {
                s32 belt = mem_u16(A_BELT_TEX + 2u * (u32)title);  // s0
                if (game_mode_get() != 8 && title == 0) {
                    const s32 roster = wrestler_roster_word(mem_u8(A_TITLES + 2)) & 0xFFFF;
                    if (roster == 2)
                        belt = TEX_BELT_ALT_A;
                    else if (roster_block_lookup(roster, 41) != 0)
                        belt = TEX_BELT_ALT_B;
                }
                const u32 tex = dl_load_tex_id(&g, belt);
                if (gfx_quad_from_corners(&g, vtx + 48, tex, xs, ys, 1, 0, (s32)item) != 0)
                    dl_put(g, G_QUAD_0132_0, G_QUAD_0132_1);
                st_spans(xs, ys, mem_s16(vtx + 80), mem_s16(vtx + 88), mem_s16(vtx + 82), mem_s16(vtx + 90));
                res_acquire(TEX_BELT_LABEL, 0);  // result unused (gets the resource loading)
                ovlc_80122D88(&g, TEX_BELT_LABEL, xs, ys);
            }
        } else if ((u32)title < 7) {
            const s32 half_alpha = mem_u8(item + IT_ALPHA) >> 1;
            gfx_fill_quad(&g, mem_s16(vtx + 64), mem_s16(vtx + 66), mem_s16(vtx + 72), mem_s16(vtx + 74), 0, 0, 255,
                          half_alpha, 1);
            const s32 percent = champ_path_percent(title);  // s1
            if (percent != 0) {
                const s32 x = mem_s16(vtx + 64);
                gfx_fill_quad(&g, x, mem_s16(vtx + 66), x + percent, mem_s16(vtx + 74), 255, 0, 0,
                              mem_u8(item + IT_ALPHA) >> 1, 1);
            }
            dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
            st_spans(xs, ys, mem_s16(vtx + 80), mem_s16(vtx + 88), mem_s16(vtx + 82), mem_s16(vtx + 90));
            res_acquire(TEX_PERCENT_LABEL, 0);  // result unused
            ovlc_80122D88(&g, TEX_PERCENT_LABEL, xs, ys);
            st_spans(xs, ys, mem_s16(vtx + 96), mem_s16(vtx + 104), mem_s16(vtx + 98), mem_s16(vtx + 106));
            ovlc_8011D5C8(&g, percent * 10, 176, xs, ys, 0x8000, 48);
        }
    } else {
        if (kind == 0x8530)
            dl_put(g, G_SETPRIMCOLOR, mem_u8(item + IT_ALPHA));
        tab16_offsets_get(mem_s16(item + IT_84), xs, ys);
        dl_put(g, G_SETCOMBINE_HI, G_SETCOMBINE_LO);
        const u32 e = A_KIND_TEX + ((u32)param << 2);
        const u32 set = mem_u16(e + 2);  // s2
        u32 corners;
        u32 tex;
        if (set != 0) {
            tex = dl_load_tex_id(&g, mem_u16(e + 0));
            corners = mem_u32(A_CORNER_SETS + (set << 2));
        } else {
            tex = dl_load_tex_id(&g, mem_u16(e + 0));
            corners = mem_u32(mem_u32(item + IT_MODEL) + 4);
        }
        gfx_quad_from_corners(&g, corners, tex, xs, ys, 1, bright, (s32)item);
        dl_put(g, G_QUAD_0132_0, G_QUAD_0132_1);
    }
    dl_put(g, G_PIPESYNC, 0);
    *dl = g;
}

// N64 0x801240AC: the current screen's focused item (screen 0x800457A4, cursor +4, items +20): the index (0-7) of
// its kind word in 0x8014FD04 (0x8510-0x8517: the title icons of the Championship title screen; 7 = 0x8517, not a
// title record), or -1.
s32 champ_focus_title_index() {
    const s32 screen = mem_s16(A_SCREEN);
    const u32 rec = A_SCREENS + (u32)screen * SCR_SIZE;
    const u32 it = mem_u32(rec + SCR_ITEMS) + (u32)mem_s16(rec + SCR_CURSOR) * IT_SIZE;
    const u16 kind = mem_u16(it + IT_KIND);
    for (s32 i = 0; i < 8; i++) {
        if (kind == mem_u16(A_TITLE_KINDS + 2u * (u32)i))
            return i;
    }
    return -1;
}

}  // namespace nm
