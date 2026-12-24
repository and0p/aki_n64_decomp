// vp_main_textures.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_textures.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// One triangle index word of a G_TRI1 / G_TRI2 command: (i0*2) << 16 | (i1*2) << 8 | i2*2, each byte-wrapped.
// Static helper as in No Mercy's nm_main_textures.cpp (no N64 address of its own; inlined in both list writers).
static u32 tri_word(u8 i0, u8 i1, u8 i2) {
    return ((u32)((i0 << 1) & 0xFF) << 16) | ((u32)(i1 << 9) & 0xFE00) | (u32)((i2 << 1) & 0xFF);
}

// mesh_tris_build / mesh_tris_build_b: writes the triangle display list at `dl` for the mesh data at `mesh`, using
// rec's counts (+1 triangles, +2 vertices). Static helper as in No Mercy (both N64 functions are the same code
// with a different list field):
//   gSPClearGeometryMode(G_CULL_BOTH)  D9FFF9FF 00000000
//   gSPSetGeometryMode(G_CULL_BACK)    D9FFFFFF 00000400
//   G_TRI2 (06) for each pair of 3-byte triangles after the 8-byte header and the 8-byte vertices,
//   G_TRI1 (05) for an odd last one, G_RDPPIPESYNC (E7), G_ENDDL (DF).
// The pair loop runs while i < tris - 1 (unsigned), entered only when tris - 1 != 0.
static void tris_dl_write(u32 rec, u32 dl, u32 mesh) {
    u32 a3 = dl;
    mem_w32(a3 + 0, 0xD9FFF9FF);  // G_GEOMETRYMODE: clear 0x600 (G_CULL_BOTH)
    mem_w32(a3 + 4, 0);
    a3 += 8;
    mem_w32(a3 + 0, 0xD9FFFFFF);  // G_GEOMETRYMODE: set 0x400 (G_CULL_BACK)
    mem_w32(a3 + 4, 1024);
    u32 a1 = mesh + (u32)((s32)mem_s8(rec + 2) * 8 + 8);  // the triangles: after the header and the vertices
    a3 += 8;
    u32 i = 0;  // t1
    if ((s32)mem_s8(rec + 1) - 1 != 0) {
        do {
            mem_w32(a3 + 0, 0x06000000u | tri_word(mem_u8(a1 + 0), mem_u8(a1 + 1), mem_u8(a1 + 2)));  // G_TRI2
            mem_w32(a3 + 4, tri_word(mem_u8(a1 + 3), mem_u8(a1 + 4), mem_u8(a1 + 5)));
            a3 += 8;
            a1 += 6;
            i += 2;
        } while (i < (u32)((s32)mem_s8(rec + 1) - 1));
    }
    if (i < (u32)(s32)mem_s8(rec + 1)) {
        mem_w32(a3 + 4, 0);
        mem_w32(a3 + 0, 0x05000000u | tri_word(mem_u8(a1 + 0), mem_u8(a1 + 1), mem_u8(a1 + 2)));  // G_TRI1
        a3 += 8;
    }
    mem_w32(a3 + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(a3 + 4, 0);
    a3 += 8;
    mem_w32(a3 + 0, 0xDF000000);  // G_ENDDL
    mem_w32(a3 + 4, 0);
}

// N64 0x8000BA54: a mesh part's triangle display list (at part +28): culling set to back faces, G_TRI2 per pair
// of triangles, a G_TRI1 for an odd one, pipe sync, end (tris_dl_write). `mesh` is the part file: an 8-byte header,
// 8 bytes per vertex (count at part +2), then 3-byte triangles (count at part +1).
// No Mercy: mesh_tris_build (0x8000BEB0). No difference found.
void mesh_tris_build(u32 part, u32 mesh) {
    tris_dl_write(part, mem_u32(part + 28), mesh);
}

// N64 0x8000BBD0: mesh_tris_build with the list at rec +8 instead of +28 (same code otherwise; the counts are still
// rec +1 / +2).
// No Mercy: mesh_tris_build_b (0x8000C02C). No difference found.
void mesh_tris_build_b(u32 rec, u32 mesh) {
    tris_dl_write(rec, mem_u32(rec + 8), mesh);
}

// N64 0x8000BD4C: builds 16-byte F3DEX2 vertices at `vtx` from the mesh file at `mesh`.
// Header: byte 0 bit 7 = "wide texture coordinates, fixed colour"; bits 6-0 + 1 = scale. Byte 1 & 0x7F = count.
// Bytes 4 / 5 / 6 (s8) * 16 = x / y / z offsets. Byte 7: high nibble added to s, low nibble << 4 to t.
// Each 8-byte entry (from +8): x, y, z (s8) -> (c + offset) * scale; flag 0. Then either
//   s = (byte3 + hi) * 32 + 8, t = (byte4 + lo << 4) * 32 + 8, colour bytes 5 / 6 / 7      (bit 7 clear), or
//   s = u16 bytes 4-5 * 32 + 8, t = u16 bytes 6-7 * 32 + 8, colour 127 / 127 / 127          (bit 7 set);
// alpha 255.
// No Mercy: mesh_verts_build (0x8000C1A8). The wide-coordinate case's fixed colour is 127 here (No Mercy: 200).
void mesh_verts_build(u32 vtx, u32 mesh) {
    u32 t0 = vtx;
    u32 e = mesh + 8;  // t2: the packed vertices
    u8 h7 = mem_u8(mesh + 7);
    s32 t_add = (s32)((u32)(h7 << 4) & 0xF0);  // t9
    s32 s_add = (s32)(h7 & 0xF0);              // t7
    u8 h0 = mem_u8(mesh + 0);
    u32 count = (u32)mem_u8(mesh + 1) & ~0x80u;  // t4 (and with -129)
    u32 wide = h0 & 0x80;                        // t8
    s32 scale = (s32)(h0 & ~0x80u) + 1;          // t1
    s32 xo = (s32)mem_s8(mesh + 4) * 16;
    s32 yo = (s32)mem_s8(mesh + 5) * 16;
    s32 zo = (s32)mem_s8(mesh + 6) * 16;
    if (count == 0)
        return;
    u32 i = 0;
    do {
        mem_w16(t0 + 0, (u16)(((s32)mem_s8(e + 0) + xo) * scale));
        mem_w16(t0 + 2, (u16)(((s32)mem_s8(e + 1) + yo) * scale));
        s32 z = ((s32)mem_s8(e + 2) + zo) * scale;
        mem_w16(t0 + 6, 0);
        mem_w16(t0 + 4, (u16)z);
        if (wide == 0) {
            mem_w16(t0 + 8, (u16)((((s32)mem_u8(e + 3) + s_add) << 5) + 8));
            mem_w16(t0 + 10, (u16)((((s32)mem_u8(e + 4) + t_add) << 5) + 8));
            mem_w8(t0 + 12, mem_u8(e + 5));
            mem_w8(t0 + 13, mem_u8(e + 6));
            mem_w8(t0 + 14, mem_u8(e + 7));
        } else {
            mem_w16(t0 + 8, (u16)(((u32)mem_u16(e + 4) << 5) + 8));
            u16 tt = mem_u16(e + 6);
            mem_w8(t0 + 12, 127);
            mem_w8(t0 + 13, 127);
            mem_w8(t0 + 14, 127);
            mem_w16(t0 + 10, (u16)(((u32)tt << 5) + 8));
        }
        mem_w8(t0 + 15, 255);
        e += 8;
        t0 += 16;
        i++;
    } while (i < count);
}

// N64 0x8000BEB8: one heap block for a mesh part: verts * 16 bytes of vertices, then (tris / 2 + cmds + 5) * 8
// bytes of commands. +16 / +20 the block (the vertices), +24 = +20 + verts * 16 (the material
// list, room for `cmds` commands), +28 = +24 + cmds * 8 (the triangle list).
// No Mercy: mesh_part_alloc (0x8000C314). No difference found.
void mesh_part_alloc(u32 part, s16 verts, s16 tris, s16 cmds) {
    s32 vbytes = (s32)verts * 16;  // s1 (sll 16, sra 12)
    s32 n = (s32)cmds;             // s0
    u32 p = heap_alloc((u32)(vbytes + ((s32)tris / 2 + (n + 5)) * 8));
    mem_w32(part + 16, p);  // the block
    mem_w32(part + 20, p);  // the vertices
    p += (u32)vbytes;
    mem_w32(part + 24, p);  // the material list
    p += (u32)(n * 8);
    mem_w32(part + 28, p);  // the triangle list
}

// N64 0x8000C0D8: clears a sprite / part record: bytes 0-6, halves 8 / 10, words 12-44 (byte 7 is left).
// No Mercy: sprite_init (0x8000C4FC). No difference found.
void sprite_init(u32 sprite) {
    mem_w8(sprite + 0, 0);
    mem_w8(sprite + 1, 0);
    mem_w8(sprite + 2, 0);
    mem_w8(sprite + 3, 0);
    mem_w8(sprite + 4, 0);
    mem_w8(sprite + 5, 0);
    mem_w8(sprite + 6, 0);
    mem_w16(sprite + 8, 0);
    mem_w16(sprite + 10, 0);
    mem_w32(sprite + 12, 0);
    mem_w32(sprite + 16, 0);
    mem_w32(sprite + 20, 0);
    mem_w32(sprite + 24, 0);
    mem_w32(sprite + 28, 0);
    mem_w32(sprite + 32, 0);
    mem_w32(sprite + 36, 0);
    mem_w32(sprite + 40, 0);
    mem_w32(sprite + 44, 0);
}

// N64 0x8000C1AC: loads mesh part `file` into `part` with pool `pool` (part +48; mesh_part_load) and hangs it on
// `node`: node +26 = the part's flag byte (+6), +12 = its vertices (+20), node_attach_display(node, vertex count).
// The node's display record (+20): +0 = 1, +48 vertices, +44 / +46 = part bytes 2 / 3 (s8), +52 = the material
// list (+24), or if that is 0 the triangle list (+28) when that is not 0. Then draw_list_add_unique(node) and node
// +0 / +4 / +8 = w0 / w1 / w2.
// No Mercy: node_setup_part (0x8000C58C). No difference found.
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2) {
    mem_w32(part + 48, pool);
    mesh_part_load(part, file);
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 20));
    node_attach_display(node, mem_s8(part + 2));
    u32 d = mem_u32(node + 20);  // the display record
    mem_w32(d + 0, 1);
    mem_w32(d + 48, mem_u32(part + 20));
    mem_w16(d + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(d + 46, (u16)(s16)mem_s8(part + 3));
    u32 l = mem_u32(part + 24);
    if (l != 0) {
        mem_w32(d + 52, l);
    } else {
        u32 l2 = mem_u32(part + 28);
        if (l2 != 0)
            mem_w32(d + 52, l2);
    }
    draw_list_add_unique(node);
    mem_w32(node + 0, w0);
    mem_w32(node + 4, w1);
    mem_w32(node + 8, w2);
}

