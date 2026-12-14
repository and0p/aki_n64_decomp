// ovl_a 2D drawing helpers (0x800DBE48-0x800DD298), shared by the menus and modes: a tiled image drawn with a
// horizontal sine wave, CI sprite files, texts (numbers or strings, rendered by the main segment's text objects)
// drawn plain / stretched, scaled, fitted to a box, partly revealed or with an appear effect picked by flags, and
// the init of two ovl_a caches. Static decomp from the asm, not yet run against a recording; nothing calls these yet.
//
// Common flag bits (the `flags` argument): 0x800 centre on x, 0x100 right-align (x is the right edge), 0x400 centre
// on y, 0x200 bottom-align; 0x20 draw at the bitmap's own size; 0x10 double size (text_draw_scaled /
// text_bitmap_draw_part) or the 0x8000 text flag (text_draw_stretch). Text flag 0x8000 widens the text 1.5x
// (480 / 320). The display-list pointer *dl is an N64 address; commands are written with mem_w32.
#include "nm_ovla_03.h"
#include "nm_main_boot.h"
#include "nm_main_text_objects.h"
#include "nm_math.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a data / bss.
    A_ANGLE_K0 = 0x80103270,      // f64 3.4088433159722225e-05 (2*pi / 184320: index * 360 * K = index * 2*pi / 512)
    A_ANGLE_K1 = 0x80103278,      // f64, the same value
    A_CACHE12 = 0x8010581C,       // u32: heap block of 96 x 12-byte entries (+0 key, 0 = free; see 0x800DD328)
    A_CACHE20 = 0x80106490,       // u32: heap block of 64 x 20-byte entries (+8 / +16 keys; see 0x800DD490)
    A_G_80106260 = 0x80106260,    // u32 (also read by 0x800EA774)
    A_G_80106154 = 0x80106154,    // u32
    A_G_80106514 = 0x80106514,    // u32
    A_G_80106614 = 0x80106614,    // u32

    // Display lists in ovl_a's data, called with G_DL (segment 0 physical addresses).
    DL_SPRITE_SETUP = 0x000F3780, // 0x800F3780: render mode for the image drawers
    DL_WAVE_SETUP = 0x000F3748,   // 0x800F3748: render mode for image_draw_wave (also before text_dl_tlut)
    DL_TEXT_END = 0x000F37B0,     // 0x800F37B0: restores the mode after a scaled text
};

// Sprite file (ovla_800E0680's data): +4 u16 width, +6 u16 height, +8 u8 bits per pixel (4 / 8), +10 u16 palette
// entries, +16 the RGBA16 palette, then the pixels.
enum : u32 { SPR_W = 4, SPR_H = 6, SPR_BPP = 8 };

// Text slot (main segment, nm_main_text_objects.cpp): +4 the 4-bit bitmap, +12 s16 pitch (pixels, a multiple of
// 16), +14 s16 rows, +16 s16 ink width.
enum : u32 { T_BITMAP = 4, T_PITCH = 12, T_ROWS = 14, T_INK = 16 };

// The appear effect of text_draw_fx (flags & 0x3000).
enum : u32 { FX_MASK = 0x3000, FX_ZOOM_A = 0x1000, FX_ZOOM_B = 0x2000, FX_PART = 0x3000 };

// Emits one 8-byte command at *dl.
inline void dl_cmd(u32 *dl, u32 w0, u32 w1) {
    u32 p = *dl;
    *dl = p + 8;
    mem_w32(p, w0);
    mem_w32(p + 4, w1);
}

// The wave angle: (index & 0x3FF) * 360 times the double K, rounded to single for sinf.
inline f32 wave_sin(f32 a, u32 k_addr) {
    s32 idx = ((s32)a & 0x3FF) * 360;
    return sinf_n64((f32)((f64)idx * mem_f64(k_addr)));
}

}  // namespace

