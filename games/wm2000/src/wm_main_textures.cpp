// wm_main_textures.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_textures.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// One triangle index word of a G_TRI1 / G_TRI2 command: (i0*2) << 16 | (i1*2) << 8 | i2*2, each byte-wrapped.
// Static helper (no N64 address of its own; No Mercy's file keeps it in its anonymous namespace too).
static u32 tri_word(u8 i0, u8 i1, u8 i2) {
    return ((u32)((i0 << 1) & 0xFF) << 16) | ((u32)(i1 << 9) & 0xFE00) | (u32)((i2 << 1) & 0xFF);
}

// mesh_tris_build / mesh_tris_build_b (the two are the same machine code but for where the list pointer is read):
// writes the triangle display list at `dl` for the mesh file at `mesh`, using rec's counts (+1 triangles s8,
// +2 vertices s8):
//   gSPClearGeometryMode(G_CULL_BOTH)  D9FFF9FF 00000000
//   gSPSetGeometryMode(G_CULL_BACK)    D9FFFFFF 00000400
//   G_TRI2 (06) per pair of 3-byte triangles after the 8-byte header and the 8-byte vertices,
//   G_TRI1 (05) for an odd last one, G_RDPPIPESYNC (E7), G_ENDDL (DF).
// The pair loop is entered only when tris - 1 != 0 and runs while i < tris - 1 (unsigned compare).
// Static helper (no N64 address of its own; No Mercy keeps it as tris_dl_write in its anonymous namespace).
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

// N64 0x8000B1F4: a mesh part's triangle display list (at part +28): culling set to back faces, G_TRI2 per pair
// of triangles, a G_TRI1 for an odd one, pipe sync, end (tris_dl_write). `mesh` is the part file: an 8-byte
// header, 8 bytes per vertex, then 3-byte triangles (vertex indices).
// No Mercy: mesh_tris_build (0x8000BEB0). No difference found.
void mesh_tris_build(u32 part, u32 mesh) {
    tris_dl_write(part, mem_u32(part + 28), mesh);
}

// N64 0x8000B370: mesh_tris_build with the list pointer read from rec +8 instead of +28 (the counts are still
// rec +1 / +2).
// No Mercy: mesh_tris_build_b (0x8000C02C). No difference found.
void mesh_tris_build_b(u32 rec, u32 mesh) {
    tris_dl_write(rec, mem_u32(rec + 8), mesh);
}

