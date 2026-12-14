// ovl_a (code shared by the menus and modes) colour-indexed texture display-list loaders (0x800DF938-0x800E0C80):
// a packed offset-table lookup, TLUT + CI texture block loads (gDPLoadTLUT + gDPLoadTextureBlock style), tile set-ups
// that leave the texel load to the caller, the texture header split, the texture-slot table, and thin wrappers that
// fetch a texture by resource id and emit one of the loaders. Static decomp from the asm, not yet run against a
// recording; nothing calls these yet.
//
// Texture header these read (the data a resource id resolves to): +4 u16 width, +6 u16 height, +8 u8 bits per
// texel (8 = CI8, anything else is treated as CI4), +10 u16 palette entry count, +16 the palette (RGBA16, count * 2
// bytes), then the pixels.
#include "nm_ovla_06.h"

namespace nm {

namespace {

enum : u32 {
    // Texture-slot table, 16-byte entries indexed by slot: +0 s32 resource id held, +4 u32 the slot's data (set on a
    // hit), +12 u32 flags (bit 0 set on a miss: guess, "needs loading", which something else services).
    A_TEX_SLOTS = 0x801056F0,
    TEX_SLOT_ID = 0, TEX_SLOT_DATA = 4, TEX_SLOT_FLAGS = 12,
    A_TEX_SLOT_BUF = 0x80105B70,  // u32: base of the slot buffers, 2096 bytes per slot (16 + 32 + 2048: guess, a
                                  // header, a 16-colour palette and 2 KB of texels)
};

// Texture header offsets (see the file comment).
enum : u32 { TEX_W = 4, TEX_H = 6, TEX_BITS = 8, TEX_PAL_N = 10, TEX_PAL = 16 };

inline void dl_put(u32 &g, u32 w0, u32 w1) {
    mem_w32(g, w0);
    mem_w32(g + 4, w1);
    g += 8;
}

inline s32 tex_is_ci8(u32 tex) { return mem_u8(tex + TEX_BITS) == 8; }  // xori 8 / sltiu 1

}  // namespace

// N64 0x800DF938: entry `index` of a packed table at `base`: +0 a LITTLE-endian u32 entry count (assembled from four
// bytes), +4 big-endian u32 offsets from `base`. Returns base + offsets[index], or `base` itself when index is
// negative or not below the count. Leaf.
u32 packed_table_entry(u32 base, s32 index) {
    const u32 count = ((u32)mem_u8(base + 3) << 24) | ((u32)mem_u8(base + 2) << 16) | ((u32)mem_u8(base + 1) << 8) |
                      (u32)mem_u8(base + 0);
    if (index < 0 || !((u32)index < count)) return base;  // srl 31 | (sltu ^ 1)
    return base + mem_u32(base + 4 + (u32)index * 4);
}

// N64 0x800DF994: appends 13 commands (104 bytes) at *dl that load a palette and a whole CI texture into TMEM and set
// render tile 0 up for it (no clamp / wrap or mask bits, tile 0 palette 0); advances *dl. is_ci8 bit 0 picks CI8
// (256-colour TLUT) over CI4 (16 colours). `img` / `tlut` are KSEG0 addresses (0x80000000 is subtracted).
//   G_SETTIMG RGBA16 w1 tlut, G_RDPTILESYNC, G_SETTILE tile 7 tmem 0x100, G_RDPLOADSYNC,
//   G_LOADTLUT tile 7 (255 or 15 = count - 1), G_RDPPIPESYNC,
//   G_SETTIMG CI16 w1 img, G_SETTILE tile 7 CI16, G_RDPLOADSYNC,
//   G_LOADBLOCK tile 7 (texels: CI8 (w*h+1)/2 - 1, CI4 (w*h+3)/4 - 1, capped at 2047; dxt CALC_DXT of w/8 or w/16
//   64-bit words, 0 when that is <= 0 (2048 masked to 12 bits)), G_RDPPIPESYNC,
//   G_SETTILE tile 0 CI8 / CI4 line (w+7)/8 or (w/2+7)/8, G_SETTILESIZE 0,0 to (w-1, h-1).
void dl_load_ci_block(u32 *dl, s32 is_ci8, s32 width, s32 height, u32 img, u32 tlut) {
    u32 g = *dl;
    const bool ci8 = (is_ci8 & 1) != 0;
    dl_put(g, 0xFD100000u, tlut - 0x80000000u);              // G_SETTIMG RGBA 16b width 1 (the palette)
    dl_put(g, 0xE8000000u, 0);                               // G_RDPTILESYNC
    dl_put(g, 0xF5000100u, 0x07000000u);                     // G_SETTILE tile 7, tmem 0x100
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    dl_put(g, 0xF0000000u, ci8 ? 0x073FC000u : 0x0703C000u); // G_LOADTLUT tile 7, 256 / 16 colours
    dl_put(g, 0xE7000000u, 0);                               // G_RDPPIPESYNC
    dl_put(g, 0xFD500000u, img - 0x80000000u);               // G_SETTIMG CI 16b width 1
    dl_put(g, 0xF5500000u, 0x07000000u);                     // G_SETTILE CI 16b tile 7
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    s32 words, texels;
    if (ci8) {
        words = width / 8;                                   // bgez / +7 / sra 3
        texels = ((width * height + 1) >> 1) - 1;
    } else {
        words = width / 16;                                  // bgez / +15 / sra 4
        texels = ((width * height + 3) >> 2) - 1;
    }
    if (!(texels < 2048)) texels = 2047;                     // slti / beql
    const u32 dxt = (words > 0) ? ((u32)((words + 2047) / words) & 0xFFF) : (2048u & 0xFFF);
    dl_put(g, 0xF3000000u, (((u32)texels & 0xFFF) << 12) | 0x07000000u | dxt);  // G_LOADBLOCK tile 7
    dl_put(g, 0xE7000000u, 0);                               // G_RDPPIPESYNC
    if (ci8) {
        dl_put(g, 0xF5480000u | (((u32)((width + 7) >> 3) & 0x1FF) << 9), 0);       // G_SETTILE CI 8b tile 0
    } else {
        dl_put(g, 0xF5400000u | (((u32)(((width >> 1) + 7) >> 3) & 0x1FF) << 9), 0);  // G_SETTILE CI 4b tile 0
    }
    dl_put(g, 0xF2000000u, ((((u32)(width - 1) << 2) & 0xFFF) << 12) | (((u32)(height - 1) << 2) & 0xFFF));
    *dl = g;
}

// N64 0x800DFD84: dl_load_ci_block with clamp / mirror and mask bits: the same 13 commands, except both G_SETTILEs
// for the CI image (load tile 7 and render tile 0) carry cmt (bits 18-19), maskt (14-17), cms (8-9) and masks (4-7)
// (shifts 0). Arguments: stack +16 img, +20 tlut, +24 cms, +28 cmt, +32 masks, +36 maskt.
void dl_load_ci_block_wrap(u32 *dl, s32 is_ci8, s32 width, s32 height, u32 img, u32 tlut, s32 cms, s32 cmt,
                           s32 masks, s32 maskt) {
    u32 g = *dl;
    const bool ci8 = (is_ci8 & 1) != 0;
    const u32 wrap = ((u32)(cmt & 3) << 18) | ((u32)(maskt & 0xF) << 14) | ((u32)(cms & 3) << 8) |
                     ((u32)(masks & 0xF) << 4);
    dl_put(g, 0xFD100000u, tlut - 0x80000000u);              // G_SETTIMG RGBA 16b width 1 (the palette)
    dl_put(g, 0xE8000000u, 0);                               // G_RDPTILESYNC
    dl_put(g, 0xF5000100u, 0x07000000u);                     // G_SETTILE tile 7, tmem 0x100
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    dl_put(g, 0xF0000000u, ci8 ? 0x073FC000u : 0x0703C000u); // G_LOADTLUT tile 7, 256 / 16 colours
    dl_put(g, 0xE7000000u, 0);                               // G_RDPPIPESYNC
    dl_put(g, 0xFD500000u, img - 0x80000000u);               // G_SETTIMG CI 16b width 1
    dl_put(g, 0xF5500000u, wrap | 0x07000000u);              // G_SETTILE CI 16b tile 7 + wrap bits
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    s32 words, texels;
    if (ci8) {
        words = width / 8;
        texels = ((width * height + 1) >> 1) - 1;
    } else {
        words = width / 16;
        texels = ((width * height + 3) >> 2) - 1;
    }
    if (!(texels < 2048)) texels = 2047;
    const u32 dxt = (words > 0) ? ((u32)((words + 2047) / words) & 0xFFF) : (2048u & 0xFFF);
    dl_put(g, 0xF3000000u, (((u32)texels & 0xFFF) << 12) | 0x07000000u | dxt);  // G_LOADBLOCK tile 7
    dl_put(g, 0xE7000000u, 0);                               // G_RDPPIPESYNC
    if (ci8) {
        dl_put(g, 0xF5480000u | (((u32)((width + 7) >> 3) & 0x1FF) << 9), wrap);       // G_SETTILE CI 8b tile 0
    } else {
        dl_put(g, 0xF5400000u | (((u32)(((width >> 1) + 7) >> 3) & 0x1FF) << 9), wrap);  // G_SETTILE CI 4b tile 0
    }
    dl_put(g, 0xF2000000u, ((((u32)(width - 1) << 2) & 0xFFF) << 12) | (((u32)(height - 1) << 2) & 0xFFF));
    *dl = g;
}

// N64 0x800E0230: appends 9 commands (72 bytes): loads the palette (as in dl_load_ci_block), points G_SETTIMG at the
// CI image as 16-bit texels of width w/2 (CI8) or w/4 (CI4), sets load tile 7 (CI16) and render tile 0 (CI8 / CI4,
// line ((w>>1)+7)/8 in both cases, no wrap bits) but loads no texels and sets no tile size: the caller follows it
// with its own G_LOADTILE / G_SETTILESIZE per strip. is_ci8 is tested whole (beq a1, zero), not bit 0.
void dl_ci_tlut_tiles(u32 *dl, s32 is_ci8, s32 width, u32 img, u32 tlut) {
    u32 g = *dl;
    dl_put(g, 0xFD100000u, tlut - 0x80000000u);              // G_SETTIMG RGBA 16b width 1 (the palette)
    dl_put(g, 0xE8000000u, 0);                               // G_RDPTILESYNC
    dl_put(g, 0xF5000100u, 0x07000000u);                     // G_SETTILE tile 7, tmem 0x100
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    if (is_ci8 != 0) {
        dl_put(g, 0xF0000000u, 0x073FC000u);                 // G_LOADTLUT tile 7, 256 colours
        dl_put(g, 0xE7000000u, 0);                           // G_RDPPIPESYNC
        const s32 half = width >> 1;                         // sra
        dl_put(g, 0xFD500000u | ((u32)(half - 1) & 0xFFF), img - 0x80000000u);  // G_SETTIMG CI 16b width w/2
        dl_put(g, 0xF5500000u, 0x07000000u);                 // G_SETTILE CI 16b tile 7
        dl_put(g, 0xF5480000u | (((u32)((half + 7) >> 3) & 0x1FF) << 9), 0);    // G_SETTILE CI 8b tile 0
    } else {
        dl_put(g, 0xF0000000u, 0x0703C000u);                 // G_LOADTLUT tile 7, 16 colours
        dl_put(g, 0xE7000000u, 0);                           // G_RDPPIPESYNC
        dl_put(g, 0xFD500000u | ((u32)((width >> 2) - 1) & 0xFFF), img - 0x80000000u);  // CI 16b width w/4
        dl_put(g, 0xF5500000u, 0x07000000u);                 // G_SETTILE CI 16b tile 7
        dl_put(g, 0xF5400000u | (((u32)(((width >> 1) + 7) >> 3) & 0x1FF) << 9), 0);  // G_SETTILE CI 4b tile 0
    }
    *dl = g;
}

// N64 0x800E0454: like dl_ci_tlut_tiles (9 commands, no texel load), but G_SETTIMG names the image at its own size
// (CI8 / CI4) with width img_width, and both following G_SETTILEs (tile 7, then tile 0) use that size: CI8 line
// (tile_width+7)/8, CI4 line 0 (tile_width unused). Suits G_LOADTILE of a sub-rectangle of a wider image.
// Arguments: stack +16 img, +20 tlut. is_ci8 tested whole.
void dl_ci_tlut_tiles_w(u32 *dl, s32 is_ci8, s32 img_width, s32 tile_width, u32 img, u32 tlut) {
    u32 g = *dl;
    dl_put(g, 0xFD100000u, tlut - 0x80000000u);              // G_SETTIMG RGBA 16b width 1 (the palette)
    dl_put(g, 0xE8000000u, 0);                               // G_RDPTILESYNC
    dl_put(g, 0xF5000100u, 0x07000000u);                     // G_SETTILE tile 7, tmem 0x100
    dl_put(g, 0xE6000000u, 0);                               // G_RDPLOADSYNC
    if (is_ci8 != 0) {
        dl_put(g, 0xF0000000u, 0x073FC000u);                 // G_LOADTLUT tile 7, 256 colours
        dl_put(g, 0xE7000000u, 0);                           // G_RDPPIPESYNC
        dl_put(g, 0xFD480000u | ((u32)(img_width - 1) & 0xFFF), img - 0x80000000u);  // G_SETTIMG CI 8b
        const u32 tile = 0xF5480000u | (((u32)((tile_width + 7) >> 3) & 0x1FF) << 9);
        dl_put(g, tile, 0x07000000u);                        // G_SETTILE CI 8b tile 7
        dl_put(g, tile, 0);                                  // G_SETTILE CI 8b tile 0
    } else {
        dl_put(g, 0xF0000000u, 0x0703C000u);                 // G_LOADTLUT tile 7, 16 colours
        dl_put(g, 0xE7000000u, 0);                           // G_RDPPIPESYNC
        dl_put(g, 0xFD400000u | ((u32)(img_width - 1) & 0xFFF), img - 0x80000000u);  // G_SETTIMG CI 4b
        dl_put(g, 0xF5400000u, 0x07000000u);                 // G_SETTILE CI 4b tile 7, line 0
        dl_put(g, 0xF5400000u, 0);                           // G_SETTILE CI 4b tile 0, line 0
    }
    *dl = g;
}

// N64 0x800E0660: splits a texture header: *out_tlut = tex + 16 (the palette), *out_img = tex + 16 + palette count
// (u16 +10) * 2 (the pixels). Returns tex. Leaf. (The outputs are the caller's stack words; host pointers here.)
u32 tex_header_split(u32 tex, u32 *out_img, u32 *out_tlut) {
    const u32 pal = tex + TEX_PAL;
    *out_tlut = pal;
    *out_img = pal + ((u32)mem_u16(tex + TEX_PAL_N) << 1);
    return tex;
}

// N64 0x800E0680: looks resource `id` up (ovla_800DF3BC(id, 0): 0 for id -1, a missing or a still-loading entry)
// and, when found, splits its texture header as tex_header_split does. Returns the header or 0 (outputs untouched).
u32 tex_fetch_split(s32 id, u32 *out_img, u32 *out_tlut) {
    const u32 tex = ovla_800DF3BC(id, 0);
    if (tex == 0) return 0;
    const u32 pal = tex + TEX_PAL;
    *out_tlut = pal;
    *out_img = pal + ((u32)mem_u16(tex + TEX_PAL_N) << 1);
    return tex;
}

// N64 0x800E06D8: fetches texture `id` and appends dl_load_ci_block for its whole image (CI8 when bits == 8). Returns
// the texture header, or 0 with *dl untouched when the id does not resolve.
u32 dl_load_tex_id(u32 *dl, s32 id) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    dl_load_ci_block(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), mem_u16(tex + TEX_H), img, tlut);
    *dl = g;
    return tex;
}