// N64 0x800DBE48: draws an image (img, img_w pixels per line, fmt 1 / 2 for ovla_800E1448) of tex_w x tex_h texels
// at (x, y) stretched to draw_w x draw_h, as strips of 4 texel rows by 240 texel columns, each strip moved
// sideways by a sine wave. G_DL 0x800F3748 first. Per row strip r (0, 4, 8, ...): its screen top y_top = y + r * sy
// and bottom y_bot = y + (r + 4) * sy (clamped to y + draw_h); the wave offset at an edge e is
// (amp_top + (amp_bottom - amp_top) * (e - y) / draw_h) * sin(((phase + e - y) * freq & 0x3FF) * 2pi / 512), so the
// amplitude runs from amp_top at the image top to amp_bottom at its bottom. Per column strip c (0, 240, ...): left
// x_l = x + c * sx, right x_r = x + (c + 240) * sx (clamped to x + draw_w); strips wholly left of / above 0 or
// right of 480 / below 240 are skipped. Each drawn strip is G_RDPPIPESYNC, a tile load of texels
// [c - 1, c + 240] x [r - 1, r + 4] (clamped to the image; one texel of border) and a quad from
// (x_l + top offset, y_top) to (x_r + bottom offset, y_bot) over texels [c, c + 239] x [r, r + 3]. Note the quad is
// axis-aligned: its left edge takes the top edge's offset and its right edge the bottom edge's.
void image_draw_wave(u32 *dl, u32 img, s32 fmt, s32 phase, s32 x, s32 y, s32 tex_w, s32 tex_h, s32 draw_w,
                     s32 draw_h, s32 img_w, s32 amp_top, s32 amp_bottom, s32 freq) {
    u32 p = *dl;
    f32 sy = (f32)((f64)draw_h / (f64)tex_h);
    f32 sx = (f32)((f64)draw_w / (f64)tex_w);
    dl_cmd(&p, 0xDE000000, DL_WAVE_SETUP);  // G_DL
    if (tex_h <= 0) {
        *dl = p;
        return;
    }
    s32 last_row = tex_h - 1;
    s32 last_col = tex_w - 1;
    for (s32 row = 0; row < tex_h; row += 4) {
        s32 ult = row - 1;
        if (ult < 0)
            ult = 0;
        s32 lrt = row + 4;
        if (last_row < lrt)
            lrt = last_row;
        s32 t1 = row + 4 - 1;
        if (last_row < t1)
            t1 = last_row;
        f32 y0f = (f32)y;
        f32 y_bot = y0f + (f32)(row + 4) * sy;
        f32 y_top = y0f + (f32)row * sy;
        f32 y_lim = (f32)(y + draw_h);
        if (!(y_bot <= y_lim))
            y_bot = y_lim;
        f32 phf = (f32)phase;
        f32 freqf = (f32)freq;
        f32 sin_top = wave_sin(((phf + y_top) - y0f) * freqf, A_ANGLE_K0);
        f32 damp = (f32)(amp_bottom - amp_top);
        f32 hf = (f32)draw_h;
        f32 t_top = (damp * (y_top - y0f)) / hf;
        f32 a_bot = ((phf + y_bot) - y0f) * freqf;
        f32 amp0 = (f32)amp_top;
        s32 off_top = (s32)((amp0 + t_top) * sin_top);
        f32 sin_bot = wave_sin(a_bot, A_ANGLE_K1);
        s32 off_bot = (s32)((amp0 + (damp * (y_bot - y0f)) / hf) * sin_bot);
        if (tex_w > 0) {
            s32 y_top_i = (s32)y_top;
            for (s32 col = 0; col < tex_w; col += 240) {
                s32 uls = col - 1;
                if (uls < 0)
                    uls = 0;
                s32 lrs = col + 240;
                if (last_col < lrs)
                    lrs = last_col;
                s32 s1 = col + 240 - 1;
                if (last_col < s1)
                    s1 = last_col;
                f32 x0f = (f32)x;
                f32 x_r = x0f + (f32)(col + 240) * sx;
                f32 x_l = x0f + (f32)col * sx;
                f32 x_lim = (f32)(x + draw_w);
                if (!(x_r <= x_lim))
                    x_r = x_lim;
                if (x_l < 0.0f && x_r < 0.0f)
                    continue;
                if (y_top < 0.0f && y_bot < 0.0f)
                    continue;
                if (480.0f <= x_l && 480.0f <= x_r)
                    continue;
                if (240.0f <= y_top && 240.0f <= y_bot)
                    continue;
                dl_cmd(&p, 0xE7000000, 0);  // G_RDPPIPESYNC
                ovla_800E1448(&p, img, fmt, img_w, tex_h, uls, ult, lrs, lrt);
                ovla_800DB0D0(&p, 0, (s32)(x_l + (f32)off_top), y_top_i, (s32)(x_r + (f32)off_bot), (s32)y_bot,
                              col, row, s1, t1);
            }
        }
    }
    *dl = p;
}