// N64 0x8000B4EC: builds 16-byte F3DEX2 vertices at `vtx` from the mesh file at `mesh`.
// Header: byte 0 bit 7 = "wide texture coordinates, fixed colour"; bits 6-0 + 1 = scale. Byte 1 & 0x7F = count.
// Bytes 4 / 5 / 6 (s8) * 16 = x / y / z offsets. Byte 7: high nibble added to s, low nibble << 4 to t.
// Each 8-byte entry (from +8): x, y, z (s8) -> (c + offset) * scale; flag 0. Then either
//   s = (byte3 + hi) * 32 + 8, t = (byte4 + lo << 4) * 32 + 8, colour bytes 5 / 6 / 7      (bit 7 clear), or
//   s = u16 bytes 4-5 * 32 + 8, t = u16 bytes 6-7 * 32 + 8, colour 127 / 127 / 127          (bit 7 set);
// alpha 255.
// No Mercy: mesh_verts_build (0x8000C1A8). The fixed colour of the wide-coordinate form is 127 here (No Mercy 200).
void mesh_verts_build(u32 vtx, u32 mesh) {
    u32 t0 = vtx;
    u32 e = mesh + 8;  // t2
    u8 h7 = mem_u8(mesh + 7);
    s32 t_add = (s32)((u32)(h7 << 4) & 0xF0);  // t9
    s32 s_add = (s32)(h7 & 0xF0);              // t7
    u8 h0 = mem_u8(mesh + 0);
    u32 count = mem_u8(mesh + 1) & 0x7F;       // t4 (and with -129)
    u32 wide = h0 & 0x80;                      // t8
    s32 scale = (s32)(h0 & 0x7F) + 1;          // t1
    s32 xo = (s32)mem_s8(mesh + 4) * 16;       // sll 24, sra 20
    s32 yo = (s32)mem_s8(mesh + 5) * 16;
    s32 zo = (s32)mem_s8(mesh + 6) * 16;
    if (count == 0)
        return;
    u32 i = 0;  // a3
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

// N64 0x8000B658: one heap block for a mesh part: verts * 16 bytes of vertices, then (tris / 2 + cmds + 5) * 8
// bytes of commands. +16 / +20 = the block (the vertices), +24 = +20 + verts * 16 (the material
// list, room for `cmds` commands), +28 = +24 + cmds * 8 (the triangle list). The three counts are taken as s16.
// No Mercy: mesh_part_alloc (0x8000C314). No difference found.
void mesh_part_alloc(u32 sprite, s32 verts, s32 a2, s32 a3) {
    s32 vbytes = (s32)(s16)verts * 16;  // s1 (sll 16, sra 12)
    s32 tris = (s16)a2;                 // a0 (sll 16, sra 16)
    s32 cmds = (s16)a3;                 // s0
    u32 p = heap_alloc((u32)(vbytes + (tris / 2 + (cmds + 5)) * 8));
    mem_w32(sprite + 16, p);  // the block
    mem_w32(sprite + 20, p);  // vertices
    p += (u32)vbytes;
    mem_w32(sprite + 24, p);  // material list
    p += (u32)(cmds * 8);
    mem_w32(sprite + 28, p);  // triangle list
}

// N64 0x8000B878: clears a sprite / part record: bytes 0-6, halves 8 / 10, words 12-44 (48 bytes; byte 7 is left).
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

// N64 0x8000B94C: loads mesh part `file` into `part` with pool `pool` (part +48; mesh_part_load) and hangs it on
// `node`: node +26 = the part's flag byte (+6), +12 = its vertices (+20), node_attach_display(node, vertex count).
// The node's display record (+20): +0 = 1, +48 = vertices, +44 / +46 = part bytes 2 / 3 (s8), +52 = the
// material list (+24), or if that is 0 the triangle list (+28) when that is not 0. Then
// draw_list_add_unique(node) and node +0 / +4 / +8 = w0 / w1 / w2.
// No Mercy: node_setup_part (0x8000C58C). No difference found.
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2) {
    mem_w32(part + 48, pool);
    mesh_part_load(part, (u16)file);  // the caller sign-extends; mesh_part_load masks to 16 bits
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

// N64 0x8000BBAC: loads texture file `a1` into the sprite's texture buffer (+32) and palette file `a2` into its
// palette buffer (+36), each skipped when its id (low 16 bits) is 0, then builds the texture display list
// (material_dl_build(node, 0)).
// - texture: a buffer exists and its capacity (+12) is not below the file's unpacked size (unsigned compare):
//   reused. Otherwise freed (+32 is not cleared) and a new one of max(size, 2056) bytes allocated (+12 = that).
// - palette: a buffer exists and the file is at most 32 bytes: reused. Otherwise freed (+36 not cleared) and a new
//   one of max(size, 32) bytes allocated. Greyed (tlut_greyscale, 0x8000BA34, over size / 2 colours) when
//   A_TLUT_GREYSCALE is 1.
// No Mercy: texture_load (0x8000C8CC). Calls material_dl_build(node, 0) at the end (No Mercy's texture_load_bind,
// 0x8000CA18, does that around its texture_load); the capacity test is unsigned (No Mercy signed); the freed
// pointers are not zeroed before the new heap_alloc (No Mercy zeroes them).
void texture_load_bind(u32 node, s32 a1, s32 a2) {
    u32 rd[4];  // sp+48: file_read's record (both reads)
    if ((u16)a1 != 0) {
        u32 info[4];  // sp+16: file_lookup's record, +8 the unpacked size
        file_lookup(info, (u16)a1);
        bool reuse = false;
        u32 p = mem_u32(node + 32);
        if (p != 0) {
            if (!(mem_u32(node + 12) < info[2]))  // sltu
                reuse = true;
            else
                heap_free(p);  // heap_free
        }
        if (!reuse) {
            if ((s32)info[2] < 2056)
                info[2] = 2056;
            mem_w32(node + 32, heap_alloc(info[2]));
            mem_w32(node + 12, info[2]);
        }
        file_read(rd, (u16)a1, mem_u32(node + 32));
    }
    if ((u16)a2 != 0) {
        u32 info[4];  // sp+32: file_lookup's record, +8 the unpacked size
        file_lookup(info, (u16)a2);
        bool reuse = false;
        u32 p = mem_u32(node + 36);
        if (p != 0) {
            if ((s32)info[2] < 33)
                reuse = true;
            else
                heap_free(p);  // heap_free
        }
        if (!reuse) {
            if ((s32)info[2] < 32)
                info[2] = 32;
            mem_w32(node + 36, heap_alloc(info[2]));
        }
        file_read(rd, (u16)a2, mem_u32(node + 36));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(node + 36), (u16)((s32)info[2] / 2));  // tlut_greyscale
    }
    material_dl_build(node, 0);
}