// The compiler's double-to-unsigned conversion (tlut_greyscale): trunc.w.d, or for d >= 2^31
// trunc.w.d(d - 2^31) | 0x80000000. Static helper as in No Mercy (inlined in the N64 code).
static u32 dbl_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// N64 0x8000C294: turns `count` RGBA5551 colours at `tlut` grey, in doubles (constants 0x8004A9E0-0x8004A9F8):
// g' = (u16)(g * 0.7), b' = (u16)(b * 0.4), grey = (r + g' + b') * (1/3) truncated; the colour becomes grey in all
// three channels, alpha bit kept. Run when A_TLUT_GREYSCALE is 1.
// No Mercy: tlut_greyscale (0x8000C674). No difference found.
void tlut_greyscale(u32 tlut, u16 count) {
    u32 p = tlut;  // a3
    for (u32 i = 0; i < count; i++) {
        u16 c = mem_u16(p);
        u32 r = (u32)c >> 11;
        u32 g = ((u32)c >> 6) & 0x1F;
        u32 b = ((u32)c >> 1) & 0x1F;
        u32 a = c & 1;
        u32 g2 = dbl_to_u32((f64)(s32)g * 0.7);
        u32 b2 = dbl_to_u32((f64)(s32)b * 0.4);
        s32 sum = (s32)(r + (g2 & 0xFFFF) + (b2 & 0xFFFF));
        u32 grey = dbl_to_u32((f64)sum * 0.3333333333333333);
        mem_w16(p, (u16)(a | (grey << 11) | (grey << 6) | (grey << 1)));
        p += 2;
    }
}