// N64 0x800DC3C0: draws the CI sprite file `file` (4- or 8-bit, own palette) at (x, y). Nothing when the file is
// not loaded or scale == 0 (s16). Size: flags & 0x20 the file's own width for x alignment and drawing (drawn at
// the file's w x h), but y alignment still uses the scaled height h * scale / 256 (0x800DC488); otherwise width =
// (w * scale / 256) * 480 / 320 and height = h * scale / 256 (scale 256 = 1:1, width stretched 1.5x). Alignment
// 0x800 / 0x100 on x, 0x400 / 0x200 on y (see the file header). Emits G_DL 0x800F3780, then for 4 / 8 bpp the
// palette load (G_SETTIMG of the palette, tile 7 at TMEM 0x100, G_LOADTLUT of 16 / 256 colours), then
// G_SETOTHERMODE_H bit 19 (texture perspective; F3DEX2 encoding) off with flags & 0x20 and ovla_800DACD8 at the
// file's size, else on and ovla_800DB9E8 scaled. `unused` (the caller's sp+20) is not read.
void sprite_file_draw(u32 *dl, s32 file, s32 x, s32 y, s32 scale_in, s32 unused, u32 flags) {
    (void)unused;
    u32 pixels = 0, palette = 0;
    u32 p = *dl;
    u32 spr = ovla_800E0680(file, &pixels, &palette);
    if (spr == 0)
        return;
    s32 scale = (s16)scale_in;
    if (scale == 0)
        return;
    s32 w;
    if (flags & 0x20) {
        w = mem_u16(spr + SPR_W);
    } else {
        s32 sw = (s32)mem_u16(spr + SPR_W) * scale / 256;
        w = sw * 480 / 320;
    }
    s32 h = (s32)mem_u16(spr + SPR_H) * scale / 256;
    if (flags & 0x800)
        x -= w / 2;
    else if (flags & 0x100)
        x -= w;
    if (flags & 0x400)
        y -= h / 2;
    else if (flags & 0x200)
        y -= h;
    u32 c = p;
    p = c + 8;
    mem_w32(c + 0, 0xDE000000);     // G_DL
    mem_w32(c + 4, DL_SPRITE_SETUP);
    u8 bpp = mem_u8(spr + SPR_BPP);
    if (bpp == 4 || bpp == 8) {
        u32 tlut = bpp == 4 ? 0x0703C000 : 0x073FC000;  // 16 / 256 colours
        mem_w32(c + 8, 0xFD100000);                     // G_SETTIMG RGBA 16-bit
        mem_w32(c + 12, palette - 0x80000000);          //   the palette (physical)
        mem_w32(c + 16, 0xE8000000);                    // G_RDPTILESYNC
        mem_w32(c + 20, 0);
        mem_w32(c + 24, 0xF5000100);                    // G_SETTILE tile 7, TMEM 0x100
        mem_w32(c + 28, 0x07000000);
        mem_w32(c + 32, 0xE6000000);                    // G_RDPLOADSYNC
        mem_w32(c + 36, 0);
        mem_w32(c + 40, 0xF0000000);                    // G_LOADTLUT tile 7
        mem_w32(c + 44, tlut);
        mem_w32(c + 48, 0xE7000000);                    // G_RDPPIPESYNC
        mem_w32(c + 52, 0);
        p = c + 56;
    }
    s32 is8 = mem_u8(spr + SPR_BPP) == 8;
    if (flags & 0x20) {
        dl_cmd(&p, 0xE3000C00, 0);           // G_SETOTHERMODE_H bit 19 = 0 (G_TP_NONE)
        ovla_800DACD8(&p, pixels, is8, (s16)x, (s16)y, mem_u16(spr + SPR_W), mem_u16(spr + SPR_H),
                      mem_u16(spr + SPR_W), mem_u16(spr + SPR_H));
    } else {
        dl_cmd(&p, 0xE3000C00, 0x00080000);  // G_SETOTHERMODE_H bit 19 = 1 (G_TP_PERSP)
        ovla_800DB9E8(&p, pixels, is8, (s16)x, (s16)y, mem_u16(spr + SPR_W), mem_u16(spr + SPR_H), w, h,
                      mem_u16(spr + SPR_W));
    }
    *dl = p;
}