// N64 0x800E0760: texture-slot table (A_TEX_SLOTS, 16 bytes per slot). id -1: returns 0. When slot `slot` holds a
// different id: records `id` there, sets flags bit 0 (guess: asks for it to be loaded) and returns 0. When it holds
// `id`: sets the slot's data to the slot buffer (A_TEX_SLOT_BUF + slot * 2096) and returns it.
u32 tex_slot_get(s32 id, s32 slot) {
    if (id == -1) return 0;
    const u32 e = A_TEX_SLOTS + (u32)(slot << 4);
    if ((s32)mem_u32(e + TEX_SLOT_ID) != id) {
        const u32 flags = mem_u32(e + TEX_SLOT_FLAGS);
        mem_w32(e + TEX_SLOT_ID, (u32)id);
        mem_w32(e + TEX_SLOT_FLAGS, flags | 1);
        return 0;
    }
    const u32 buf = mem_u32(A_TEX_SLOT_BUF);
    mem_w32(e + TEX_SLOT_DATA, buf);
    if (slot != 0) mem_w32(e + TEX_SLOT_DATA, buf + (u32)(slot * 2096));  // ((32+1)*4-1)*16 = 2096
    return mem_u32(e + TEX_SLOT_DATA);
}

// N64 0x800E0804: dl_load_tex_id for a texture held in slot `slot` (tex_slot_get): appends dl_load_ci_block for its
// whole image. Returns the header, or 0 with *dl untouched when the slot does not hold `id` yet.
u32 dl_load_tex_slot(u32 *dl, s32 id, s32 slot) {
    u32 g = *dl;  // sp+24
    const u32 tex = tex_slot_get(id, slot);
    if (tex == 0) return 0;
    const u32 pal = tex + TEX_PAL;
    const u32 img = pal + ((u32)mem_u16(tex + TEX_PAL_N) << 1);
    dl_load_ci_block(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), mem_u16(tex + TEX_H), img, pal);
    *dl = g;
    return tex;
}