// N64 0x8000C4F0: loads texture file `tex` into the sprite's texture buffer (+32) and palette file `pal` into its
// palette buffer (+36), each skipped when its id is 0, then rebuilds the sprite's material display list.
// No Mercy: texture_load (0x8000C8CC). Here the function always ends with material_dl_build(sprite, 0) (No Mercy's
// does not); the texture capacity test is unsigned.
// - texture: a buffer exists and its capacity (+12) is at least the file's unpacked size (unsigned): reused.
//   Otherwise freed, and a new one of max(size, 2056) bytes allocated (+12 = that size).
// - palette: a buffer exists and the file is at most 32 bytes: reused. Otherwise freed and a new one of
//   max(size, 32) bytes allocated. Greyed (tlut_greyscale over size / 2 colours) when A_TLUT_GREYSCALE is 1.
// - material_dl_build(sprite, 0), whatever was loaded.
void texture_load(u32 sprite, s16 tex, s16 pal) {
    u32 rd[4];  // sp+48: file_read's record, both reads
    if (tex != 0) {
        u32 info[4];  // sp+16
        file_lookup(info, (u16)tex);
        bool reuse = false;
        u32 p = mem_u32(sprite + 32);
        if (p != 0) {
            if (!(mem_u32(sprite + 12) < info[2])) {  // sltu
                reuse = true;
            } else {
                heap_free(p);
                mem_w32(sprite + 32, 0);
            }
        }
        if (!reuse) {
            if ((s32)info[2] < 2056)
                info[2] = 2056;
            mem_w32(sprite + 32, heap_alloc(info[2]));
            mem_w32(sprite + 12, info[2]);  // capacity
        }
        file_read(rd, (u16)tex, mem_u32(sprite + 32));
    }
    if (pal != 0) {
        u32 info[4];  // sp+32
        file_lookup(info, (u16)pal);
        bool reuse = false;
        u32 p = mem_u32(sprite + 36);
        if (p != 0) {
            if ((s32)info[2] < 33) {
                reuse = true;
            } else {
                heap_free(p);
                mem_w32(sprite + 36, 0);
            }
        }
        if (!reuse) {
            if ((s32)info[2] < 32)
                info[2] = 32;
            mem_w32(sprite + 36, heap_alloc(info[2]));
        }
        file_read(rd, (u16)pal, mem_u32(sprite + 36));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(sprite + 36), (u16)((s32)info[2] / 2));
    }
    material_dl_build(sprite, 0);
}