// Finds archive file `id` in the ref-counted file cache (list head 0x800413A4, No Mercy's 0x80047EB4; 12-byte
// records: +0 next, +4 data, +8 id u16, +10 count u16), or appends a record and reads the file into a new heap
// buffer (count 0; no greyscale pass). The count goes up by one; returns the data.
// Static helper (no N64 address of its own): texture_load_bind_shared (0x8000BCFC) has this code inline twice, the same
// instructions both times; it is No Mercy's file_load (0x8000BD18).
static u32 file_cache_ref(u16 id) {
    u32 rec = mem_u32(0x800413A4);  // file cache list head (No Mercy A_FILE_CACHE)
    u32 prev = 0;
    if (rec != 0) {
        do {
            if (mem_u16(rec + 8) == id)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        } while (rec != 0);
    }
    if (rec == 0) {
        rec = heap_alloc(12);
        if (prev == 0)
            mem_w32(0x800413A4, rec);  // file cache list head
        else
            mem_w32(prev + 0, rec);
        mem_w32(rec + 0, 0);
        u32 info[4];  // sp+16: file_lookup's record, +8 the unpacked size
        u32 rd[4];    // sp+32: file_read's record
        file_lookup(info, id);
        u32 data = heap_alloc(info[2]);
        mem_w32(rec + 4, data);
        file_read(rd, id, data);
        mem_w16(rec + 8, id);
        mem_w16(rec + 10, 0);
    }
    mem_w16(rec + 10, (u16)(mem_u16(rec + 10) + 1));
    return mem_u32(rec + 4);
}

// N64 0x8000BCFC: binds shared, ref-counted texture data to a sprite / part: +32 = the cached data of file `tex`,
// +36 = that of palette file `pal` (each found in or added to the file cache at 0x800413A4, its count up by one),
// then material_dl_build(part, 0). Despite its name this is No Mercy's texture_load_bind_shared, with the cache
// lookup (No Mercy's file_load / palette_load) inlined.
// No Mercy: palette_load (0x8000BC10). Mis-paired: the matching function is texture_load_bind_shared (0x8000CA58).
// Against that one: the two cache lookups are inline, and the palette is not greyed when A_TLUT_GREYSCALE is 1
// (No Mercy's palette_load greys a newly read palette).
void texture_load_bind_shared(u32 part, s32 tex, s32 pal) {
    u32 t = file_cache_ref((u16)tex);
    mem_w32(part + 32, t);
    u32 p = file_cache_ref((u16)pal);
    mem_w32(part + 36, p);
    material_dl_build(part, 0);
}