// N64 0x800E0890: dl_load_tex_id with wrap / mask bits: appends dl_load_ci_block_wrap(cms, cmt, masks, maskt).
// Arguments: stack +16 masks, +20 maskt. Returns the header or 0 (*dl untouched).
u32 dl_load_tex_id_wrap(u32 *dl, s32 id, s32 cms, s32 cmt, s32 masks, s32 maskt) {
    u32 g = *dl;  // sp+48
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    dl_load_ci_block_wrap(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), mem_u16(tex + TEX_H), img, tlut, cms, cmt,
                          masks, maskt);
    *dl = g;
    return tex;
}

// N64 0x800E0958: fetches texture `id` and appends dl_ci_tlut_tiles for it (palette load and tile set-up only).
// Returns the header or 0 (*dl untouched).
u32 dl_tiles_tex_id(u32 *dl, s32 id) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    dl_ci_tlut_tiles(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), img, tlut);
    *dl = g;
    return tex;
}

// N64 0x800E09D8: dl_tiles_tex_id for a texture header already in hand (no lookup, no null check). Returns tex.
u32 dl_tiles_tex_hdr(u32 *dl, u32 tex) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 t = tex_header_split(tex, &img, &tlut);
    dl_ci_tlut_tiles(&g, tex_is_ci8(t), mem_u16(t + TEX_W), img, tlut);
    *dl = g;
    return t;
}