// N64 0x8000C96C: stamps a layer (texture file `tex`, palette file `pal`, both read into temporary heap buffers)
// onto a slot's 8-bit texture (+32) and palette (+36): a wrestler's layers (layers_stamp, tone_layers_stamp,
// model_build_head_textures). Nothing happens
// unless the slot's texture header byte 2 is 1 (8-bit) and both ids are not 0; nothing is written unless the
// layer's width (1 << header byte 6) equals the slot's (+8) and the slot's height (+10) is at least `yoff`.
// No Mercy: texture_stamp_layer (0x8000CAF8). This one also requires the slot texture's header byte 2 == 1, and
// takes either a 4-bit layer (two pixels a byte, as No Mercy) or, when the layer's header byte 2 is 1, an 8-bit
// layer (one pixel a byte); the height clamp compares unsigned.
// - rows: `row` (0 when negative) 0: slot height - |yoff|, cut to the layer height when that is lower (unsigned
//   compare); the slot's pixels from row yoff (yoff >= 0) or the layer's from row -yoff (yoff < 0). Otherwise
//   max(0, slot height - row), both from row `row`.
// - each layer pixel n (clamped to count - 1) whose layer colour is not 0 writes n + band to the slot pixel.
// - the layer's colours are copied over the slot palette from index `band`: min((count * 2) & 0xFF or the palette
//   file's size, 512 - band * 2) bytes (both cut to a byte). Then greyed (tlut_greyscale) when A_TLUT_GREYSCALE
//   is 1.
// - both temporary buffers freed.
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s8 row) {
    s8 rowc = row < 0 ? 0 : row;  // s4 / fp
    // ? The slot's texture header byte is read before the ids are tested (and with no check that +32 is set).
    bool slot_8bit = mem_u8(mem_u32(slot + 32) + 2) == 1;
    if (!(slot_8bit && tex != 0))
        return;
    if (pal == 0)
        return;
    u32 info[4];    // sp+16 (both lookups)
    u32 rd_tex[4];  // sp+32
    u32 rd_pal[4];  // sp+48
    file_lookup(info, tex);
    u32 layer = heap_alloc(info[2]);  // s3
    file_read(rd_tex, tex, layer);
    file_lookup(info, pal);
    u32 lpal = heap_alloc(info[2]);   // s0
    file_read(rd_pal, pal, lpal);
    u32 w = 1u << (mem_u8(layer + 6) & 31);  // t1
    u32 h = 1u << (mem_u8(layer + 7) & 31);  // a2
    if ((s32)w == (s32)mem_s16(slot + 8)) {
        s32 sh = mem_s16(slot + 10);  // a0: the slot's height
        if (!(sh < (s32)yoff)) {
            s32 rows;  // t0
            if (rowc != 0) {
                s32 v = sh - (s32)rowc;
                rows = ((s16)v >= 0) ? v : 0;
            } else {
                s32 ay = yoff;
                if (yoff < 0)
                    ay = -ay;
                s32 v = sh - ay;
                rows = v;
                if (h < (u32)(s32)(s16)v)  // sltu
                    rows = (s32)h;
            }
            u32 dst = mem_u32(slot + 32) + 8;  // a1: the slot's pixels (8-bit, w bytes a row)
            u32 src = layer + 8;               // a2: the layer's pixels
            s32 lim = (s32)count - 1;          // t2 (the clamp test) / t0 (the clamp value): the same value
            if (mem_u8(layer + 2) != 1) {
                // A 4-bit layer: w / 2 bytes a row, high nibble first.
                if (rowc != 0) {
                    src += (u32)(s32)rowc * (w >> 1);
                    dst += (u32)(s32)rowc * w;
                } else if (yoff >= 0) {
                    dst += (u32)(s32)yoff * w;
                } else {
                    src -= (u32)(s32)yoff * (w >> 1);
                }
                u32 nrows = (u32)(s32)(s16)rows;  // t4
                if (nrows != 0) {
                    u32 half = w >> 1;  // t5 / t3
                    u32 r = 0;          // a3
                    do {
                        if (half != 0) {
                            u32 x = 0;  // a0
                            do {
                                s32 n = mem_u8(src) >> 4;
                                if (lim < n)
                                    n = lim;
                                if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                    mem_w8(dst, (u8)(n + band));
                                n = mem_u8(src) & 0xF;
                                dst += 1;
                                if (lim < n)
                                    n = lim;
                                if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                    mem_w8(dst, (u8)(n + band));
                                dst += 1;
                                x++;
                                src += 1;
                            } while (x < half);
                        }
                        r++;
                    } while (r < nrows);
                }
            } else {
                // An 8-bit layer: w bytes a row.
                if (rowc != 0) {
                    u32 o = (u32)(s32)rowc * w;
                    src += o;
                    dst += o;
                } else if (yoff >= 0) {
                    dst += (u32)(s32)yoff * w;
                } else {
                    src -= (u32)(s32)yoff * w;
                }
                u32 nrows = (u32)(s32)(s16)rows;  // t3
                if (nrows != 0) {
                    u32 r = 0;  // a3
                    do {
                        if (w != 0) {
                            u32 x = 0;  // a0
                            do {
                                s32 n = mem_u8(src);
                                if (lim < n)
                                    n = lim;
                                if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                    mem_w8(dst, (u8)(n + band));
                                dst += 1;
                                x++;
                                src += 1;
                            } while (x < w);
                        }
                        r++;
                    } while (r < nrows);
                }
            }
            // The palette.
            u32 nbytes = (u32)count << 1;  // s2
            u32 off = (u32)band << 1;      // a3
            u32 s = lpal;                  // a2
            s32 psize = (s32)info[2];      // the palette file's unpacked size
            if (psize < (s32)(nbytes & 0xFF))
                nbytes = (u32)psize;
            u32 d = mem_u32(slot + 36) + off;  // a1
            s32 room = 512 - (s32)off;
            s32 cnt = room;  // t0
            if ((s32)(nbytes & 0xFF) < room)
                cnt = (s32)(nbytes & 0xFF);
            s32 n16 = (s16)cnt;
            if (n16 != 0) {
                u32 i = 0;
                do {
                    mem_w8(d, mem_u8(s));
                    s += 1;
                    i++;
                    d += 1;
                } while (i < (u32)n16);
            }
            u32 tl = mem_u32(slot + 36) + off;
            if (mem_u16(A_TLUT_GREYSCALE) == 1)
                tlut_greyscale(tl, (u16)(n16 / 2));
        }
    }
    heap_free(lpal);
    heap_free(layer);
}