// N64 0x8000BFE8: stamps a layer (texture file `tex`, palette file `pal`, both read into temporary heap buffers)
// onto a slot's CI8 texture and palette (the face / body paint and blood layers on a wrestler's textures).
// - Nothing happens unless the slot texture's header byte 2 (+32 -> +2) is 1 and both ids are non-zero. That
//   header byte is read before the id checks.
// - Nothing is written unless the layer's width (1 << header byte 6) equals the slot's (+8, s16) and the slot's
//   height (+10) is at least `yoff`; the buffers are freed either way.
// - rows: `row` (0 when its low byte is negative), low byte non-zero: max(0, slot height - row), both images
//   from row `row`; zero: min(layer height, slot height - |yoff|) (unsigned compare), the slot from row yoff
//   (yoff >= 0) or the layer from row -yoff (yoff < 0).
// - layer header byte 2 not 1 (CI4): each nibble n (clamped to count - 1) whose layer colour is not 0 writes
//   n + band to the slot pixel. Byte 2 == 1 (CI8, one byte a pixel): the same per byte.
// - the layer's colours are copied over the slot palette from index `band`: min((count * 2) & 0xFF or the palette
//   file's size, 512 - band * 2) bytes, then greyed (tlut_greyscale) when A_TLUT_GREYSCALE is 1.
// No Mercy: texture_stamp_layer (0x8000CAF8). Adds the slot-texture header byte 2 == 1 gate and a second path for
// a CI8 layer (header byte 2 == 1); the width test compares the full 1 << n with the sign-extended slot width (No
// Mercy compares (s16)); the layer-height clamp compares unsigned (No Mercy signed (s16)); the row offset uses
// width >> 1 (No Mercy (s16)w / 2).
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s32 row) {
    s32 rowc = ((s8)row >= 0) ? row : 0;  // s4 / fp: row, 0 when its low byte (lb sp+203) is negative
    u8 slot_kind = mem_u8(mem_u32(slot + 32) + 2);  // read before the id checks, even with no texture at +32
    if (!(slot_kind == 1 && tex != 0))
        return;
    if (pal == 0)
        return;
    u32 info[4];    // sp+16: file_lookup's record (both lookups), +8 the unpacked size
    u32 rd_tex[4];  // sp+32
    u32 rd_pal[4];  // sp+48
    file_lookup(info, tex);
    u32 layer = heap_alloc(info[2]);  // s3: the layer texture file (8-byte header, then pixels)
    file_read(rd_tex, tex, layer);
    file_lookup(info, pal);
    u32 lpal = heap_alloc(info[2]);  // s0: the layer palette (RGBA5551)
    file_read(rd_pal, pal, lpal);
    u32 w = 1u << (mem_u8(layer + 6) & 31);  // t1
    u32 h = 1u << (mem_u8(layer + 7) & 31);  // a2
    if (w == (u32)(s32)mem_s16(slot + 8)) {
        s32 sh = mem_s16(slot + 10);  // a0: slot height
        if (!(sh < (s32)yoff)) {
            s8 row8 = (s8)rowc;
            s32 rows;  // t0 (used as s16)
            if (row8 != 0) {
                s32 v = sh - (s32)row8;
                rows = ((s16)v >= 0) ? v : 0;
            } else {
                s32 ay = yoff < 0 ? -(s32)yoff : (s32)yoff;
                s32 v = sh - ay;
                rows = v;
                if (h < (u32)(s32)(s16)v)  // sltu
                    rows = (s32)h;
            }
            u32 dst = mem_u32(slot + 32) + 8;  // a1: slot pixels (CI8, w bytes a row)
            u32 src = layer + 8;               // a2: layer pixels
            s32 last = (s32)count - 1;         // t2 (the compare) and t0 (the clamp value): the same
            if (mem_u8(layer + 2) != 1) {
                // CI4 layer: w / 2 bytes a row, two pixels a byte (high nibble first).
                if (row8 != 0) {
                    src += (u32)(s32)row8 * (w >> 1);
                    dst += (u32)(s32)row8 * w;
                } else if (yoff >= 0) {
                    dst += (u32)(s32)yoff * w;
                } else {
                    src -= (u32)(s32)yoff * (w >> 1);
                }
                if ((s16)rows != 0) {
                    u32 nrows = (u32)(s32)(s16)rows;  // t4
                    u32 half = w >> 1;                // t5 / t3
                    u32 r = 0;                        // a3
                    do {
                        if (half != 0) {
                            u32 x = 0;  // a0
                            do {
                                s32 n = mem_u8(src) >> 4;
                                if (last < n)
                                    n = last;
                                if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                    mem_w8(dst, (u8)(n + band));
                                n = mem_u8(src) & 0xF;
                                dst += 1;
                                if (last < n)
                                    n = last;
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
                // CI8 layer: w bytes a row, one pixel a byte.
                if (row8 != 0) {
                    u32 o = (u32)(s32)row8 * w;
                    src += o;
                    dst += o;
                } else if (yoff >= 0) {
                    dst += (u32)(s32)yoff * w;
                } else {
                    src -= (u32)(s32)yoff * w;
                }
                if ((s16)rows != 0) {
                    u32 nrows = (u32)(s32)(s16)rows;  // t3
                    u32 r = 0;                        // a3
                    do {
                        if (w != 0) {
                            u32 x = 0;  // a0
                            do {
                                s32 n = mem_u8(src);
                                if (last < n)
                                    n = last;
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
            s32 psize = (s32)info[2];      // the palette file's unpacked size (the second lookup)
            if (psize < (s32)(nbytes & 0xFF))
                nbytes = (u32)psize;
            u32 d = mem_u32(slot + 36) + off;  // a1
            s32 room = 512 - (s32)off;         // v1
            s32 cnt = room;                    // t0
            if ((s32)(nbytes & 0xFF) < room)
                cnt = (s32)(nbytes & 0xFF);
            if ((s16)cnt != 0) {
                u32 i = 0;
                u32 lim = (u32)(s32)(s16)cnt;
                do {
                    mem_w8(d, mem_u8(s));
                    s += 1;
                    i++;
                    d += 1;
                } while (i < lim);
            }
            d = mem_u32(slot + 36) + (u32)band * 2;
            if (mem_u16(A_TLUT_GREYSCALE) == 1)
                tlut_greyscale(d, (u16)((s32)(s16)cnt / 2));  // tlut_greyscale
        }
    }
    heap_free(lpal);   // heap_free
    heap_free(layer);  // heap_free
}

// N64 0x8000B6DC: reads mesh part file `file` into 0x8005AAE0 and sets the part record up from its header: +6 =
// byte 1 & 0x80 (the byte is then cleared to its low 7 bits in the buffer), +0 = 1, +2 = vertices (byte 1), +1 =
// triangles (byte 2), +4 / +5 = byte 3's nibbles. Buffers: with no pool (+48 = 0) and both counts above zero, one
// heap block of verts x 16 + (tris / 2 + 29) x 8 bytes: the vertices (+16 and +20), then 24 commands (+24), then the
// triangle commands (+28); otherwise each from the pool (gfx_pool_take_vtx for the vertices, gfx_pool_take_cmds for
// tris / 2 + 5 triangle and 24 material commands). Then the vertices (mesh_verts_build), the triangle list
// (mesh_tris_build) and the material list (material_dl_build_untextured), each when its count is above zero.
// No Mercy: mesh_part_load (0x8000C398). The one-block allocation is inline here (No Mercy calls mesh_part_alloc
// with 24 commands); the buffer is 0x8005AAE0.
void mesh_part_load(u32 part, u16 file) {
    u32 rd[4];
    file_read(rd, file, 0x8005AAE0);  // 0x8005AAE0: the mesh file buffer (No Mercy A_MESH_BUF)
    mem_w8(part + 6, (u8)(mem_u8(0x8005AAE0 + 1) & 0x80));
    mem_w8(0x8005AAE0 + 1, (u8)(mem_u8(0x8005AAE0 + 1) & 0x7F));
    mem_w8(part + 0, 1);
    mem_w8(part + 2, mem_u8(0x8005AAE0 + 1));
    mem_w8(part + 1, mem_u8(0x8005AAE0 + 2));
    mem_w8(part + 4, (u8)(mem_u8(0x8005AAE0 + 3) >> 4));
    mem_w8(part + 5, (u8)(mem_u8(0x8005AAE0 + 3) & 0xF));
    bool one_block = false;
    if (mem_u32(part + 48) == 0) {
        s32 verts = mem_s8(part + 2);
        if (verts > 0) {
            s32 tris = mem_s8(part + 1);
            if (tris > 0) {
                u32 vbytes = (u32)verts << 4;
                s32 half = (s32)(s16)tris / 2;
                u32 blk = heap_alloc(vbytes + (u32)((half + 29) << 3));
                mem_w32(part + 16, blk);
                mem_w32(part + 20, blk);
                mem_w32(part + 24, blk + vbytes);
                mem_w32(part + 28, blk + vbytes + 192);
                one_block = true;
            } else {
                mem_w32(part + 20, gfx_pool_take_vtx(mem_u32(part + 48), (u16)verts));  // pool 0
            }
        }
    } else {
        s32 verts = mem_s8(part + 2);
        if (verts > 0)
            mem_w32(part + 20, gfx_pool_take_vtx(mem_u32(part + 48), (u16)verts));
    }
    if (!one_block) {
        s32 tris = mem_s8(part + 1);
        if (tris > 0) {
            mem_w32(part + 28, gfx_pool_take_cmds(mem_u32(part + 48), (u16)((u32)(tris / 2) + 5)));
            mem_w32(part + 24, gfx_pool_take_cmds(mem_u32(part + 48), 24));
        }
    }
    if (mem_s8(part + 2) > 0)
        mesh_verts_build(mem_u32(part + 20), 0x8005AAE0);
    if (mem_s8(part + 1) > 0) {
        mesh_tris_build(part, 0x8005AAE0);
        material_dl_build_untextured(part);
    }
}

// N64 0x8000B8C4: node_init(node, kind, x, y, z), then the sprite / part record cleared: bytes +0..+6, halfwords
// +8 / +10, words +12..+44.
// No Mercy: node_sprite_init (0x8000C548). The sprite clear is inline here (No Mercy calls sprite_init).
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z) {
    node_init(node, (s32)kind, x, y, z);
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

// N64 0x8000BA34: turns `count` RGBA5551 colours at `tlut` grey, in doubles (constants 0x8004AC30-0x8004AC48):
// g' = (u16)(g * 0.7), b' = (u16)(b * 0.4), grey = (u32)((r + g' + b') * (1/3)); the colour becomes grey in all
// three channels, alpha bit kept. Each double -> unsigned conversion is the compiler's (trunc.w.d, or for values
// at or above 2^31 trunc of value - 2^31 with bit 31 set).
// No Mercy: tlut_greyscale (0x8000C674). No difference found (constants at 0x8004AC30 here).
void tlut_greyscale(u32 tlut, u16 count) {
    u32 p = tlut;
    for (u32 i = 0; i < (u32)count; i++) {
        const u32 c = mem_u16(p);
        const u32 r = c >> 11;
        const u32 g = (c >> 6) & 0x1F;
        const u32 b = (c >> 1) & 0x1F;
        const u32 a = c & 1;
        // g * 0.7 (0x8004AC30)
        const f64 gd = (f64)(s32)g * 0.7;
        const u32 g2 = (2147483648.0 <= gd) ? ((u32)(s32)(gd - 2147483648.0) | 0x80000000u) : (u32)(s32)gd;
        // b * 0.4 (0x8004AC40)
        const f64 bd = (f64)(s32)(b & 0xFFFF) * 0.4;
        const u32 b2 = (2147483648.0 <= bd) ? ((u32)(s32)(bd - 2147483648.0) | 0x80000000u) : (u32)(s32)bd;
        const u32 sum = r + (g2 & 0xFFFF) + (b2 & 0xFFFF);
        // (r + g' + b') * 1/3 (0x8004AC48)
        const f64 sd = (f64)(s32)sum * 0.3333333333333333;
        const u32 grey = (2147483648.0 <= sd) ? ((u32)(s32)(sd - 2147483648.0) | 0x80000000u) : (u32)(s32)sd;
        mem_w16(p, (u16)(a | (grey << 11) | (grey << 6) | (grey << 1)));
        p += 2;
    }
}

// N64 0x8000BEA8: drops the part's shared texture (+32) and palette (+36) references and zeroes each pointer. The
// file cache release is inline: the cache list (head 0x800413A4; record +0 next, +4 data, +10 u16 refs) is walked
// for the data; when found its refs go down one, and at zero the record is unlinked and its data and then the
// record itself are heap-freed. The pointer is zeroed whether or not the data was found.
// No Mercy: texture_release_shared (0x8000CAA8). file_release (No Mercy 0x8000BDF0) is inline here, and the record's
// data word (+4) is not zeroed between the two frees (No Mercy's file_release zeroes it).
void texture_release_shared(u32 part) {
    for (u32 off = 32; off <= 36; off += 4) {  // +32 the texture, then +36 the palette
        const u32 data = mem_u32(part + off);
        if (data == 0)
            continue;
        u32 prev = 0;
        u32 rec = mem_u32(0x800413A4);  // file cache list head (No Mercy A_FILE_CACHE)
        while (rec != 0) {
            if (mem_u32(rec + 4) == data)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        }
        if (rec != 0) {
            const u16 refs = (u16)(mem_u16(rec + 10) - 1);
            mem_w16(rec + 10, refs);
            if (refs == 0) {
                if (prev == 0)
                    mem_w32(0x800413A4, mem_u32(rec + 0));
                else
                    mem_w32(prev + 0, mem_u32(rec + 0));
                heap_free(mem_u32(rec + 4));  // heap free: the cached data
                heap_free(rec);               // heap free: the cache record
            }
        }
        mem_w32(part + off, 0);
    }
}

// N64 0x80013F3C: stamps a 32 x 64 one-bit mask (64 words, bit 31 first; a clear bit stamps) into a part
// record's texture (+32: header +0 width byte, +1 height byte, +2 palette size, pixels from +8) as its last palette
// entry, which is set to `colour` (5551). By the texture's format:
// - palette size 256 (8-bit): palette entry 255; byte (row x 32 + bit) = 255;
// - else (4-bit), palette entry 15:
//   - width x height <= 2048: nibble (row x 32 + bit) |= 0xF (high nibble for even bits);
//   - width <= 64: the mask is mirrored into two rows, (row ^ 1) and (127 - row), read backwards from their byte
//     15: even bits set the high nibble of both, odd bits the low nibble of both;
//   - wider: mask word 2 x r + h (r 0-31, h 0-1) goes forwards into row 4r + h (nibble high for even bits) and
//     backwards from byte 15 of row 4r + 3 - h (the other nibble).
// Then, under the greyscale HUD flag, the palette's last entry is greyed (tlut_greyscale on that one entry).
void texture_mask_stamp(u32 part, u32 mask, u16 colour) {
    const u32 tex = mem_u32(part + 32);  // s0: the texture header
    const u32 pix = tex + 8;             // t2: the pixels
    if (mem_u16(tex + 2) == 256) {
        mem_w16(mem_u32(part + 36) + 510, colour);  // palette entry 255
        for (u32 row = 0; row < 64; row++) {
            u32 bit = 0x80000000u;
            for (u32 x = 0; x < 32; x++) {
                if ((mem_u32(mask) & bit) == 0)
                    mem_w8(pix + row * 32 + x, 255);
                bit >>= 1;
            }
            mask += 4;
        }
    } else {
        mem_w16(mem_u32(part + 36) + 30, colour);  // palette entry 15
        const s32 w = mem_u8(tex + 0);
        const s32 h = mem_u8(tex + 1);
        if (w * h < 2049) {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                for (u32 x = 0; x < 32; x++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        const u32 a = pix + row * 16 + (x >> 1);
                        if ((x & 1) == 0)
                            mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                        else
                            mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        } else if ((u32)w < 65) {
            for (u32 row = 0; row < 64; row++) {
                u32 bit = 0x80000000u;
                const u32 end_a = ((row ^ 1) << 4) + 15;    // t3
                const u32 end_b = ((127 - row) << 4) + 15;  // t0
                for (u32 x = 0; x < 32; x++) {
                    if ((mem_u32(mask) & bit) == 0) {
                        const u32 half = x >> 1;
                        const u32 a = pix + end_a - half;
                        const u32 b = pix + end_b - half;
                        if ((x & 1) == 0) {
                            mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                            mem_w8(b, (u8)(mem_u8(b) | 0xF0));
                        } else {
                            mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                            mem_w8(b, (u8)(mem_u8(b) | 0x0F));
                        }
                    }
                    bit >>= 1;
                }
                mask += 4;
            }
        } else {
            u32 back_row = 3;  // t6: 4r + 3
            for (u32 r = 0; r < 32; r++) {
                for (u32 hh = 0; hh < 2; hh++) {
                    u32 bit = 0x80000000u;
                    const u32 word = mask + (r * 2 + hh) * 4;   // t5
                    const u32 fwd = (r * 4 + hh) << 4;          // t4
                    const u32 back = ((back_row - hh) << 4) + 15;  // t3
                    for (u32 x = 0; x < 32; x++) {
                        if ((mem_u32(word) & bit) == 0) {
                            const u32 half = x >> 1;
                            const u32 a = pix + fwd + half;
                            const u32 b = pix + back - half;
                            if ((x & 1) == 0) {
                                mem_w8(a, (u8)(mem_u8(a) | 0xF0));
                                mem_w8(b, (u8)(mem_u8(b) | 0x0F));
                            } else {
                                mem_w8(a, (u8)(mem_u8(a) | 0x0F));
                                mem_w8(b, (u8)(mem_u8(b) | 0xF0));
                            }
                        }
                        bit >>= 1;
                    }
                }
                back_row += 4;
            }
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part + 36) + 2u * mem_u16(tex + 2) - 2, 1);  // the last palette entry
}
}  // namespace wm2000