// N64 0x800DC6F0: draws a text at its own width, stretched vertically: height = rows * (512 - stretch) / 255
// (stretch 255 = about 1:1, 0 = twice as tall). key >= 0 is a number (drawn via key | 0xC0000000), else a string
// address; tflags go to text_create, with 0x8000 added for flags & 0x10. Alignment: 0x800 centre x on the ink
// width, 0x400 centre y on the rows, then (also, not instead) 0x100 x -= ink and 0x200 y -= rows (unsigned there).
// Emits text_dl_tlut, G_SETOTHERMODE_H texture perspective off and ovla_800DACD8 (pitch x stretched height).
void text_draw_stretch(u32 *dl, s32 key, s32 x, s32 y, s32 stretch, u32 tflags, u32 flags) {
    u32 p = *dl;
    u32 tf = tflags;
    if (flags & 0x10)
        tf = tflags | 0x8000;
    if (key >= 0)
        key = (s32)((u32)key | 0xC0000000);
    u32 t = ovla_800DF3BC(key, tf & 0xFFFF);
    if (t == 0)
        return;
    text_dl_tlut(&p);
    s32 dx = x, dy = y;
    if (flags & 0x800)
        dx = x - mem_s16(t + T_INK) / 2;
    if (flags & 0x400)
        dy = y - mem_s16(t + T_ROWS) / 2;
    if (flags & 0x100)
        dx -= mem_u16(t + T_INK);
    if (flags & 0x200)
        dy -= mem_u16(t + T_ROWS);
    dl_cmd(&p, 0xE3000C00, 0);  // G_SETOTHERMODE_H bit 19 = 0 (G_TP_NONE)
    s32 h = (s32)mem_s16(t + T_ROWS) * (512 - stretch) / 255;
    ovla_800DACD8(&p, mem_u32(t + T_BITMAP), 0, (s16)dx, (s16)dy, mem_s16(t + T_PITCH), mem_s16(t + T_ROWS),
                  mem_s16(t + T_PITCH), h);
    *dl = p;
}

// N64 0x800DC8B8: draws a text centred on (cx, cy), scaled by scale / 255. key is passed as is (a string address,
// or a file id >= 0). Width = ink (x 480 / 320 with text flag 0x8000), doubled with flags & 0x10 (height too);
// a width of 406 or more is capped to 405 with the height scaled to keep the aspect. flags & 0x20 draws at that
// size, else both are * scale / 255. Emits G_DL 0x800F3780, G_DL 0x800F3748, text_dl_tlut, ovla_800DB9E8, then
// G_DL 0x800F37B0.
void text_draw_scaled(u32 *dl, s32 key, s32 cx, s32 cy, s32 scale, u32 tflags, u32 flags) {
    u32 p = *dl;
    u32 t = ovla_800DF3BC(key, tflags);
    if (t == 0)
        return;
    u32 c = p;
    p = c + 16;
    mem_w32(c + 4, DL_SPRITE_SETUP);
    mem_w32(c + 0, 0xDE000000);  // G_DL
    mem_w32(c + 8, 0xDE000000);  // G_DL
    mem_w32(c + 12, DL_WAVE_SETUP);
    text_dl_tlut(&p);
    s32 w;
    if (tflags & 0x8000)
        w = (s32)mem_s16(t + T_INK) * 480 / 320;
    else
        w = mem_s16(t + T_INK);
    s32 h;
    if (flags & 0x10) {
        w <<= 1;
        h = (s32)mem_s16(t + T_ROWS) << 1;
    } else {
        h = mem_s16(t + T_ROWS);
    }
    if (w >= 406) {
        h = h * 405 / w;
        w = 405;
    }
    s32 dw, dh;
    if (flags & 0x20) {
        dh = h;
        dw = w;
    } else {
        dw = w * scale / 255;
        dh = h * scale / 255;
    }
    ovla_800DB9E8(&p, mem_u32(t + T_BITMAP), 0, cx - dw / 2, cy - dh / 2, mem_s16(t + T_INK), mem_s16(t + T_ROWS),
                  dw, dh, mem_s16(t + T_PITCH));
    dl_cmd(&p, 0xDE000000, DL_TEXT_END);  // G_DL
    *dl = p;
}