// N64 0x8000BF3C: reads mesh part file `file` into 0x8006FEB0 and sets the part record up from its header:
// +6 = byte 1 & 0x80 (the byte is then cleared to its low 7 bits in the buffer), +0 = 1, +2 = vertices (byte 1),
// +1 = triangles (byte 2), +4 / +5 = byte 3's nibbles.
// - Buffers: with no pool (+48 = 0) and both counts above zero, one heap block of vertices * 16 +
//   (tris / 2 + 29) * 8 bytes: +16 / +20 its start (the vertices), +24 after the vertices (24 material
//   commands), +28 192 bytes on (the triangle list). Otherwise from the pool: +20 gfx_pool_take_vtx (vertices),
//   +28 gfx_pool_take_cmds(tris / 2 + 5), +24 gfx_pool_take_cmds(24), each when its count is above zero.
// - Then the vertices (mesh_verts_build), the triangle list (mesh_tris_build) and the material list
//   (material_dl_build_untextured), each when its count is above zero.
// No Mercy: mesh_part_load (0x8000C398). The single-block allocation is inlined here (No Mercy calls
// mesh_part_alloc); otherwise no difference found.
void mesh_part_load(u32 part, u16 file) {
    const u32 buf = 0x8006FEB0;  // mesh part file buffer (No Mercy A_MESH_BUF)
    u32 rd[4];
    file_read(rd, file, buf);
    mem_w8(part + 6, (u8)(mem_u8(buf + 1) & 0x80));
    mem_w8(buf + 1, (u8)(mem_u8(buf + 1) & 0x7F));
    mem_w8(part + 0, 1);
    mem_w8(part + 2, mem_u8(buf + 1));
    mem_w8(part + 1, mem_u8(buf + 2));
    mem_w8(part + 4, (u8)(mem_u8(buf + 3) >> 4));
    mem_w8(part + 5, (u8)(mem_u8(buf + 3) & 0xF));
    bool tris_done = false;
    bool take_vtx = false;
    if (mem_u32(part + 48) == 0) {
        s32 verts = mem_s8(part + 2);
        if (verts > 0) {
            s32 tris = mem_s8(part + 1);
            if (tris > 0) {
                s32 vbytes = verts << 4;
                u32 block = heap_alloc((u32)(vbytes + (tris / 2 + 29) * 8));
                mem_w32(part + 16, block);
                mem_w32(part + 20, block);
                mem_w32(part + 24, block + (u32)vbytes);
                mem_w32(part + 28, block + (u32)vbytes + 192);
                tris_done = true;  // straight to the builds
            } else {
                take_vtx = true;
            }
        }
    } else {
        take_vtx = true;
    }
    if (take_vtx) {
        s32 verts = mem_s8(part + 2);
        if (verts > 0)
            mem_w32(part + 20, gfx_pool_take_vtx(mem_u32(part + 48), (u16)verts));  // pool 0: heap
    }
    if (!tris_done) {
        s32 tris = mem_s8(part + 1);
        if (tris > 0) {
            mem_w32(part + 28, gfx_pool_take_cmds(mem_u32(part + 48), (u16)(tris / 2 + 5)));
            mem_w32(part + 24, gfx_pool_take_cmds(mem_u32(part + 48), 24));
        }
    }
    if (mem_s8(part + 2) > 0)
        mesh_verts_build(mem_u32(part + 20), buf);
    if (mem_s8(part + 1) > 0) {
        mesh_tris_build(part, buf);
        material_dl_build_untextured(part);
    }
}