// N64 0x800E0A4C: fetches texture `id` and appends dl_ci_tlut_tiles_w with the image width, `tile_width`, and the
// image address advanced by `byte_offset`. Returns the header or 0 (*dl untouched).
u32 dl_tiles_tex_id_w(u32 *dl, s32 tile_width, s32 id, s32 byte_offset) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    dl_ci_tlut_tiles_w(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), tile_width, img + (u32)byte_offset, tlut);
    *dl = g;
    return tex;
}

// N64 0x800E0AF0: fetches texture `id` and appends dl_load_ci_block for `rows` rows starting at row `row`: the image
// address is advanced by width * row * bits / 8 bytes (signed, truncating) and the block is width x rows. Returns
// the header or 0 (*dl untouched).
u32 dl_load_tex_id_rows(u32 *dl, s32 row, s32 rows, s32 id) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    const s32 bits = (s32)((u32)mem_u16(tex + TEX_W) * (u32)row * (u32)mem_u8(tex + TEX_BITS));  // two mults, lo
    img += (u32)(bits / 8);  // bltzl +7 / sra 3
    dl_load_ci_block(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), rows, img, tlut);
    *dl = g;
    return tex;
}

// N64 0x800E0BC4: dl_tiles_tex_id starting at row `row` (image advanced by width * row * bits / 8 bytes, as in
// dl_load_tex_id_rows). Returns the header or 0 (*dl untouched).
u32 dl_tiles_tex_id_rows(u32 *dl, s32 row, s32 id) {
    u32 g = *dl;  // sp+32
    u32 img, tlut;
    const u32 tex = tex_fetch_split(id, &img, &tlut);
    if (tex == 0) return 0;
    const s32 bits = (s32)((u32)mem_u16(tex + TEX_W) * (u32)row * (u32)mem_u8(tex + TEX_BITS));
    img += (u32)(bits / 8);
    dl_ci_tlut_tiles(&g, tex_is_ci8(tex), mem_u16(tex + TEX_W), img, tlut);
    *dl = g;
    return tex;
}

}  // namespace nm