// N64 0x800DCB14: draws a text centred on (cx, cy), scaled by scale / 255 and then clamped to max_w x max_h (each
// axis on its own, so the aspect can change). key >= 0 is a number (key | 0xC0000000), else a string address.
// Ink width over 405 is capped as in text_draw_scaled. Emits G_DL 0x800F3780, G_DL 0x800F3748, text_dl_tlut,
// ovla_800DB9E8, G_DL 0x800F37B0.
void text_draw_fit(u32 *dl, s32 key, s32 cx, s32 cy, s32 scale, u32 tflags, s32 max_w, s32 max_h) {
    u32 p = *dl;
    if (key >= 0)
        key = (s32)((u32)key | 0xC0000000);
    u32 t = ovla_800DF3BC(key, tflags);
    if (t == 0)
        return;
    u32 c = p;
    p = c + 16;
    mem_w32(c + 4, DL_SPRITE_SETUP);
    mem_w32(c + 0, 0xDE000000);  // G_DL
    mem_w32(c + 8, 0xDE000000);  // G_DL
    mem_w32(c + 12, DL_WAVE_SETUP);
    text_dl_tlut(&p);
    s32 w = mem_s16(t + T_INK);
    s32 h = mem_s16(t + T_ROWS);
    if (w >= 406) {
        h = h * 405 / w;
        w = 405;
    }
    s32 dw = w * scale / 255;
    s32 dh = h * scale / 255;
    if (max_w < dw)
        dw = max_w;
    if (max_h < dh)
        dh = max_h;
    ovla_800DB9E8(&p, mem_u32(t + T_BITMAP), 0, cx - dw / 2, cy - dh / 2, mem_s16(t + T_INK), mem_s16(t + T_ROWS),
                  dw, dh, mem_s16(t + T_PITCH));
    dl_cmd(&p, 0xDE000000, DL_TEXT_END);  // G_DL
    *dl = p;
}

// N64 0x800DCD28: draws part of a text bitmap centred on (cx, cy): part / 255 of it, as a wipe. Full size w x h =
// ink (x 480 / 320 with text flag 0x8000) x rows, doubled with flags & 0x10, width over 405 capped (height scaled).
// flags & 0x200: the top part goes, bottom-anchored: source rows*part/255 of `rows`, destination height scaled the
// same, y moved down by what is cut; else the right part goes, left-anchored: source width pitch*part/255,
// destination width scaled the same. Nothing is drawn when a source or destination size is 0. One
// ovla_800DB9E8; no setup of its own (text_draw_part does that). The original traps (break) when rows (0x200) or
// pitch (otherwise) is 0.
void text_bitmap_draw_part(u32 *dl, u32 bitmap, s32 cx, s32 cy, s32 pitch, s32 rows, s32 ink, s32 part, u32 tflags,
                           u32 flags) {
    u32 p = *dl;
    s32 w;
    if (tflags & 0x8000)
        w = ink * 480 / 320;
    else
        w = ink;
    s32 h;
    if (flags & 0x10) {
        h = rows << 1;
        w <<= 1;
    } else {
        h = rows;
    }
    if (w >= 406) {
        h = h * 405 / w;
        w = 405;
    }
    s32 src_w, src_h, dst_w, dst_h;
    if (flags & 0x200) {
        src_h = rows * part / 255;
        dst_h = h * src_h / rows;
        src_w = pitch;
        dst_w = w;
        cy += h - dst_h;
    } else {
        src_w = pitch * part / 255;
        dst_w = w * src_w / pitch;
        src_h = rows;
        dst_h = h;
    }
    if (src_w == 0 || src_h == 0)
        return;
    if (dst_w == 0 || dst_h == 0)
        return;
    ovla_800DB9E8(&p, bitmap, 0, cx - w / 2, cy - h / 2, src_w, src_h, dst_w, dst_h, pitch);
    *dl = p;
}