// N64 0x8000C124: node_init(node, kind, x, y, z) and then clears the sprite / part record (the same stores as
// sprite_init, inlined in the original): bytes +0..+6, halves +8 / +10, words +12..+44.
// No Mercy: node_sprite_init (0x8000C548). No difference found (sprite_init is inlined here, the same stores).
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z) {
    node_init(node, kind, x, y, z);
    sprite_init(sprite);  // inlined in the original (0x8000C154-0x8000C198), identical to sprite_init 0x8000C0D8
}

// N64 0x8000C40C: when palettes are being turned grey (A_TLUT_GREYSCALE == 1), greys the colours of `n` 16-byte
// vertices at `p`: per vertex the colour bytes +12 / +13 / +14 (r, g, b, as s8) become (r + trunc(g x 0.7) +
// trunc(b x 0.4)) / 3, truncated, in all three.
// - Each step is stored as the asm does: g x 0.7 into +13 and read back as an s8, the sum x 1/3 into +12, then
//   +14 = b x 0.4, +13 = grey, +14 = grey (read back from +12 as a u8).
void vtx_greyscale(u32 p, s16 n) {
    if (mem_u16(A_TLUT_GREYSCALE) != 1)
        return;
    if (n == 0)
        return;
    u32 count = (u32)(s32)n;  // unsigned compare in the loop
    u32 c = p + 14;  // the vertex's +14 (b)
    for (u32 i = 0; i < count; i++, c += 16) {
        f64 g = (f64)mem_s8(c - 1) * 0.7;  // 0x8004AA00
        f64 b = (f64)mem_s8(c) * 0.4;      // 0x8004AA08
        s32 g_part = (s32)g;  // trunc.w.d
        s32 r = mem_s8(c - 2);
        mem_w8(c - 1, (u8)g_part);
        s32 g_back = mem_s8(c - 1);
        s32 b_part = (s32)b;  // trunc.w.d
        s32 sum = r + g_back + (s32)(s8)b_part;
        s32 grey = (s32)((f64)sum * 0.3333333333333333);  // 0x8004AA10, trunc.w.d
        mem_w8(c - 2, (u8)grey);
        u8 grey_back = mem_u8(c - 2);
        mem_w8(c, (u8)b_part);
        mem_w8(c - 1, (u8)grey);
        mem_w8(c, grey_back);
    }
}

