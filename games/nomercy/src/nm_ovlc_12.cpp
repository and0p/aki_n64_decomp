// ovl_c (the menus) 0x80113A30-0x80114798: the wrestler-select screen's info panels. The profile line under the
// preview (name, two numbers from the attire / profile, the attire number), tinted 4-bit texture quads, a plain
// textured quad, the preview's badge (two quads) and the match-layout panel that shows the selected style's slots.
// Static decomp from the asm (ovl_c IDA build), not yet run against a recording; nothing calls these yet.
#include "nm_ovlc_12.h"
#include "nm_main_attires.h"   // attire_field74
#include "nm_ovla_03.h"        // text_draw_fit
#include "nm_ovla_05.h"        // quad_vtx_rgb_set, texels_to_ia_mask
#include "nm_ovla_06.h"        // tex_fetch_split, dl_load_tex_id
#include "nm_strings.h"        // string_get_a, string_get_value, roster_wrestler_index

#include <cstring>

namespace nm {

namespace {

enum : u32 {
    // Display lists in ovl_a's data, called with G_DL by their segment-0 (physical) address.
    DL_TEXT_END   = 0x000F37B0,  // restores the mode after a scaled text (nm_ovla_03)
    DL_QUAD_MODE  = 0x000F3780,  // combiner / othermode for textured quads (nm_ovla_05 A_DL_LOGO_MODE)
    DL_QUAD_VTX   = 0x000F3748,  // G_VTX 4 vertices from 0x800F3688, Z = 0 for each (nm_ovla_05 A_DL_LOGO_VTX)
    A_TLUTS       = 0x800F39C0,  // ovl_a data: 16-colour IA16 TLUTs, 32 bytes each (tinted_quad_draw's `tlut`)
    // main segment
    A_CHAMP_PATH  = 0x800A9579,  // s8: Championship mode's title / path chosen in the menu
    A_CATEGORY    = 0x800A957C,  // u32: match category word (match_rules.md: 0x01 single, 0x02 tag, 0x04 triple
                                 //      threat, 0x08 handicap, 0x80 guest referee, 0x200 Royal Rumble, 0x20000 the
                                 //      Royal Rumble's entrant flag)
    A_IN_RING     = 0x800A958C,  // s16: wrestlers in the ring (4 in a Royal Rumble)
    // ovl_c data / bss
    A_FALLBACK_NAMES = 0x80145448,  // 8-byte entries by roster (game mode 12, empty name); lies inside ovl_c's code
                                    // (0x801453D4) in the image, so the data must be written at run time (guess)
    S_QQ          = 0x80154AB0,  // " ??"
    S_QQQ         = 0x80154AB8,  // "???"
    S_EXCL        = 0x80154AC0,  // "!!!"
    S_LABEL       = 0x80154AC8,  // "$8 $9   " (escape codes; a label in front of the attire number, guess)
    A_RECT_TABLES = 0x80149058,  // 16-byte rects {s32 x0, y0, x1, y1} for the match-layout panel (see below)
    A_VTX_PAGE    = 0x80149FB0,  // s32: selects the vertex buffers below (a frame-buffer parity, guess)
    A_PULSE       = 0x80149FB4,  // s32: the panel glow, stepped -11..11 and back (match_layout_panel_draw)
    A_PULSE_UP    = 0x80149FB8,  // s32: 1 while A_PULSE counts up
    A_FLASH       = 0x8014A4E0,  // s32: frames since the preview portrait appeared (0x8015833C), held at 16
    A_PORTRAIT    = 0x8015833C,  // s32: set to 1 when preview_model_set adds a portrait (nm_ovlc_04)
    A_BADGE_VTX   = 0x80155650,  // u32: the badge's vertex buffer, 0x80155668 + 128 * page (8 vertices)
    A_BADGE_VTX_N = 0x80155654,  // s32: vertices used in it
    A_PANEL_VTX   = 0x80155658,  // u32: the layout panel's vertex buffer, 0x80155770 + 2048 * page (128 vertices)
    A_PANEL_VTX_N = 0x8015565C,  // s32: vertices used in it
    A_BADGE_VTX_BUF = 0x80155668,
    A_PANEL_VTX_BUF = 0x80155770,
};

// Texture header (resource cache; nm_ovla_06): +4 u16 width, +6 u16 height.
enum : u32 { TEX_W = 4, TEX_H = 6 };

inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// G_MODIFYVTX G_MWO_POINT_XYSCREEN value: x * 4 in the high half, y * 4 in the low half (sll 18 / srl 16).
inline u32 xy_screen(s32 x, s32 y) { return ((u32)y << 18 >> 16) | ((u32)x << 18); }

inline f32 f32_bits(u32 v) {
    f32 f;
    std::memcpy(&f, &v, 4);
    return f;
}

// Appends the 4 G_MODIFYVTX XY (x0,y0) (x1,y0) (x0,y1) (x1,y1), the 4 ST (0,0) (w,0) (0,h) (w,h) (10.5) and
// G_QUAD (0,1,3) (0,3,2) at p (72 bytes), as tex_quad_draw and tinted_quad_draw both write them.
inline void quad_cmds(u32 p, s32 x0, s32 y0, s32 x1, s32 y1, u32 tex) {
    const u32 w = mem_u16(tex + TEX_W);
    const u32 h = mem_u16(tex + TEX_H);
    dl_put(p + 0, 0x02180000u, xy_screen(x0, y0));   // G_MODIFYVTX vtx 0 XY
    dl_put(p + 8, 0x02180002u, xy_screen(x1, y0));   // vtx 1
    dl_put(p + 16, 0x02180004u, xy_screen(x0, y1));  // vtx 2
    dl_put(p + 24, 0x02180006u, xy_screen(x1, y1));  // vtx 3
    dl_put(p + 32, 0x02140000u, 0);                  // G_MODIFYVTX vtx 0 ST (0, 0)
    dl_put(p + 40, 0x02140002u, w << 21);            // (w, 0)
    dl_put(p + 48, 0x02140004u, h << 21 >> 16);      // (0, h)
    dl_put(p + 56, 0x02140006u, (h << 21 >> 16) | (w << 21));  // (w, h)
    dl_put(p + 64, 0x07000206u, 0x00000604u);        // G_QUAD (0,1,3) (0,3,2)
}

}  // namespace

// N64 0x80113A30: the profile line of a wrestler (roster word, attire) on the select screen, all at `alpha` (the
// texts' scale argument too, 255 = full size). Appends G_DL DL_TEXT_END and G_SETPRIMCOLOR (0, 0, 0, alpha), then
// five text_draw_fit calls (key >= 0 draws a number) and a box:
//  1. the name, centred at (125, 198) in 165 x 18, flags 0x8030: string_get_a(roster, attire); in game mode 12 a
//     name of length 0 is replaced by the 8-byte entry A_FALLBACK_NAMES + 8 * roster (string_get_a is then called
//     twice).
//  2. attire_field74 (0-39) at (240, 188) in 70 x 18, flags 3120: the number v + 60 for 0-35 (60-95: a height in
//     inches, guess), " ??" for 36, "???" for 37, "!!!" for 38, the number 78 for 39 (via 18 + 60).
//  3. string_get_value (0-503) at (305, 188) in 50 x 18: the number v + 100 for 0-499 (100-599: a weight, guess)
//     with flags 1136; " ??" / "???" / "!!!" for the classes 500 / 501 / 502 with flags 1072; the number 400 for 503
//     with flags 1136. Any other value (over 503, only from the 276-byte profiles) reuses item 2's key and flags.
//  4. S_LABEL "$8 $9   " at (260, 205) in 90 x 18, flags 1072.
//  5. the number attire + 1 at (320, 205) in 30 x 18, flags 48.
// Then tex_quad_draw of texture 17816 from (320 - 13a/255, 205 - 11a/255) to (320 + 13a/255, 205 + 11a/255) at
// alpha 255: a box around the attire number that grows with alpha (C division).
void profile_stats_draw(u32 *dl, s32 roster, s32 attire, s32 alpha) {
    u32 p = *dl;  // sp+32
    dl_put(p, 0xDE000000u, DL_TEXT_END);              // G_DL
    dl_put(p + 8, 0xFA000000u, (u32)alpha & 0xFF);    // G_SETPRIMCOLOR (0, 0, 0, alpha)
    p += 16;

    u32 name;
    if (ovlc_801091F0() == 12 && func_8003D7C0(string_get_a(roster, attire)) == 0)
        name = A_FALLBACK_NAMES + ((u32)roster << 3);
    else
        name = string_get_a(roster, attire);
    text_draw_fit(&p, (s32)name, 125, 198, alpha, 0x8030, 165, 18);

    s32 key;                // s0
    u32 flags = 3120;       // s1
    const s32 v = attire_field74(roster, attire);
    if (v == 36)
        key = (s32)S_QQ;
    else if (v == 37)
        key = (s32)S_QQQ;
    else if (v == 38)
        key = (s32)S_EXCL;
    else
        key = profile_field74_value(v == 39 ? 18 : v);
    text_draw_fit(&p, key, 240, 188, alpha, flags, 70, 18);

    const s32 size = string_get_value(roster, attire);
    if (size < 500) {
        key = size + 100;
        flags = 1136;
    } else if (size == 500) {
        key = (s32)S_QQ;
        flags = 1072;
    } else if (size == 501) {
        key = (s32)S_QQQ;
        flags = 1072;
    } else if (size == 502) {
        key = (s32)S_EXCL;
        flags = 1072;
    } else if (size == 503) {
        key = 400;
        flags = 1136;
    }  // else: key and flags stay item 2's
    text_draw_fit(&p, key, 305, 188, alpha, flags, 50, 18);

    text_draw_fit(&p, (s32)S_LABEL, 260, 205, alpha, 1072, 90, 18);
    text_draw_fit(&p, attire + 1, 320, 205, alpha, 48, 30, 18);

    const s32 dx = (alpha * 13) / 255;
    const s32 dy = (alpha * 11) / 255;
    tex_quad_draw(&p, 17816, 320 - dx, 205 - dy, 320 + dx, 205 + dy, 255);
    *dl = p;
}

// N64 0x80113D90: attire_field74's value as the number profile_stats_draw shows: v + 60.
s32 profile_field74_value(s32 v) { return v + 60; }

// N64 0x80113D98: sets the alpha byte (+15) of the 4 vertices (16 bytes each) at vtx (the companion of
// quad_vtx_rgb_set).
void quad_vtx_alpha_set(u32 vtx, s32 alpha) {
    for (s32 i = 3; i >= 0; i--, vtx += 16)
        mem_w8(vtx + 15, (u8)alpha);
}

// N64 0x80113DB4: draws texture `tex_id` (a 4-bit image, loaded as IA4 through the IA16 TLUT A_TLUTS + 32 * tlut)
// as a quad over the 4 vertices at vtx, coloured by the vertices: their RGB from quad_vtx_rgb_set(vtx, color)
// (0x800F3B20: 0 red, 1 green, 2 near-black, 3 pink, 4 lime, 5 gold, 6 cyan) and their alpha `alpha`. Nothing
// (*dl untouched) when the texture is not loaded (tex_fetch_split). The list: G_SETOTHERMODE_H cycle type 1-cycle
// and perspective texturing, a combiner, a render mode; texels_to_ia_mask of the texture's own palette with write 0
// and scale 0.3333f (0.5f for texture 17825), whose result is not used; the vertex colours; TLUT mode IA16, the
// TLUT load into TMEM 0x100 (tile 7), the image as a 16-bit block load (tile 7), tile 0 as IA4 with its size, G_VTX
// of the 4 vertices, the corners (x0,y0)-(x1,y1) and ST 0..w / 0..h, G_QUAD, a pipe sync.
void tinted_quad_draw(u32 *dl, u32 vtx, s32 tex_id, s32 tlut, s32 x0, s32 y0, s32 x1, s32 y1, s32 color,
                      s32 alpha) {
    u32 p = *dl;  // s7
    const u32 id = (u32)tex_id & 0xFFFF;
    u32 img, pal;  // sp+48, sp+52
    const u32 tex = tex_fetch_split((s32)id, &img, &pal);
    if (tex == 0) {
        *dl = p;
        return;
    }
    dl_put(p, 0xE3000A01u, 0);              // G_SETOTHERMODE_H cycle type: G_CYC_1CYCLE
    dl_put(p + 8, 0xE3000C00u, 0x00080000u);  // G_SETOTHERMODE_H texture perspective: G_TP_PERSP
    dl_put(p + 16, 0xFC40C281u, 0xFF87FFFFu);  // G_SETCOMBINE
    dl_put(p + 24, 0xE200001Cu, 0x00504240u);  // G_SETOTHERMODE_L render mode
    p += 32;
    f32 scale = f32_bits(0x3EAAA64Cu);  // 0.3333f
    if (id == 17825)
        scale = 0.5f;
    texels_to_ia_mask(pal, 0, scale);  // result unused
    quad_vtx_rgb_set(vtx, color);
    quad_vtx_alpha_set(vtx, (u8)alpha);  // the caller's byte (lbu)

    dl_put(p, 0xE3001001u, 0xC000);                           // G_SETOTHERMODE_H texture LUT: G_TT_IA16
    dl_put(p + 8, 0xFD100000u, A_TLUTS + ((u32)tlut << 5));   // G_SETTIMG RGBA16 width 1: the TLUT
    dl_put(p + 16, 0xE8000000u, 0);                           // G_RDPTILESYNC
    dl_put(p + 24, 0xF5000100u, 0x07000000u);                 // G_SETTILE tmem 0x100, tile 7
    dl_put(p + 32, 0xE6000000u, 0);                           // G_RDPLOADSYNC
    dl_put(p + 40, 0xF0000000u, 0x0703C000u);                 // G_LOADTLUT tile 7, 16 colours
    dl_put(p + 48, 0xE7000000u, 0);                           // G_RDPPIPESYNC
    dl_put(p + 56, 0xFD700000u, img);                         // G_SETTIMG IA 16-bit: the image
    dl_put(p + 64, 0xF5700000u, 0x07080200u);                 // G_SETTILE IA 16-bit, tile 7
    dl_put(p + 72, 0xE6000000u, 0);                           // G_RDPLOADSYNC
    // G_LOADBLOCK tile 7: lrs = (w * h + 3) / 4 - 1 (held to 2047), dxt = (2047 + w / 16) / (w / 16) (0 if w < 16).
    const u32 w = mem_u16(tex + TEX_W);
    const s32 words = (s32)(w >> 4);
    const s32 dxt_num = words == 0 ? 2048 : words + 2047;
    s32 lrs = (((s32)(w * mem_u16(tex + TEX_H)) + 3) >> 2) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    const u32 dxt = words != 0 ? (u32)(dxt_num / words) & 0xFFF : (u32)dxt_num & 0xFFF;
    dl_put(p + 80, 0xF3000000u, ((((u32)lrs & 0xFFF) << 12) | 0x07000000u) | dxt);
    dl_put(p + 88, 0xE7000000u, 0);                           // G_RDPPIPESYNC
    // G_SETTILE IA 4-bit, line ((w / 2 + 7) >> 3), tile 0, the clamp / mirror bits 0x00080200.
    const u32 line = (u32)((s32)((mem_u16(tex + TEX_W) >> 1) + 7) >> 3) & 0x1FF;
    dl_put(p + 96, 0xF5600000u | (line << 9), 0x00080200u);
    // G_SETTILESIZE tile 0: (0, 0)-((w - 1) * 4, (h - 1) * 4).
    const u32 lrx = (((u32)mem_u16(tex + TEX_W) - 1) << 2) & 0xFFF;
    const u32 lry = (((u32)mem_u16(tex + TEX_H) - 1) << 2) & 0xFFF;
    dl_put(p + 104, 0xF2000000u, (lrx << 12) | lry);
    dl_put(p + 112, 0x01004008u, vtx);                        // G_VTX 4 vertices at 0
    quad_cmds(p + 120, x0, y0, x1, y1, tex);
    dl_put(p + 192, 0xE7000000u, 0);                          // G_RDPPIPESYNC
    *dl = p + 200;
}

// N64 0x80114294: draws texture `tex_id` untinted as a quad from (x0, y0) to (x1, y1): G_DL DL_QUAD_MODE, G_DL
// DL_QUAD_VTX (the shared 4 vertices), G_SETENVCOLOR (0, 0, 0, 255), G_SETPRIMCOLOR (0x27, 0x00, 0x55, alpha) (a
// dark purple) for texture 17824 or (0, 0, 0, alpha) for any other, a render mode, then dl_load_tex_id and, when the
// texture is loaded, the corners, ST 0..w / 0..h and G_QUAD.
void tex_quad_draw(u32 *dl, s32 tex_id, s32 x0, s32 y0, s32 x1, s32 y1, s32 alpha) {
    const u32 a = (u32)alpha & 0xFF;  // lbu of the stack argument's low byte
    const u32 p = *dl;  // sp+16
    dl_put(p, 0xDE000000u, DL_QUAD_MODE);   // G_DL
    dl_put(p + 8, 0xDE000000u, DL_QUAD_VTX);  // G_DL
    dl_put(p + 16, 0xFB000000u, 0x000000FFu);  // G_SETENVCOLOR (0, 0, 0, 255)
    if (((u32)tex_id & 0xFFFF) == 17824)
        dl_put(p + 24, 0xFA000000u, a | 0x27005500u);  // G_SETPRIMCOLOR
    else
        dl_put(p + 24, 0xFA000000u, a);
    dl_put(p + 32, 0xE200001Cu, 0x00504240u);  // G_SETOTHERMODE_L render mode
    u32 cur = p + 40;
    const u32 tex = dl_load_tex_id(&cur, (s32)((u32)tex_id & 0xFFFF));
    if (tex != 0) {
        quad_cmds(cur, x0, y0, x1, y1, tex);
        cur += 72;
    }
    *dl = cur;
}

// N64 0x801144EC: the badge drawn over the select screen's preview (two tinted quads, guess from the callers'
// screen). Steps:
//  - A_FLASH counts the frames since A_PORTRAIT became non-zero (+1 per call, held at 16; 0 while it is 0).
//  - The badge vertices restart: A_BADGE_VTX_N = 0, A_BADGE_VTX = 0x80155668 + 128 * A_VTX_PAGE.
//  - Texture 17819 (TLUT 1), centred on (192, 198), 182 scale / 255 by 28 scale / 255 either side, coloured lime (4)
//    for a roster word whose wrestler index is under 65, else pink (3); alpha 144. 4 vertices used.
//  - While A_FLASH is 1-15: texture 17823 (TLUT 9) on the next 4 vertices, coloured green (1) under 65, else red (0),
//    alpha 255 until frame 10, then 51 * (15 - n) (fading out); centred on (145, 196), 38 * min(n, 10) wide either
//    side and (s32)(48.0 - n * 1.5) / 2 tall either side (double precision): a flash that widens and flattens.
void preview_badge_draw(u32 *dl, s32 scale, s32 roster) {
    u32 p = *dl;  // sp+40
    if (mem_s32(A_PORTRAIT) != 0) {
        const s32 n = mem_s32(A_FLASH) + 1;
        mem_w32(A_FLASH, (u32)n);
        if (!(n < 17))
            mem_w32(A_FLASH, 16);
    } else {
        mem_w32(A_FLASH, 0);
    }
    const s32 page = mem_s32(A_VTX_PAGE);
    mem_w32(A_BADGE_VTX_N, 0);
    mem_w32(A_BADGE_VTX, ((u32)page << 7) + A_BADGE_VTX_BUF);

    const s32 color = roster_wrestler_index(roster) < 65 ? 4 : 3;
    const s32 dx = (scale * 182) / 255;
    const s32 dy = (scale * 28) / 255;
    tinted_quad_draw(&p, mem_u32(A_BADGE_VTX) + ((u32)mem_s32(A_BADGE_VTX_N) << 4), 17819, 1, 192 - dx, 198 - dy,
                     192 + dx, 198 + dy, color, 144);
    mem_w32(A_BADGE_VTX_N, (u32)(mem_s32(A_BADGE_VTX_N) + 4));

    const s32 under65 = roster_wrestler_index(roster) < 65 ? 1 : 0;
    const s32 n = mem_s32(A_FLASH);
    if ((u32)(n - 1) < 15) {
        s32 fade = 255;
        if (!(n < 10))
            fade = (15 - n) * 51;
        if (!(fade < 256))
            fade = 255;
        s32 c = mem_s32(A_FLASH);
        if (!(c < 11))
            c = 10;
        const s32 half_w = (c * 76) >> 1;
        const f64 hd = 48.0 - (f64)mem_s32(A_FLASH) * 1.5;  // 0x80154AE0, 0x80154AD8
        const s32 half_h = (s32)hd / 2;  // trunc.w.d, then signed halving
        tinted_quad_draw(&p, mem_u32(A_BADGE_VTX) + ((u32)mem_s32(A_BADGE_VTX_N) << 4), 17823, 9, 145 - half_w,
                         196 - half_h, 145 + half_w, 196 + half_h, under65, fade & 0xFF);
    }
    *dl = p;
}

// N64 0x80114798: the match-layout panel of the select screen. The panel vertices restart (A_PANEL_VTX_N = 0,
// A_PANEL_VTX = 0x80155770 + 2048 * A_VTX_PAGE); a dark purple box (texture 17824) from (10, 15) to (260, 65);
// over it texture 17825 (TLUT 2) in gold (5) with alpha (2 * A_PULSE - 128) & 0xFF, a glow pulsing 106-150. Then by
// game mode (ovlc_801091F0; match_rules.md: 1 Royal Rumble, 3 King of the Ring, 7 Survival, 8 Championship) the
// layout's slots, through ovlc_80114FBC(kind, n, four rect tables) with rects at A_RECT_TABLES (x 310-460, the
// right side of the screen):
//  - modes 0, 2, 4, 5, 6, by the category word: guest referee 0x80 with triple threat 0x04: kind 6, 4 slots (tables
//    0x80149418 / 58 / 98 / D8); with handicap 0x08: kind 7, 4 (0x80149518 / 58 / 98 / D8); else kind 5, 3
//    (0x80149358 / 88 / B8 / E8). Otherwise tag 0x02 or Royal Rumble 0x200: kind 1, 4 (0x801490D8 / 0x80149118 /
//    58 / 98); triple threat 0x04: kind 2, 3 (0x801491D8 / 0x80149208 / 38 / 68); handicap 0x08: kind 3, 3
//    (0x80149298 / C8 / F8 / 0x80149328); else kind 0, 2 (0x80149058 / 78 / 98 / B8): a single match.
//  - mode 1: category 0x20000 or 4 in the ring (0x800A958C): kind 1, 4 as tag; else ovlc_80114CBC.
//  - mode 3: ovlc_80114CBC.
//  - mode 7: kind -1, 1 slot (0x80149618 / 28 / 38 / 48).
//  - mode 8: 0x800A9579 == 1: kind -1, 2 (the single-match tables); else as mode 7.
//  - other modes: no slots.
// The vertex pointer passed is A_PANEL_VTX + 16 * A_PANEL_VTX_N (after the glow's 4). Last, A_PULSE steps: up by 1
// while A_PULSE_UP (turning down once it is no longer under 11), else down by 1 (turning up below -10).
void match_layout_panel_draw(u32 *dl) {
    u32 p = *dl;  // sp+40
    const s32 page = mem_s32(A_VTX_PAGE);
    mem_w32(A_PANEL_VTX_N, 0);
    mem_w32(A_PANEL_VTX, ((u32)page << 11) + A_PANEL_VTX_BUF);
    tex_quad_draw(&p, 17824, 10, 15, 260, 65, 255);
    tinted_quad_draw(&p, mem_u32(A_PANEL_VTX) + ((u32)mem_s32(A_PANEL_VTX_N) << 4), 17825, 2, 10, 15, 260, 65, 5,
                     (s32)(((u32)mem_s32(A_PULSE) * 2 - 128) & 0xFF));
    mem_w32(A_PANEL_VTX_N, (u32)(mem_s32(A_PANEL_VTX_N) + 4));

    auto layout = [&](s32 kind, s32 n, u32 r0, u32 r1, u32 r2, u32 r3) {
        ovlc_80114FBC(&p, mem_u32(A_PANEL_VTX) + ((u32)mem_s32(A_PANEL_VTX_N) << 4), kind, n, r0, r1, r2, r3);
    };
    const u32 mode = (u32)ovlc_801091F0();
    switch (mode) {  // jump table 0x80154AE8, 9 entries
    case 0: case 2: case 4: case 5: case 6: {
        const u32 cat = mem_u32(A_CATEGORY);
        if (cat & 0x80) {
            if (cat & 0x4)
                layout(6, 4, 0x80149418, 0x80149458, 0x80149498, 0x801494D8);
            else if (cat & 0x8)
                layout(7, 4, 0x80149518, 0x80149558, 0x80149598, 0x801495D8);
            else
                layout(5, 3, 0x80149358, 0x80149388, 0x801493B8, 0x801493E8);
        } else if (cat & 0x202) {
            layout(1, 4, 0x801490D8, 0x80149118, 0x80149158, 0x80149198);
        } else if (cat & 0x4) {
            layout(2, 3, 0x801491D8, 0x80149208, 0x80149238, 0x80149268);
        } else if (cat & 0x8) {
            layout(3, 3, 0x80149298, 0x801492C8, 0x801492F8, 0x80149328);
        } else {
            layout(0, 2, A_RECT_TABLES, 0x80149078, 0x80149098, 0x801490B8);
        }
        break;
    }
    case 1:
        if ((mem_u32(A_CATEGORY) & 0x20000) || mem_s16(A_IN_RING) == 4)
            layout(1, 4, 0x801490D8, 0x80149118, 0x80149158, 0x80149198);
        else
            ovlc_80114CBC(&p, mem_u32(A_PANEL_VTX) + ((u32)mem_s32(A_PANEL_VTX_N) << 4));
        break;
    case 3:
        ovlc_80114CBC(&p, mem_u32(A_PANEL_VTX) + ((u32)mem_s32(A_PANEL_VTX_N) << 4));
        break;
    case 8:
        if (mem_s8(A_CHAMP_PATH) == 1) {
            layout(-1, 2, A_RECT_TABLES, 0x80149078, 0x80149098, 0x801490B8);
            break;
        }
        layout(-1, 1, 0x80149618, 0x80149628, 0x80149638, 0x80149648);
        break;
    case 7:
        layout(-1, 1, 0x80149618, 0x80149628, 0x80149638, 0x80149648);
        break;
    default:
        break;
    }

    if (mem_s32(A_PULSE_UP) != 0) {
        const s32 v = mem_s32(A_PULSE) + 1;
        mem_w32(A_PULSE, (u32)v);
        if (!(v < 11))
            mem_w32(A_PULSE_UP, 0);
    } else {
        const s32 v = mem_s32(A_PULSE) - 1;
        mem_w32(A_PULSE, (u32)v);
        if (v < -10)
            mem_w32(A_PULSE_UP, 1);
    }
    *dl = p;
}

}  // namespace nm