// N64 0x800DCF74: draws part / 255 of a text (key as is: string address or file id) centred on (cx, cy) through
// text_bitmap_draw_part, between G_DL 0x800F3780, G_DL 0x800F3748, text_dl_tlut and G_DL 0x800F37B0.
void text_draw_part(u32 *dl, s32 key, s32 cx, s32 cy, s32 part, u32 tflags, u32 flags) {
    u32 p = *dl;
    u32 t = ovla_800DF3BC(key, tflags);
    if (t == 0)
        return;
    u32 c = p;
    p = c + 16;
    mem_w32(c + 4, DL_SPRITE_SETUP);
    mem_w32(c + 0, 0xDE000000);  // G_DL
    mem_w32(c + 8, 0xDE000000);  // G_DL
    mem_w32(c + 12, DL_WAVE_SETUP);
    text_dl_tlut(&p);
    text_bitmap_draw_part(&p, mem_u32(t + T_BITMAP), cx, cy, mem_s16(t + T_PITCH), mem_s16(t + T_ROWS),
                          mem_s16(t + T_INK), part, tflags, flags);
    dl_cmd(&p, 0xDE000000, DL_TEXT_END);  // G_DL
    *dl = p;
}

// N64 0x800DD094: draws a text with the appear effect flags & 0x3000 at progress (0..255; 255 = done). Only the low
// 16 bits of tflags and flags are passed on; x / y as s16.
//   0x1000: text_draw_scaled at scale 320 - progress / 4 (about 1.25x shrinking to 1x), centred on (x, y).
//   0x2000: text_draw_scaled at scale 768 - progress * 2 (3x shrinking to about 1x), centred on (x, y).
//   0x3000: text_draw_part with part = progress (a wipe in), centred on (x, y).
//   0 (none): text_draw_stretch with stretch = progress (twice as tall settling to 1:1), or 255 with flags & 0x20.
// The effect paths pass key as is (a string address; >= 0 would be a file id), the plain path draws a number for
// key >= 0.
void text_draw_fx(u32 *dl, s32 key, s32 x, s32 y, s32 progress, s32 tflags, u32 flags) {
    u32 p = *dl;
    u32 tf = (u32)tflags & 0xFFFF;
    switch (flags & FX_MASK) {
    case FX_ZOOM_B:
        text_draw_scaled(&p, key, (s16)x, (s16)y, 768 - (progress << 1), tf, flags & 0xFFFF);
        break;
    case FX_ZOOM_A:
        text_draw_scaled(&p, key, (s16)x, (s16)y, 320 - progress / 4, tf, flags & 0xFFFF);
        break;
    case FX_PART:
        text_draw_part(&p, key, (s16)x, (s16)y, progress, tf, flags & 0xFFFF);
        break;
    default:
        text_draw_stretch(&p, key, (s16)x, (s16)y, (flags & 0x20) ? 255 : progress, tf, flags & 0xFFFF);
        break;
    }
    *dl = p;
}

// N64 0x800DD1EC: allocates and clears two ovl_a caches (freed again by 0x800DD298) and resets ovl_a state:
// *0x8010581C = 1152 bytes, 96 entries of 12 whose first word (the key) is zeroed, last first; *0x80106490 = 1280
// bytes, 64 entries of 20 set to {+0 = the entry's own +8, +4 = 1, +8 = 0, +16 = 0}. Then clears 0x80106260,
// 0x80106154, 0x80106514 and 0x80106614 and calls ovla_800F286C, whose -1 it returns (v0). Called from the ovl_a
// set-up 0x800DA0B0. heap_alloc's 0 (no memory) is not checked.
s32 ovla_caches_init() {
    u32 a = heap_alloc(1152);
    mem_w32(A_CACHE12, a);
    u32 b = heap_alloc(1280);
    u32 e = mem_u32(A_CACHE12) + 1140;
    mem_w32(A_CACHE20, b);
    for (s32 i = 95; i >= 0; i--) {
        mem_w32(e, 0);
        e -= 12;
    }
    u32 r = mem_u32(A_CACHE20);
    for (s32 i = 0; i < 64; i++) {
        mem_w32(r + 0, r + 8);
        mem_w32(r + 4, 1);
        mem_w32(r + 8, 0);
        mem_w32(r + 16, 0);
        r += 20;
    }
    mem_w32(A_G_80106260, 0);
    mem_w32(A_G_80106154, 0);
    mem_w32(A_G_80106514, 0);
    mem_w32(A_G_80106614, 0);
    return ovla_800F286C();
}

}  // namespace nm