// N64 0x8000C824: releases the two cached files a part holds (+32 and +36): each is looked up by its data pointer in
// the file cache list (head 0x8003FDB4; 12-byte records: +0 next, +4 data, +8 id, +10 use count), its use count
// goes down by one, and at 0 the record is unlinked and the data and the record are freed (the record's data
// pointer cleared first). The part's pointer is cleared in every case (found or not).
void texture_release_shared(u32 part) {
    for (u32 off = 32; off <= 36; off += 4) {
        u32 data = mem_u32(part + off);
        if (data == 0)
            continue;
        u32 prev = 0;
        u32 rec = mem_u32(0x8003FDB4);  // head of the file cache list (No Mercy's A_FILE_CACHE)
        while (rec != 0) {
            if (mem_u32(rec + 4) == data)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        }
        if (rec != 0) {
            u16 uses = (u16)(mem_u16(rec + 10) - 1);
            mem_w16(rec + 10, uses);
            if (uses == 0) {
                if (prev == 0)
                    mem_w32(0x8003FDB4, mem_u32(rec + 0));  // first record: the list head
                else
                    mem_w32(prev + 0, mem_u32(rec + 0));
                heap_free(mem_u32(rec + 4));
                mem_w32(rec + 4, 0);
                heap_free(rec);
            }
        }
        mem_w32(part + off, 0);
    }
}

