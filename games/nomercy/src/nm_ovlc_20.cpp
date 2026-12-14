// ovl_c 0x8011CE80-0x8011E2B4 (menus): a text bitmap drawn over a screen rectangle (split into vertical strips
// when it is too wide for one TMEM load), the aligned-text wrapper, a translucent shaded box, a 4-bit mask texture
// drawn in a flat colour through an alpha-ramp palette, and the roster-portrait item (kind 0x30). Static decomp from
// the asm, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovlc_20.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"   // attire_appearance_byte60, string_get_a, roster_wrestler_index
#include "nm_ovla_01.h"        // tab16_offsets_apply (0x800DAC40)
#include "nm_ovla_05.h"        // quad_vtx_rgb_set (0x800DE8F8), texels_to_ia_mask (0x800DE954)
#include "nm_ovla_06.h"        // tex_fetch_split (0x800E0680), dl_load_tex_id (0x800E06D8), dl_load_tex_slot (0x800E0804)
#include "nm_ovla_07.h"        // dl_load_text_bitmap (0x800E0E04), dl_load_tile (0x800E1448)

namespace nm {

namespace {

enum : u32 {
    // ovl_a data (present while ovl_a is loaded beside ovl_c).
    A_ALPHA_RAMPS = 0x800F39C0,   // IA16 palettes, 16 entries (32 bytes) each: intensity 0xFF, alpha rising from 0
                                  // (row 0: 00 08 21 3A 4B 64 7E 8E A8 C1 C9 DA EB EB F3), used as a TLUT so a 4-bit
                                  // image becomes an alpha mask
    // ovl_c bss.
    A_VTX = 0x80158328,           // u32: the vertex pool's next free vertex (16 bytes each; ovlc_03's second buffer,
                                  // reset every frame)
    // Stand-ins for menu_item_draw_portrait's stack pairs (the callees take N64 addresses).
    A_STK_XS = 0x807FD800,        // s32[2]: x0, x1 (sp+32)
    A_STK_YS = 0x807FD808,        // s32[2]: y0, y1 (sp+40)
};

// A text slot (nm_main_text_objects.cpp): +4 the 4-bit bitmap, +12 s16 pitch (pixels, a multiple of 16), +14 s16
// rows, +16 s16 ink width (pixels actually drawn), +18 u16 the flags it was made with.
enum : u32 { T_BITMAP = 4, T_PITCH = 12, T_ROWS = 14, T_INK = 16, T_FLAGS = 18 };

// A texture header (nm_ovla_06.cpp): +4 u16 width, +6 u16 height.
enum : u32 { TEX_W = 4, TEX_H = 6 };

// Menu item record (136 bytes; nm_ovlc_01.cpp): the fields read here.
enum : u32 {
    IT_84 = 84,       // s16: index into ovl_a's 16-entry offset table (tab16_offsets_apply)
    IT_ALPHA = 86,    // u8: alpha (0 hidden, 255 opaque)
    IT_87 = 87,       // u8: picks the portrait item's look (see menu_item_draw_portrait)
    IT_KIND = 96,     // u16: kind word; for kind 0x30 its low 2 bits are the attire
    IT_ROSTER = 98,   // u16: second parameter; for kind 0x30 the roster word
    IT_TMPL = 104,    // u32: the item template (12 bytes); its +4 word points at the item's rectangles
};

// Textures (resource ids; meanings from nm_ovlc_13.cpp, which draws the same ones).
enum : s32 {
    TEX_PORTRAIT_FRAME = 17817,   // drawn over the portrait on the IT_87 path (a frame or veil; not seen)
    TEX_BOX = 17820,              // the portrait box / frame
    TEX_BOX_GLOW = 17821,         // its highlight (mask, drawn through tex_mask_load)
    TEX_NO_PORTRAIT = 17842,      // shown when the wrestler's short text is empty (guess: a blank portrait)
    TEX_PORTRAIT_0 = 17843,       // + an attire's appearance byte 60: the wrestler's portrait
};

// G_TRI2 for (a, b, c) and (d, e, f), vertex indices doubled and masked to a byte as the original builds them.
inline void gfx_tri2(u32 g, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    mem_w32(g + 0, ((((u32)a << 1) & 0xFF) << 16) | ((((u32)b << 1) & 0xFF) << 8) | (((u32)c << 1) & 0xFF) |
                       0x07000000);
    mem_w32(g + 4, ((((u32)d << 1) & 0xFF) << 16) | ((((u32)e << 1) & 0xFF) << 8) | (((u32)f << 1) & 0xFF));
}

// Takes one 16-byte vertex from the pool and returns it.
inline u32 vtx_take() {
    const u32 v = mem_u32(A_VTX);
    mem_w32(A_VTX, v + 16);
    return v;
}

// Loads one rectangle of the template's rectangle table into the stack pairs: xs = {r[x0], r[x1]},
// ys = {r[y0], r[y1]} (s16 each), then applies ovl_a's offset table entry item +84 (tab16_offsets_apply).
inline void portrait_rect(u32 rects, u32 item, u32 x0, u32 y0, u32 x1, u32 y1) {
    mem_w32(A_STK_XS + 0, (u32)mem_s16(rects + x0));
    mem_w32(A_STK_YS + 0, (u32)mem_s16(rects + y0));
    mem_w32(A_STK_XS + 4, (u32)mem_s16(rects + x1));
    mem_w32(A_STK_YS + 4, (u32)mem_s16(rects + y1));
    tab16_offsets_apply(mem_s16(item + IT_84), A_STK_XS, A_STK_YS);
}

}  // namespace

// N64 0x8011CE80: draws text slot `text`'s 4-bit bitmap (CI4) over the screen rectangle xs[0..1] x ys[0..1] (s32
// pairs at N64 addresses). `width` texels are spread over the rectangle (at least the ink width: span =
// max(width, ink)), so a narrower ink fills only its share of xs. Text 0: returns 0, list untouched.
//  - Narrow bitmap (pitch < 128, or < 112 when the text has 20 rows or more): the whole bitmap in one load
//    (G_SETTIMG CI 16-bit, G_SETTILE tile 7, load sync, G_LOADBLOCK, pipe sync, G_SETTILE CI4 tile 0,
//    G_SETTILESIZE) and one textured quad ovlc_8011CA60 with texcoords (0, 0) - (span, rows - 1). Returns 4.
//  - Wide bitmap: vertical strips `strip` (128 / 112) texels wide. Their x positions on screen are worked out
//    first: xs[0] + (xs[1] - xs[0]) * k * strip / span for k = 1.. while k * strip < ink; an 8th boundary aborts
//    (returns 0, nothing written). One G_VTX loads 4 + 2 * boundaries vertices from the pool to index `vbase`;
//    each strip is loaded with dl_load_tile (4-bit path, texels s - 1 .. s + strip + 1 so filtering has a
//    neighbour) and drawn as two triangles whose diagonal depends on the text flags' bit 2. The last strip
//    ends at the ink width. Returns the number of vertices used.
// Integer divisions by span trap on 0 in the original (break 7); span is never 0 for a text that drew something.
s32 text_bitmap_draw(u32 *dl, u32 text, u32 xs, u32 ys, s32 vbase, s32 width) {
    u32 cur = *dl;  // sp+72
    if (text == 0)
        return 0;
    const s32 ink = mem_s16(text + T_INK);
    s32 span = width;   // t0
    if (span < ink)
        span = ink;
    s32 nvtx = 4;       // sp+108
    s32 strip = 128;    // sp+116
    if (!(mem_s16(text + T_ROWS) < 20))
        strip = 112;

    if (mem_s16(text + T_PITCH) < strip) {
        // One load of the whole bitmap (as 16-bit texels) and one quad.
        const u32 p = cur;
        mem_w32(p + 0, 0xFD500000);   // G_SETTIMG CI 16-bit, width 1
        mem_w32(p + 8, 0xF5500000);   // G_SETTILE CI 16-bit, tile 7
        mem_w32(p + 12, 0x07000000);
        mem_w32(p + 16, 0xE6000000);  // G_RDPLOADSYNC
        mem_w32(p + 24, 0xF3000000);  // G_LOADBLOCK tile 7 from (0, 0)
        mem_w32(p + 20, 0);
        mem_w32(p + 4, mem_u32(text + T_BITMAP) - 0x80000000u);
        const s32 wpl = mem_s16(text + T_PITCH) / 16;   // 64-bit words per line of 4-bit texels
        s32 dxt_num = 2048;
        if (wpl > 0)
            dxt_num = wpl + 2047;
        const s32 pitch = mem_s16(text + T_PITCH);
        s32 lrs = ((pitch * mem_s16(text + T_ROWS) + 3) >> 2) - 1;   // last 16-bit texel
        if (!(lrs < 2048))
            lrs = 2047;
        const u32 hi = (((u32)lrs & 0xFFF) << 12) | 0x07000000;
        const s32 wpl2 = pitch / 16;
        u32 dxt;
        if (wpl2 <= 0)
            dxt = (u32)dxt_num & 0xFFF;
        else
            dxt = (u32)(dxt_num / wpl2) & 0xFFF;
        mem_w32(p + 28, hi | dxt);   //   tile 7, lrs, dxt
        const u32 q = p + 32;
        mem_w32(q + 0, 0xE7000000);   // G_RDPPIPESYNC
        mem_w32(q + 4, 0);
        mem_w32(q + 16, 0xF2000000);  // G_SETTILESIZE tile 0 from (0, 0)
        mem_w32(q + 12, 0);
        const s32 half = (s32)(s16)mem_u16(text + T_PITCH) >> 1;
        mem_w32(q + 8, ((((u32)((half + 7) >> 3)) & 0x1FF) << 9) | 0xF5400000);   // G_SETTILE CI4 tile 0, line
        mem_w32(q + 20, ((((u32)(mem_s16(text + T_PITCH) - 1) << 2) & 0xFFF) << 12) |
                            (((u32)(mem_s16(text + T_ROWS) - 1) << 2) & 0xFFF));   //   to (pitch - 1, rows - 1)
        cur = q + 24;
        ovlc_8011CA60(&cur, xs, ys, 0, 0, span, mem_s16(text + T_ROWS) - 1);
        *dl = cur;
        return 4;
    }

    // Strip boundaries on screen (sp+40, at most 7).
    s32 col[8] = {0};
    s32 at = strip;   // s1
    s32 n = 0;        // s3
    if (at < ink) {
        do {
            const s32 x0 = mem_s32(xs + 0);
            const s32 d = (mem_s32(xs + 4) - x0) * at / span;
            n++;
            nvtx += 2;
            at += strip;
            col[n - 1] = x0 + d;
            if (!(n < 8))
                return 0;   // too many strips: nothing drawn, *dl untouched
        } while (at < mem_s16(text + T_INK));
    }
    const s32 x_first = mem_s32(xs + 0);
    const s32 x_end = x_first + (mem_s32(xs + 4) - x_first) * mem_s16(text + T_INK) / span;   // sp+100

    // G_VTX: nvtx vertices from the pool into indices vbase...
    {
        const u32 g = cur;
        const u32 pool = mem_u32(A_VTX);
        cur = g + 8;
        mem_w32(g + 0, (((u32)nvtx & 0xFF) << 12) | ((((u32)(vbase + nvtx)) & 0x7F) << 1) | 0x01000000);
        mem_w32(g + 4, virt_to_phys(pool));
    }
    // ...the left edge first (texel column 0).
    {
        const u32 v = vtx_take();
        ovlc_8011BF68(v, mem_s32(xs + 0), mem_s32(ys + 0), 0, 0);
    }
    {
        const u32 v = vtx_take();
        ovlc_8011BF68(v, mem_s32(xs + 0), mem_s32(ys + 4), 0, mem_s16(text + T_ROWS) - 1);
    }

    s32 s = 0;          // s1: texel column of the current strip's left edge
    s32 vb = vbase;     // sp+176: the current strip's first vertex index
    s32 k = 0;          // s3
    for (s32 i = 4; i < nvtx; i += 2) {   // fp
        const s32 uls = s - (s != 0 ? 1 : 0);
        s += strip;
        dl_load_tile(&cur, mem_u32(text + T_BITMAP), 0, mem_s16(text + T_PITCH), mem_s16(text + T_ROWS), uls, 0,
                     s + 1, mem_s16(text + T_ROWS));
        const u32 g = cur;
        cur = g + 8;
        if (mem_u16(text + T_FLAGS) & 2)
            gfx_tri2(g, vb + 2, vb, vb + 1, vb + 2, vb + 1, vb + 3);
        else
            gfx_tri2(g, vb, vb + 2, vb + 3, vb, vb + 3, vb + 1);
        {
            const u32 v = vtx_take();
            ovlc_8011BF68(v, col[k], mem_s32(ys + 0), s, 0);
        }
        {
            const u32 v = vtx_take();
            ovlc_8011BF68(v, col[k], mem_s32(ys + 4), s, mem_s16(text + T_ROWS) - 1);
        }
        vb += 2;
        k++;
    }

    // The last strip, up to the ink width.
    dl_load_tile(&cur, mem_u32(text + T_BITMAP), 0, mem_s16(text + T_PITCH), mem_s16(text + T_ROWS),
                 s - (s != 0 ? 1 : 0), 0, mem_s16(text + T_INK), mem_s16(text + T_ROWS));
    {
        const u32 g = cur;
        cur = g + 8;
        if (mem_u16(text + T_FLAGS) & 2)
            gfx_tri2(g, vb + 2, vb, vb + 1, vb + 2, vb + 1, vb + 3);
        else
            gfx_tri2(g, vb, vb + 2, vb + 3, vb, vb + 3, vb + 1);
    }
    {
        const u32 v = vtx_take();
        ovlc_8011BF68(v, x_end, mem_s32(ys + 0), mem_s16(text + T_INK) - 1, 0);
    }
    {
        const u32 v = vtx_take();
        ovlc_8011BF68(v, x_end, mem_s32(ys + 4), mem_s16(text + T_INK) - 1, mem_s16(text + T_ROWS) - 1);
    }
    *dl = cur;
    return nvtx;
}

// N64 0x8011D5C8: draws text `key` (text flags `tflags`) in the rectangle xs x ys: loads its bitmap and TLUT
// (dl_load_text_bitmap); if it exists, `align` bit 0x8000 centres its ink in xs (ovlc_8011CD58) and bit 0x4000
// right-aligns it (ovlc_8011CDF8) when the ink is narrower than `width` (both rewrite xs and return the width to
// spread); otherwise `width` is used as is. Then text_bitmap_draw with vertex base align & 0xFF. *dl is written
// back whether or not the text existed (dl_load_text_bitmap leaves it untouched when it did not). The original
// returns the new list pointer in v0 (the callers seen ignore it).
u32 text_draw_in_rect(u32 *dl, s32 key, s32 tflags, u32 xs, u32 ys, s32 align, s32 width) {
    u32 local = *dl;  // sp+24
    const u32 text = dl_load_text_bitmap(&local, key, tflags);
    if (text != 0) {
        s32 w;
        if (align & 0x8000)
            w = ovlc_8011CD58(text, xs, width);
        else if (align & 0x4000)
            w = ovlc_8011CDF8(text, xs, width);
        else
            w = width;
        text_bitmap_draw(&local, text, xs, ys, align & 0xFF, w);
    }
    *dl = local;
    return local;
}

// N64 0x8011D694: a translucent shaded box over xs x ys (s32 pairs) behind a menu item: pipe sync; primitive
// colour black with alpha item alpha * 96 / 256 (3/8 of the item's); combine (ENV - SHADE) * PRIM + SHADE, alpha
// PRIM (0xFC51FEA3 0x44FE773B), so with prim RGB 0 the box shows its vertex shading; 4 pool vertices at index
// vbase from ovlc_8011C128 (corners (x0, y0) and (x1, y1) white, the other two black: a diagonal gradient), drawn
// as triangles (vb, vb+1, vb+3) and (vb, vb+3, vb+2); pipe sync; the textured combine (ENV - TEXEL0) * PRIM +
// TEXEL0, alpha TEXEL0 * PRIM (0xFC5196A3 0x112CFE7F) back. restore_prim nonzero: primitive colour black with the
// item's full alpha again.
void rect_draw_shade(u32 *dl, u32 item, u32 xs, u32 ys, s32 vbase, s32 restore_prim) {
    u32 p = *dl;
    mem_w32(p + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    p += 8;
    {
        s32 a = (s32)mem_u8(item + IT_ALPHA) * 96;
        if (a < 0)
            a += 255;
        ovlc_8011BD60(p, 0, (s32)((u32)a >> 8));
    }
    p += 8;
    mem_w32(p + 4, 0x44FE773B);   // G_SETCOMBINE (ENV - SHADE) * PRIM + SHADE / PRIM
    mem_w32(p + 0, 0xFC51FEA3);
    p += 8;
    const u32 gv = p;
    mem_w32(gv + 0, ((((u32)(vbase + 4)) & 0x7F) << 1) | 0x01004000);   // G_VTX 4 vertices to index vbase
    mem_w32(gv + 4, virt_to_phys(mem_u32(A_VTX)));
    {
        const u32 v = mem_u32(A_VTX);
        mem_w32(A_VTX, v + 16);   // (the other 48 bytes are taken below)
        ovlc_8011C128(v, mem_s32(xs + 0), mem_s32(ys + 0), mem_s32(xs + 4), mem_s32(ys + 4), 0, 255);
    }
    p += 8;
    gfx_tri2(p, vbase, vbase + 1, vbase + 3, vbase, vbase + 3, vbase + 2);
    p += 8;
    mem_w32(p + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 0, 0xFC5196A3);   // G_SETCOMBINE (ENV - TEXEL0) * PRIM + TEXEL0 / TEXEL0 * PRIM
    mem_w32(p + 4, 0x112CFE7F);
    mem_w32(A_VTX, mem_u32(A_VTX) + 48);
    p += 8;
    if (restore_prim != 0) {
        ovlc_8011BD60(p, 0, mem_u8(item + IT_ALPHA));
        p += 8;
    }
    *dl = p;
}

// N64 0x8011D894: loads texture `id` (u16) as a flat-coloured alpha mask. Not found: returns 0, list unchanged.
// Otherwise appends: the textured combine (ENV - TEXEL0) * PRIM + TEXEL0 / TEXEL0 * PRIM; perspective correction on
// (E3000C00 00080000); render mode 0x00504240 (G_RM_XLU_SURF / XLU_SURF2, a guess from the value); environment
// colour black, alpha 255; primitive colour by `color` with alpha `alpha` (u8): 2 F9F9F9, 3 00DF9F, 4 6E00DF,
// 6 D60006, anything else FF00FF. With env black the combine gives 255 - prim, so the colours seen are 2 060606,
// 3 FF2060, 4 91FF20, 6 29FFF9, other 00FF00: the same as ovl_a's colour table 0x800F3B20 entries, which
// quad_vtx_rgb_set also writes into the 4 vertices at `vtx` (color < 0: entry 4) though this combine ignores
// shade. TLUT mode IA16, and the TLUT is ramp row `ramp` (s8, 32 bytes each) of A_ALPHA_RAMPS, so each 4-bit
// texel picks an alpha. Then the image: G_SETTIMG IA 16-bit, G_SETTILE tile 7, load sync, G_LOADBLOCK (as 16-bit
// texels: (w * h + 3) / 4 - 1, cap 2047; dxt from w / 16 words per line), pipe sync, G_SETTILE 4-bit tile 0
// (line ((w >> 1) + 7) >> 3, clamp s / t), G_SETTILESIZE (w - 1, h - 1), *out_w = w, *out_h = h, pipe sync.
// Returns 1. Before any of that it calls texels_to_ia_mask(palette, 0, 0.3333f), which with write 0 changes
// nothing and whose result is dropped. Neither address in the G_SETTIMG words goes through virt_to_phys.
s32 tex_mask_load(u32 *dl, u32 vtx, s32 id, u32 *out_w, u32 *out_h, s32 ramp, s32 alpha, s32 color) {
    u32 p = *dl;
    u32 img = 0, tlut = 0;   // sp+48, sp+52
    const u32 tex = tex_fetch_split((s32)((u32)id & 0xFFFF), &img, &tlut);
    if (tex == 0) {
        *dl = p;
        return 0;
    }
    mem_w32(p + 0, 0xFC5196A3);    // G_SETCOMBINE (ENV - TEXEL0) * PRIM + TEXEL0 / TEXEL0 * PRIM
    mem_w32(p + 4, 0x112CFE7F);
    mem_w32(p + 12, 0x00080000);   // G_SETOTHERMODE_H texture perspective on
    mem_w32(p + 8, 0xE3000C00);
    mem_w32(p + 16, 0xE200001C);   // G_SETOTHERMODE_L render mode
    mem_w32(p + 20, 0x00504240);
    mem_w32(p + 24, 0xFB000000);   // G_SETENVCOLOR 0, 0, 0, 255
    mem_w32(p + 28, 255);
    p += 32;
    texels_to_ia_mask(tlut, 0, 0.3333f);   // 0x3EAAA64C; no effect with write 0
    quad_vtx_rgb_set(vtx, color >= 0 ? color : 4);
    u32 prim;
    switch (color) {
    case 3: prim = 0x00DF9F00; break;
    case 4: prim = 0x6E00DF00; break;
    case 2: prim = 0xF9F9F900; break;
    case 6: prim = 0xD6000600; break;
    default: prim = 0xFF00FF00; break;
    }
    mem_w32(p + 0, 0xFA000000);    // G_SETPRIMCOLOR
    mem_w32(p + 4, (u32)(u8)alpha | prim);
    p += 8;
    mem_w32(p + 0, 0xE3001001);    // G_SETOTHERMODE_H TLUT mode IA16
    mem_w32(p + 4, 0xC000);
    mem_w32(p + 8, 0xFD100000);    // G_SETTIMG RGBA 16-bit: the ramp row
    mem_w32(p + 12, (u32)((s32)(s8)(u8)ramp * 32) + A_ALPHA_RAMPS);
    mem_w32(p + 16, 0xE8000000);   // G_RDPTILESYNC
    mem_w32(p + 20, 0);
    mem_w32(p + 24, 0xF5000100);   // G_SETTILE tile 7 at TMEM 0x100 (the palette half)
    mem_w32(p + 28, 0x07000000);
    mem_w32(p + 32, 0xE6000000);   // G_RDPLOADSYNC
    mem_w32(p + 36, 0);
    mem_w32(p + 40, 0xF0000000);   // G_LOADTLUT tile 7, 16 entries
    mem_w32(p + 44, 0x0703C000);
    mem_w32(p + 48, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(p + 52, 0);
    mem_w32(p + 56, 0xFD700000);   // G_SETTIMG IA 16-bit: the image
    mem_w32(p + 60, img);
    mem_w32(p + 64, 0xF5700000);   // G_SETTILE IA 16-bit tile 7, clamp s / t
    mem_w32(p + 68, 0x07080200);
    mem_w32(p + 72, 0xE6000000);   // G_RDPLOADSYNC
    mem_w32(p + 76, 0);
    const u32 gl = p + 80;
    p += 88;
    mem_w32(gl + 0, 0xF3000000);   // G_LOADBLOCK tile 7 from (0, 0)
    {
        const u32 w = mem_u16(tex + TEX_W);
        const u32 wpl = w >> 4;
        s32 dxt_num = 2048;
        if (wpl != 0)
            dxt_num = (s32)wpl + 2047;
        s32 lrs = (((s32)w * (s32)mem_u16(tex + TEX_H) + 3) >> 2) - 1;
        if (!(lrs < 2048))
            lrs = 2047;
        const u32 hi = (((u32)lrs & 0xFFF) << 12) | 0x07000000;
        u32 dxt;
        if (wpl != 0)
            dxt = (u32)(dxt_num / (s32)wpl) & 0xFFF;
        else
            dxt = (u32)dxt_num & 0xFFF;
        mem_w32(gl + 4, hi | dxt);
    }
    const u32 gs = p;
    const u32 gt = p + 8;
    p += 16;
    mem_w32(gs + 4, 0);
    mem_w32(gs + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(gt + 4, 0x00080200);   // G_SETTILE 4-bit tile 0, clamp s / t
    mem_w32(gt + 0, (((((u32)mem_u16(tex + TEX_W) >> 1) + 7) >> 3 & 0x1FF) << 9) | 0xF5600000);
    mem_w32(p + 0, 0xF2000000);    // G_SETTILESIZE tile 0 from (0, 0) to (w - 1, h - 1)
    mem_w32(p + 4, ((((u32)(mem_u16(tex + TEX_W) - 1) << 2) & 0xFFF) << 12) |
                       (((u32)(mem_u16(tex + TEX_H) - 1) << 2) & 0xFFF));
    p += 8;
    const u32 ge = p;
    *out_w = mem_u16(tex + TEX_W);
    p += 8;
    *out_h = mem_u16(tex + TEX_H);
    mem_w32(ge + 0, 0xE7000000);   // G_RDPPIPESYNC
    mem_w32(ge + 4, 0);
    *dl = p;
    return 1;
}

// N64 0x8011DCC4 (+ fragment 0x8011E028): menu item kind 0x30, a roster portrait: the wrestler of roster word
// item +98, attire item +96 & 3. Its picture is texture 17843 + (s8) appearance byte 60 of that attire, or 17842
// when the wrestler's short text (string_get_a) is empty, fetched through texture slot slot_base + (slot_param -
// 26) * 9 (dl_load_tex_slot; slot_param is the caller's a3, so 26 is the first). The item template's +4 word
// points at a table of s16 rectangles {x0, y0, -, -, x1, y1, -, -} (16 bytes each); every rectangle gets ovl_a's
// offset-table entry item +84 applied (tab16_offsets_apply). Starts with the textured combine (0xFC5196A3).
//  - item +87 set: the portrait in rect 0 with primitive colour 0x404040 / item alpha (the combine pulls it a
//    quarter of the way to the environment colour), vertices 4-7; then texture 17817 over rect 1 with primitive
//    black / item alpha, vertices 8-11.
//  - item +87 clear: primitive black / item alpha; the portrait in rect 2 (vertices 4-7); then in rect 3 the box
//    highlight 17821 as a mask (tex_mask_load: ramp row 0, alpha 160, colour 4 (green 91FF20) for wrestler
//    index < 65, else 3 (pink FF2060), its colours set on the pool vertices about to be used), vertices 8-11,
//    followed by TLUT mode back to RGBA16 (E3001001 00008000); then primitive black / item alpha and the box
//    17820 over the same rect 3 (offsets applied again), vertices 8-11.
// Each quad: G_VTX of 4 pool vertices (texcoords (0, 0) - (w, h) of its texture, ovlc_8011C004, colours left as
// the pool holds them except the mask's) and G_TRI2. A texture that is not resident skips its quad; a missing
// 17817 or 17820 ends the item there.
void menu_item_draw_portrait(u32 *dl, u32 item, s32 slot_base, s32 slot_param) {
    const u32 rects = mem_u32(mem_u32(item + IT_TMPL) + 4);   // s2
    u32 g = *dl;
    mem_w32(g + 0, 0xFC5196A3);   // G_SETCOMBINE (ENV - TEXEL0) * PRIM + TEXEL0 / TEXEL0 * PRIM
    mem_w32(g + 4, 0x112CFE7F);
    u32 cur = g + 8;   // sp+48
    const s32 roster = mem_u16(item + IT_ROSTER);           // s4
    const s32 attire = mem_u16(item + IT_KIND) & 3;          // s3
    const s32 portrait = (s32)(s8)attire_appearance_byte60(roster, attire) + TEX_PORTRAIT_0;   // s6
    const s32 slot = slot_base + (slot_param - 26) * 9;      // s1

    if (mem_u8(item + IT_87) != 0) {
        portrait_rect(rects, item, 0, 2, 8, 10);
        const s32 id = func_8003D7C0(string_get_a(roster, attire)) != 0 ? (s32)((u32)portrait & 0xFFFF)
                                                                         : TEX_NO_PORTRAIT;
        const u32 tex = dl_load_tex_slot(&cur, id, slot);
        if (tex != 0) {
            const u32 gv = cur;
            cur = gv + 8;
            mem_w32(gv + 0, 0x01004010);   // G_VTX 4 vertices to index 4
            mem_w32(gv + 4, virt_to_phys(mem_u32(A_VTX)));
            const u32 gp = cur;
            cur = gp + 8;
            mem_w32(gp + 0, 0xFA000000);   // G_SETPRIMCOLOR 0x40, 0x40, 0x40, item alpha
            mem_w32(gp + 4, (u32)mem_u8(item + IT_ALPHA) | 0x40404000);
            const u32 v = vtx_take();
            ovlc_8011C004(v, A_STK_XS, A_STK_YS, 0, 0, mem_u16(tex + TEX_W), mem_u16(tex + TEX_H));
            mem_w32(A_VTX, mem_u32(A_VTX) + 48);
            const u32 gt = cur;
            cur = gt + 8;
            mem_w32(gt + 0, 0x07080A0E);   // G_TRI2 (4, 5, 7), (4, 7, 6)
            mem_w32(gt + 4, 0x00080E0C);
        }
        portrait_rect(rects, item, 16, 18, 24, 26);
        const u32 tex2 = dl_load_tex_id(&cur, TEX_PORTRAIT_FRAME);
        if (tex2 == 0) {
            *dl = cur;
            return;
        }
        const u32 gp = cur;
        cur = gp + 16;
        mem_w32(gp + 0, 0xFA000000);   // G_SETPRIMCOLOR 0, 0, 0, item alpha
        mem_w32(gp + 8, 0x01004018);   // G_VTX 4 vertices to index 8
        mem_w32(gp + 4, mem_u8(item + IT_ALPHA));
        mem_w32(gp + 12, virt_to_phys(mem_u32(A_VTX)));
        const u32 v = vtx_take();
        ovlc_8011C004(v, A_STK_XS, A_STK_YS, 0, 0, mem_u16(tex2 + TEX_W), mem_u16(tex2 + TEX_H));
        mem_w32(A_VTX, mem_u32(A_VTX) + 48);
        const u32 gt = cur;
        cur = gt + 8;
        mem_w32(gt + 0, 0x07101216);   // G_TRI2 (8, 9, 11), (8, 11, 10)
        mem_w32(gt + 4, 0x00101614);
        *dl = cur;
        return;
    }

    {
        const u32 gp = cur;
        cur = gp + 8;
        ovlc_8011BD60(gp, 0, mem_u8(item + IT_ALPHA));   // primitive black, item alpha
    }
    portrait_rect(rects, item, 32, 34, 40, 42);
    {
        const s32 id = func_8003D7C0(string_get_a(roster, attire)) != 0 ? (s32)((u32)portrait & 0xFFFF)
                                                                         : TEX_NO_PORTRAIT;
        const u32 tex = dl_load_tex_slot(&cur, id, slot);
        if (tex != 0) {
            const u32 gv = cur;
            cur = gv + 8;
            mem_w32(gv + 0, 0x01004010);   // G_VTX 4 vertices to index 4
            mem_w32(gv + 4, virt_to_phys(mem_u32(A_VTX)));
            const u32 v = vtx_take();
            ovlc_8011C004(v, A_STK_XS, A_STK_YS, 0, 0, mem_u16(tex + TEX_W), mem_u16(tex + TEX_H));
            // (0x8011E028 starts here, inside this block.)
            mem_w32(A_VTX, mem_u32(A_VTX) + 48);
            const u32 gt = cur;
            cur = gt + 8;
            mem_w32(gt + 0, 0x07080A0E);   // G_TRI2 (4, 5, 7), (4, 7, 6)
            mem_w32(gt + 4, 0x00080E0C);
        }
    }
    portrait_rect(rects, item, 48, 50, 56, 58);
    {
        const s32 color = roster_wrestler_index(mem_u16(item + IT_ROSTER)) < 65 ? 4 : 3;
        u32 w = 0, h = 0;   // sp+52, sp+56
        if (tex_mask_load(&cur, mem_u32(A_VTX), TEX_BOX_GLOW, &w, &h, 0, 160, color) != 0) {
            const u32 gv = cur;
            cur = gv + 8;
            mem_w32(gv + 0, 0x01004018);   // G_VTX 4 vertices to index 8
            mem_w32(gv + 4, virt_to_phys(mem_u32(A_VTX)));
            const u32 v = vtx_take();
            ovlc_8011C004(v, A_STK_XS, A_STK_YS, 0, 0, (s32)w, (s32)h);
            mem_w32(A_VTX, mem_u32(A_VTX) + 48);
            const u32 gt = cur;
            cur = gt + 16;
            mem_w32(gt + 0, 0x07101216);   // G_TRI2 (8, 9, 11), (8, 11, 10)
            mem_w32(gt + 4, 0x00101614);
            mem_w32(gt + 8, 0xE3001001);   // G_SETOTHERMODE_H TLUT mode RGBA16
            mem_w32(gt + 12, 0x8000);
        }
    }
    {
        const u32 gp = cur;
        cur = gp + 8;
        mem_w32(gp + 0, 0xFA000000);   // G_SETPRIMCOLOR 0, 0, 0, item alpha
        mem_w32(gp + 4, mem_u8(item + IT_ALPHA));
    }
    portrait_rect(rects, item, 48, 50, 56, 58);
    const u32 tex = dl_load_tex_id(&cur, TEX_BOX);
    if (tex != 0) {
        const u32 gv = cur;
        cur = gv + 8;
        mem_w32(gv + 0, 0x01004018);   // G_VTX 4 vertices to index 8
        mem_w32(gv + 4, virt_to_phys(mem_u32(A_VTX)));
        const u32 v = vtx_take();
        ovlc_8011C004(v, A_STK_XS, A_STK_YS, 0, 0, mem_u16(tex + TEX_W), mem_u16(tex + TEX_H));
        mem_w32(A_VTX, mem_u32(A_VTX) + 48);
        const u32 gt = cur;
        cur = gt + 8;
        mem_w32(gt + 0, 0x07101216);   // G_TRI2 (8, 9, 11), (8, 11, 10)
        mem_w32(gt + 4, 0x00101614);
    }
    *dl = cur;
}

}  // namespace nm