// N64 0x80014284: stamps a mark into a render part's texture: `part` is the part record (+32 the texture: byte 0
// width - 1, byte 1 height - 1, u16 +2 the format word, texels from +8; +36 the palette), `mask` 64 words of 32 bits
// (a clear bit marks a texel), `colour` the colour the marked texels get.
// - Format word 256 (8-bit texels): palette entry 255 = colour; each clear mask bit (row r 0-63, bit b 0-31 from
//   the top) writes texel byte 255 at r x 32 + b.
// - Otherwise (4-bit texels): palette entry 15 = colour; marked texels get nibble 15:
//   - byte 0 x byte 1 < 2049: row r 0-63 at r x 16, bit b in byte b / 2 (even b the high nibble);
//   - byte 0 < 65: the mask's rows 0-63 go to the 16-byte runs (r ^ 1) and 127 - r (two runs make a 64-texel row),
//     each mirrored (byte 15 - b / 2 of the run), the high nibble for even b and the low nibble for odd b in both;
//   - else: mask rows in pairs (row 2 t + h, t 0-31, h 0-1): bytes (4 t + h) x 16 + b / 2 and its mirror
//     (3 + 4 t - h) x 16 + 15 - b / 2, opposite nibbles (even b: high in the first, low in the mirror).
// - Then, while palettes are turned grey (A_TLUT_GREYSCALE == 1), the one palette entry written is greyed.
void texture_stamp_mask(u32 part, u32 mask, u16 colour) {
    u32 tex = mem_u32(part + 32);
    u32 texels = tex + 8;
    s32 entry;  // the palette entry written (s1)
    if (mem_u16(tex + 2) == 256) {
        entry = 255;
        mem_w16(mem_u32(part + 36) + 510, colour);
        for (u32 row = 0; row < 64; row++) {
            u32 bit = 0x80000000u;
            for (u32 b = 0; b < 32; b++) {
                if ((mem_u32(mask) & bit) == 0)
                    mem_w8(texels + row * 32 + b, 255);
                bit >>= 1;
            }
            mask += 4;
        }
    } else {
        mem_w16(mem_u32(part + 36) + 30, colour);
        u32 width = mem_u8(tex + 0);   // width - 1
        u32 height = mem_u8(tex + 1);  // height - 1
        entry = 15;
        if ((s32)(width * height) >= 2049) {
            if (width >= 65) {
                u32 t7 = 3;  // 3 + 4 x pair: the mirror row base (t6)
                for (u32 pair = 0; pair < 32; pair++) {
                    for (u32 half = 0; half < 2; half++) {
                        u32 bit = 0x80000000u;
                        u32 word = mask + (pair * 2 + half) * 4;
                        u32 fwd = (pair * 4 + half) << 4;
                        u32 mir = ((t7 - half) << 4) + 15;
                        for (u32 b = 0; b < 32; b++) {
                            if ((mem_u32(word) & bit) == 0) {
                                u32 byte = b >> 1;
                                u32 p = texels + fwd + byte;
                                u32 q = texels + mir - byte;
                                if ((b & 1) == 0) {
                                    mem_w8(p, mem_u8(p) | 0xF0);
                                    mem_w8(q, mem_u8(q) | 0x0F);
                                } else {
                                    mem_w8(p, mem_u8(p) | 0x0F);
                                    mem_w8(q, mem_u8(q) | 0xF0);
                                }
                            }
                            bit >>= 1;
                        }
                    }
                    t7 += 4;
                }
            } else {
                for (u32 row = 0; row < 64; row++) {
                    u32 bit = 0x80000000u;
                    u32 a = ((row ^ 1) << 4) + 15;
                    u32 m = ((127 - row) << 4) + 15;
                    for (u32 b = 0; b < 32; b++) {
                        if ((mem_u32(mask) & bit) == 0) {
                            u32 byte = b >> 1;
                            u32 p = texels + a - byte;
                            u32 q = texels + m - byte;
                            if ((b & 1) == 0) {
                                mem_w8(p, mem_u8(p) | 0xF0);
                                mem_w8(q, mem_u8(q) | 0xF0);
                            } else {
                                mem_w8(p, mem_u8(p) | 0x0F);
                                mem_w8(q, mem_u8(q) | 0x0F);
                            }
                        }
                        bit >>= 1;
                    }
                    mask += 4;
                }
            }
        } else {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                for (u32 b = 0; b < 32; b++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        u32 p = texels + (row << 4) + (b >> 1);
                        if ((b & 1) == 0)
                            mem_w8(p, mem_u8(p) | 0xF0);
                        else
                            mem_w8(p, mem_u8(p) | 0x0F);
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part + 36) + (u32)(entry * 2), 1);
}
}  // namespace vpw2
