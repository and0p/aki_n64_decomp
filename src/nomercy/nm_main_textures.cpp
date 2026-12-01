// Main segment 0x8000BC10-0x8000CEEC: the ref-counted file cache (file_load / palette_load / file_release), mesh
// part loading (F3DEX2 vertices and triangle display lists), sprite texture and palette loading, the greyscale
// colour pass gated by 0x80047EB0, and the CI4 layer stamp used for blood marks. Static port, not yet run against a
// recording.
#include "nm_main_textures.h"
#include "nm_main_anim_setup.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"

namespace nm {

namespace {

enum : u32 {
    A_FILE_CACHE = 0x80047EB4,  // u32: head of the file cache list (12-byte records, FC_* below)
    A_GREYSCALE = 0x80047EB0,   // u16: 1 = palettes and vertex colours are turned grey as they load (tlut_greyscale /
                                // vtx_greyscale). The HUD set-up zeroes it while it loads (nm_hud_bars.cpp), so the
                                // HUD keeps its colours; what sets it to 1 is not known (a guess: a black-and-white
                                // presentation mode).
    A_MESH_BUF = 0x800698F0,    // the fixed buffer every mesh part file is read into
};

// A file cache record (heap_alloc(12)), linked from A_FILE_CACHE.
enum : u32 {
    FC_NEXT = 0,   // u32: next record, 0 last
    FC_DATA = 4,   // u32: the file's data (heap)
    FC_ID = 8,     // u16: archive file id
    FC_REFS = 10,  // u16: reference count
};

// A mesh part record (dl_alloc / mesh_part_load / node_setup_part).
enum : u32 {
    MP_LOADED = 0,  // u8: set to 1 by mesh_part_load
    MP_TRIS = 1,    // s8: triangle count (mesh header byte 2)
    MP_VERTS = 2,   // s8: vertex count (mesh header byte 1, bit 7 cleared)
    MP_3 = 3,       // s8: copied to the display record +46 (not written here)
    MP_4 = 4,       // u8: mesh header byte 3, high nibble
    MP_5 = 5,       // u8: mesh header byte 3, low nibble
    MP_FLAG = 6,    // u8: mesh header byte 1 bit 7 (0x80 or 0)
    MP_BASE = 16,   // u32: dl_alloc's single allocation
    MP_VTX = 20,    // u32: vertex buffer (16-byte Vtx)
    MP_DL_VTX = 24, // u32: vertex-load command list (24 commands; material_dl_build_untextured)
    MP_DL_TRI = 28, // u32: triangle command list (mesh_tris_build)
    MP_POOL = 48,   // u32: vertex / command pool (0: heap)
};

// A sprite record (sprite_init zeroes 48 bytes; the callers' slots are 52 bytes).
enum : u32 {
    SP_W = 8,         // s16: texture width (material_dl_build)
    SP_H = 10,        // s16: texture height
    SP_TEX_CAP = 12,  // s32: bytes allocated for the texture (texture_load)
    SP_TEX = 32,      // u32: texture file data (8-byte header, then pixels)
    SP_PAL = 36,      // u32: palette (RGBA5551 words)
};

// The compiler's double-to-unsigned conversion (tlut_greyscale): trunc.w.d, or for d >= 2^31
// trunc.w.d(d - 2^31) | 0x80000000.
u32 dbl_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// Finds file `id` in the cache, or adds a record and reads the file into a new heap buffer (palette: and greys it
// when A_GREYSCALE is 1). The record's count goes up by one; returns its data.
u32 file_cache_get(u16 id, bool palette) {
    u32 rec = mem_u32(A_FILE_CACHE);  // s1
    u32 prev = 0;                     // s0
    if (rec != 0) {
        do {
            if (mem_u16(rec + FC_ID) == id)
                break;
            prev = rec;
            rec = mem_u32(rec + FC_NEXT);
        } while (rec != 0);
    }
    if (rec == 0) {
        rec = heap_alloc(12);
        if (prev == 0)
            mem_w32(A_FILE_CACHE, rec);
        else
            mem_w32(prev + FC_NEXT, rec);
        mem_w32(rec + FC_NEXT, 0);
        u32 info[4];
        u32 rd[4];
        file_lookup(info, id);
        u32 data = heap_alloc(info[2]);
        mem_w32(rec + FC_DATA, data);
        file_read(rd, id, data);
        if (palette && mem_u16(A_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(rec + FC_DATA), (u16)((s32)info[2] / 2));
        mem_w16(rec + FC_ID, id);
        mem_w16(rec + FC_REFS, 0);
    }
    mem_w16(rec + FC_REFS, (u16)(mem_u16(rec + FC_REFS) + 1));
    return mem_u32(rec + FC_DATA);
}

// One triangle index pair word of a G_TRI1 / G_TRI2 command: (i0*2) << 16 | (i1*2) << 8 | i2*2, each byte-wrapped.
u32 tri_word(u8 i0, u8 i1, u8 i2) {
    return ((u32)((i0 << 1) & 0xFF) << 16) | ((u32)(i1 << 9) & 0xFE00) | (u32)((i2 << 1) & 0xFF);
}

// mesh_tris_build / mesh_tris_build_b: writes the triangle display list at `dl` for the mesh data at `mesh`, using
// rec's counts (+1 triangles, +2 vertices):
//   gSPClearGeometryMode(G_CULL_BOTH)  D9FFF9FF 00000000
//   gSPSetGeometryMode(G_CULL_BACK)    D9FFFFFF 00000400
//   G_TRI2 (06) for each pair of 3-byte triangles after the header and the 8-byte vertices,
//   G_TRI1 (05) for an odd last one, G_RDPPIPESYNC (E7), G_ENDDL (DF).
// The pair loop runs while i < tris - 1 (unsigned), entered only when tris - 1 != 0 (tris is at least 1 at the
// callers).
void tris_dl_write(u32 rec, u32 dl, u32 mesh) {
    u32 a3 = dl;
    mem_w32(a3 + 0, 0xD9FFF9FF);  // G_GEOMETRYMODE: clear 0x600 (G_CULL_BOTH)
    mem_w32(a3 + 4, 0);
    a3 += 8;
    mem_w32(a3 + 0, 0xD9FFFFFF);  // G_GEOMETRYMODE: set 0x400 (G_CULL_BACK)
    mem_w32(a3 + 4, 1024);
    u32 a1 = mesh + (u32)((s32)mem_s8(rec + MP_VERTS) * 8 + 8);
    a3 += 8;
    u32 i = 0;  // t1
    if ((s32)mem_s8(rec + MP_TRIS) - 1 != 0) {
        do {
            mem_w32(a3 + 0, 0x06000000u | tri_word(mem_u8(a1 + 0), mem_u8(a1 + 1), mem_u8(a1 + 2)));  // G_TRI2
            mem_w32(a3 + 4, tri_word(mem_u8(a1 + 3), mem_u8(a1 + 4), mem_u8(a1 + 5)));
            a3 += 8;
            a1 += 6;
            i += 2;
        } while (i < (u32)((s32)mem_s8(rec + MP_TRIS) - 1));
    }
    if (i < (u32)(s32)mem_s8(rec + MP_TRIS)) {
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

}  // namespace

// N64 0x8000BC10: file_load for a palette (RGBA5551 TLUT): the same cache lookup / add, but a newly read file is
// turned grey (tlut_greyscale over size / 2 colours) when 0x80047EB0 is 1. Returns the cached data, its count up
// by one. Callers: texture_load_bind_shared (+36).
u32 palette_load(u16 id) {
    return file_cache_get(id, true);
}

// N64 0x8000BD18: ref-counted file cache. Looks for archive file `id` in the list at 0x80047EB4 (12-byte records:
// +0 next, +4 data, +8 id, +10 count); a miss appends a record (heap_alloc(12)), file_lookup's unpacked size is
// heap_alloc'd and the file read into it (file_read), count 0. The count then goes up by one; returns the data.
u32 file_load(u16 id) {
    return file_cache_get(id, false);
}

// N64 0x8000BDF0: drops one reference to cached data `data` (file_load / palette_load); at zero the record is
// unlinked and its data and the record are freed (+4 zeroed between the two frees). Unknown data is ignored.
void file_release(u32 data) {
    u32 rec = mem_u32(A_FILE_CACHE);  // s0
    u32 prev = 0;                     // v1
    if (rec == 0)
        return;
    do {
        if (mem_u32(rec + FC_DATA) == data)
            break;
        prev = rec;
        rec = mem_u32(rec + FC_NEXT);
    } while (rec != 0);
    if (rec == 0)
        return;
    u16 refs = (u16)(mem_u16(rec + FC_REFS) - 1);
    mem_w16(rec + FC_REFS, refs);
    if (refs != 0)
        return;
    if (prev == 0)
        mem_w32(A_FILE_CACHE, mem_u32(rec + FC_NEXT));
    else
        mem_w32(prev + FC_NEXT, mem_u32(rec + FC_NEXT));
    heap_free(mem_u32(rec + FC_DATA));
    mem_w32(rec + FC_DATA, 0);
    heap_free(rec);
}

// N64 0x8000BE8C: the number of records in the file cache list (0x80047EB4).
s32 file_cache_count() {
    u32 rec = mem_u32(A_FILE_CACHE);
    s32 n = 0;
    if (rec == 0)
        return 0;
    do {
        rec = mem_u32(rec + FC_NEXT);
        n++;
    } while (rec != 0);
    return n;
}

// N64 0x8000BEB0: a mesh part's triangle display list (at part +28): culling set to back faces, G_TRI2 per pair
// of triangles, a G_TRI1 for an odd one, pipe sync, end (tris_dl_write). `mesh` is the part file (mesh_part_load:
// 0x800698F0): an 8-byte header, 8 bytes per vertex, then 3-byte triangles (vertex indices).
void mesh_tris_build(u32 part, u32 mesh) {
    tris_dl_write(part, mem_u32(part + MP_DL_TRI), mesh);
}

// N64 0x8000C02C: mesh_tris_build with the list at rec +8 instead of +28 (same code otherwise; the counts are still
// rec +1 / +2). Called from 0x8000D514, another mesh record layout.
void mesh_tris_build_b(u32 rec, u32 mesh) {
    tris_dl_write(rec, mem_u32(rec + 8), mesh);
}

// N64 0x8000C1A8: builds 16-byte F3DEX2 vertices at `vtx` from the mesh file at `mesh`.
// Header: byte 0 bit 7 = "wide texture coordinates, fixed colour"; bits 6-0 + 1 = scale. Byte 1 & 0x7F = count.
// Bytes 4 / 5 / 6 (s8) * 16 = x / y / z offsets. Byte 7: high nibble added to s, low nibble << 4 to t.
// Each 8-byte entry (from +8): x, y, z (s8) -> (c + offset) * scale; flag 0. Then either
//   s = (byte3 + hi) * 32 + 8, t = (byte4 + lo << 4) * 32 + 8, colour bytes 5 / 6 / 7      (bit 7 clear), or
//   s = u16 bytes 4-5 * 32 + 8, t = u16 bytes 6-7 * 32 + 8, colour 200 / 200 / 200          (bit 7 set);
// alpha 255.
void mesh_verts_build(u32 vtx, u32 mesh) {
    u32 t0 = vtx;
    u32 e = mesh + 8;  // t2
    u8 h7 = mem_u8(mesh + 7);
    s32 t_add = (s32)((u32)(h7 << 4) & 0xF0);  // t9
    s32 s_add = (s32)(h7 & 0xF0);              // t7
    u8 h0 = mem_u8(mesh + 0);
    u32 count = mem_u8(mesh + 1) & 0x7F;       // t4
    u32 wide = h0 & 0x80;                      // t8
    s32 scale = (s32)(h0 & 0x7F) + 1;          // t1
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
            mem_w8(t0 + 12, 200);
            mem_w8(t0 + 13, 200);
            mem_w8(t0 + 14, 200);
            mem_w16(t0 + 10, (u16)(((u32)tt << 5) + 8));
        }
        mem_w8(t0 + 15, 255);
        e += 8;
        t0 += 16;
        i++;
    } while (i < count);
}

// N64 0x8000C314: one heap block for a mesh part: verts * 16 bytes of vertices, then (tris / 2 + cmds + 5) * 8
// bytes of commands. +16 / +20 the block (the vertices), +24 = +20 + verts * 16 (the `cmds`-command vertex-load
// list), +28 = +24 + cmds * 8 (the triangle list). The name is World Tour's; it allocates the whole part.
void dl_alloc(u32 part, s16 verts, s16 tris, s16 cmds) {
    s32 vbytes = (s32)verts * 16;  // s1 (sll 16, sra 12)
    s32 n = (s32)cmds;             // s0
    u32 p = heap_alloc((u32)(vbytes + ((s32)tris / 2 + (n + 5)) * 8));
    mem_w32(part + MP_BASE, p);
    mem_w32(part + MP_VTX, p);
    p += (u32)vbytes;
    mem_w32(part + MP_DL_VTX, p);
    p += (u32)(n * 8);
    mem_w32(part + MP_DL_TRI, p);
}

// N64 0x8000C398: reads mesh part file `file` into 0x800698F0 and sets the part record up from its header:
// +6 = byte 1 & 0x80 (the byte is then cleared to its low 7 bits in the buffer), +0 = 1, +2 = vertices (byte 1),
// +1 = triangles (byte 2), +4 / +5 = byte 3's nibbles. Buffers: with no pool (+48 = 0) and both counts above zero,
// one heap block (dl_alloc, 24 vertex-load commands); otherwise each from the pool (gfx_pool_take_vtx for the vertices,
// gfx_pool_take_cmds for tris / 2 + 5 triangle and 24 vertex-load commands), which heap-allocates when the pool is 0.
// Then the vertices (mesh_verts_build), the triangle list (mesh_tris_build) and the vertex-load list
// (material_dl_build_untextured), each when its count is above zero.
void mesh_part_load(u32 part, u16 file) {
    u32 rd[4];
    file_read(rd, file, A_MESH_BUF);
    mem_w8(part + MP_FLAG, (u8)(mem_u8(A_MESH_BUF + 1) & 0x80));
    mem_w8(A_MESH_BUF + 1, (u8)(mem_u8(A_MESH_BUF + 1) & 0x7F));
    mem_w8(part + MP_LOADED, 1);
    mem_w8(part + MP_VERTS, mem_u8(A_MESH_BUF + 1));
    mem_w8(part + MP_TRIS, mem_u8(A_MESH_BUF + 2));
    mem_w8(part + MP_4, (u8)(mem_u8(A_MESH_BUF + 3) >> 4));
    mem_w8(part + MP_5, (u8)(mem_u8(A_MESH_BUF + 3) & 0xF));
    bool tris_done = false;
    if (mem_u32(part + MP_POOL) == 0) {
        s32 verts = mem_s8(part + MP_VERTS);
        if (verts > 0) {
            s32 tris = mem_s8(part + MP_TRIS);
            if (tris > 0) {
                dl_alloc(part, (s16)verts, (s16)tris, 24);
                tris_done = true;  // straight to the builds
            } else {
                mem_w32(part + MP_VTX, gfx_pool_take_vtx(mem_u32(part + MP_POOL), (u16)verts));  // pool 0: heap
            }
        }
    } else {
        s32 verts = mem_s8(part + MP_VERTS);
        if (verts > 0)
            mem_w32(part + MP_VTX, gfx_pool_take_vtx(mem_u32(part + MP_POOL), (u16)verts));
    }
    if (!tris_done) {
        s32 tris = mem_s8(part + MP_TRIS);
        if (tris > 0) {
            mem_w32(part + MP_DL_TRI, gfx_pool_take_cmds(mem_u32(part + MP_POOL), (u16)(tris / 2 + 5)));
            mem_w32(part + MP_DL_VTX, gfx_pool_take_cmds(mem_u32(part + MP_POOL), 24));
        }
    }
    if (mem_s8(part + MP_VERTS) > 0)
        mesh_verts_build(mem_u32(part + MP_VTX), A_MESH_BUF);
    if (mem_s8(part + MP_TRIS) > 0) {
        mesh_tris_build(part, A_MESH_BUF);
        material_dl_build_untextured(part);
    }
}

// N64 0x8000C4FC: clears a sprite / part record: bytes 0-6, halves 8 / 10, words 12-44 (48 bytes; byte 7 is left).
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

// N64 0x8000C548: node_init(node, kind, x, y, z) and sprite_init(sprite): a render node and its sprite / part
// record together (models_init, the arena builders).
void node_sprite_init(u32 node, u32 sprite, s8 kind, f32 x, f32 y, f32 z) {
    node_init(node, kind, x, y, z);
    sprite_init(sprite);
}

// N64 0x8000C58C: loads mesh part `file` into `part` with pool `pool` (part +48; mesh_part_load) and hangs it on
// `node`: node +26 = the part's flag byte, +12 = its vertices, node_attach_display(node, vertex count). The node's
// display record (+20): +0 = 1, +48 vertices, +44 / +46 = part bytes 2 / 3 (s8), +52 = the vertex-load list (+24),
// or if that is 0 the triangle list (+28) when that is not 0. Then draw_list_add_unique(node) and node +0 / +4 / +8
// = w0 / w1 / w2.
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2) {
    mem_w32(part + MP_POOL, pool);
    mesh_part_load(part, (u16)file);
    mem_w8(node + 26, mem_u8(part + MP_FLAG));
    mem_w32(node + 12, mem_u32(part + MP_VTX));
    node_attach_display(node, mem_s8(part + MP_VERTS));
    u32 d = mem_u32(node + 20);
    mem_w32(d + 0, 1);
    mem_w32(d + 48, mem_u32(part + MP_VTX));
    mem_w16(d + 44, (u16)(s16)mem_s8(part + MP_VERTS));
    mem_w16(d + 46, (u16)(s16)mem_s8(part + MP_3));
    u32 l = mem_u32(part + MP_DL_VTX);
    if (l != 0) {
        mem_w32(d + 52, l);
    } else {
        u32 l2 = mem_u32(part + MP_DL_TRI);
        if (l2 != 0)
            mem_w32(d + 52, l2);
    }
    draw_list_add_unique(node);
    mem_w32(node + 0, w0);
    mem_w32(node + 4, w1);
    mem_w32(node + 8, w2);
}

// N64 0x8000C674: turns `count` RGBA5551 colours at `tlut` grey, in doubles (constants 0x80055B30-0x80055B48):
// g' = (u16)(g * 0.7), b' = (u16)(b * 0.4), grey = (r + g' + b') * (1/3) truncated; the colour becomes grey in all
// three channels, alpha bit kept. Run when 0x80047EB0 is 1.
void tlut_greyscale(u32 tlut, u16 count) {
    u32 p = tlut;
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

// N64 0x8000C7EC: turns the colours of `count` 16-byte vertices at `vtx` grey when 0x80047EB0 is 1, in doubles
// (0x80055B50-0x80055B60): g' = (s32)(g * 0.7), b' = (s32)(b * 0.4), grey = (s32)((r + (s8)g' + (s8)b') * (1/3));
// r, g and b become grey. The colour bytes are read signed (lb), so a channel above 127 counts as negative: a quirk
// of the original (bright colours come out dark). Stores in the original's order.
void vtx_greyscale(u32 vtx, s16 count) {
    if (mem_u16(A_GREYSCALE) != 1)
        return;
    s32 n = count;  // t0
    if (n <= 0)
        return;
    u32 a2 = vtx + 14;
    u32 i = 0;  // a3
    do {
        f64 gd = (f64)(s32)mem_s8(a2 - 1) * 0.7;
        f64 bd = (f64)(s32)mem_s8(a2 + 0) * 0.4;
        s32 g2 = (s32)gd;
        s32 r = mem_s8(a2 - 2);
        mem_w8(a2 - 1, (u8)g2);
        s32 g2s = mem_s8(a2 - 1);
        s32 b2 = (s32)bd;
        s32 sum = r + g2s + (s32)(s8)b2;
        s32 grey = (s32)((f64)sum * 0.3333333333333333);
        mem_w8(a2 - 2, (u8)grey);
        u8 r2 = mem_u8(a2 - 2);
        i++;
        mem_w8(a2 + 0, (u8)b2);
        mem_w8(a2 - 1, (u8)grey);
        mem_w8(a2 + 0, r2);
        a2 += 16;
    } while ((s32)(i & 0xFFFF) < n);
}

// N64 0x8000C8CC: loads texture file `tex` into the sprite's texture buffer (+32) and palette file `pal` into its
// palette buffer (+36), each skipped when its id is 0.
//  - texture: a buffer exists and its capacity (+12) is at least the file's unpacked size: reused. Otherwise freed,
//    and a new one of max(size, 2056) bytes allocated (+12 = that size).
//  - palette: a buffer exists and the file is at most 32 bytes: reused. Otherwise freed and a new one of
//    max(size, 32) bytes allocated. Greyed (tlut_greyscale over size / 2 colours) when 0x80047EB0 is 1.
void texture_load(u32 sprite, s16 tex, s16 pal) {
    u32 rd[4];
    if (tex != 0) {
        u32 info[4];
        file_lookup(info, (u16)tex);
        bool reuse = false;
        u32 p = mem_u32(sprite + SP_TEX);
        if (p != 0) {
            if (!(mem_s32(sprite + SP_TEX_CAP) < (s32)info[2])) {
                reuse = true;
            } else {
                heap_free(p);
                mem_w32(sprite + SP_TEX, 0);
            }
        }
        if (!reuse) {
            if ((s32)info[2] < 2056)
                info[2] = 2056;
            mem_w32(sprite + SP_TEX, heap_alloc(info[2]));
            mem_w32(sprite + SP_TEX_CAP, info[2]);
        }
        file_read(rd, (u16)tex, mem_u32(sprite + SP_TEX));
    }
    if (pal != 0) {
        u32 info[4];
        file_lookup(info, (u16)pal);
        bool reuse = false;
        u32 p = mem_u32(sprite + SP_PAL);
        if (p != 0) {
            if ((s32)info[2] < 33) {
                reuse = true;
            } else {
                heap_free(p);
                mem_w32(sprite + SP_PAL, 0);
            }
        }
        if (!reuse) {
            if ((s32)info[2] < 32)
                info[2] = 32;
            mem_w32(sprite + SP_PAL, heap_alloc(info[2]));
        }
        file_read(rd, (u16)pal, mem_u32(sprite + SP_PAL));
        if (mem_u16(A_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(sprite + SP_PAL), (u16)((s32)info[2] / 2));
    }
}

// N64 0x8000CA18: texture_load(sprite, a1, a2), then material_dl_build(sprite, 0) to build its texture display list.
void texture_load_bind(u32 sprite, s16 a1, s16 a2) {
    texture_load(sprite, a1, a2);
    material_dl_build(sprite, 0);
}

// N64 0x8000CA58: texture_load_bind with shared buffers: +32 = file_load(tex), +36 = palette_load(pal) (both
// ref-counted in the file cache), then material_dl_build(sprite, 0). Released by texture_release_shared.
void texture_load_bind_shared(u32 sprite, u16 tex, u16 pal) {
    mem_w32(sprite + SP_TEX, file_load(tex));
    mem_w32(sprite + SP_PAL, palette_load(pal));
    material_dl_build(sprite, 0);
}

// N64 0x8000CAA8: drops the sprite's shared texture (+32) and palette (+36) references (file_release) and zeroes
// each pointer.
void texture_release_shared(u32 sprite) {
    if (mem_u32(sprite + SP_TEX) != 0) {
        file_release(mem_u32(sprite + SP_TEX));
        mem_w32(sprite + SP_TEX, 0);
    }
    if (mem_u32(sprite + SP_PAL) != 0) {
        file_release(mem_u32(sprite + SP_PAL));
        mem_w32(sprite + SP_PAL, 0);
    }
}

// N64 0x8000CAF8: stamps a CI4 layer (texture file `tex`, palette file `pal`, both read into temporary heap
// buffers) onto a slot's CI8 texture and palette: the blood marks on a wrestler's textures (blood_stamp_apply).
// Nothing happens when either id is 0, and nothing is written unless the layer's width (1 << header byte 6) equals
// the slot's (+8) and the slot's height (+10) is at least `yoff`.
//  - rows: `row` (clamped to 0 when negative) 0: min(layer height, slot height - |yoff|), the slot's pixels from row
//    yoff (yoff >= 0) or the layer's from row -yoff (yoff < 0); else max(0, slot height - row), both from row `row`.
//  - each layer nibble n (clamped to count - 1) whose layer colour is not 0 writes n + band to the slot pixel.
//  - the layer's colours are copied over the slot palette from index `band`: min((count * 2) & 0xFF or the palette
//    file's size, 512 - band * 2) bytes; note (count * 2) is cut to a byte (a count of 128 copies nothing), and the
//    file-size case is cut to a byte too. Then greyed (tlut_greyscale) when 0x80047EB0 is 1.
void texture_stamp_layer(u32 slot, u16 tex, u16 pal, u8 band, u8 count, s8 yoff, s8 row) {
    s32 rowc = row < 0 ? 0 : row;  // s5 / fp
    if (!(tex != 0 && pal != 0))
        return;
    u32 info[4];
    u32 rd_tex[4];
    u32 rd_pal[4];
    file_lookup(info, tex);
    u32 layer = heap_alloc(info[2]);  // s4
    file_read(rd_tex, tex, layer);
    file_lookup(info, pal);
    u32 lpal = heap_alloc(info[2]);   // s0
    file_read(rd_pal, pal, lpal);
    u32 w = 1u << (mem_u8(layer + 6) & 31);  // t4
    u32 h = 1u << (mem_u8(layer + 7) & 31);  // a2 / a3
    if ((s32)(s16)w == (s32)mem_s16(slot + SP_W)) {
        s32 sh = mem_s16(slot + SP_H);  // a0
        if (!(sh < (s32)yoff)) {
            s32 rows;  // t1
            if (rowc != 0) {
                s32 v = sh - rowc;
                rows = ((s16)v >= 0) ? v : 0;
            } else {
                s32 ay = yoff < 0 ? -(s32)yoff : (s32)yoff;
                s32 v = sh - ay;
                rows = v;
                if ((s32)(s16)h < (s32)(s16)v)
                    rows = (s32)h;
            }
            u32 dst = mem_u32(slot + SP_TEX) + 8;  // a2: slot pixels (CI8, w bytes a row)
            u32 src = layer + 8;                   // a3: layer pixels (CI4, w / 2 bytes a row)
            s32 ws = (s16)w;
            if (rowc == 0) {
                s32 y = yoff;
                if (y >= 0)
                    dst += (u32)(y * ws);
                else
                    src -= (u32)(y * (ws / 2));
            } else {
                src += (u32)(rowc * (ws / 2));
                dst += (u32)(rowc * ws);
            }
            if ((u16)rows != 0) {
                s32 half = ws / 2;           // t5
                s32 lim = (s32)count - 1;    // t3
                s32 last = (s32)count - 1;   // t2
                u32 r = 0;                   // t0
                do {
                    if (half != 0) {
                        u32 x = 0;  // a1
                        do {
                            s32 n = mem_u8(src) >> 4;
                            if (lim < n)
                                n = last;
                            if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                mem_w8(dst, (u8)(n + band));
                            n = mem_u8(src) & 0xF;
                            dst += 1;
                            if (lim < n)
                                n = last;
                            if (mem_u16(lpal + (u32)(n & 0xFF) * 2) != 0)
                                mem_w8(dst, (u8)(n + band));
                            dst += 1;
                            x++;
                            src += 1;
                        } while (x < (u32)half);
                    }
                    r++;
                } while (r < (u32)(s32)(s16)rows);
            }
            // The palette.
            u32 nbytes = (u32)count << 1;         // s1
            u32 off = (u32)band << 1;             // a1
            u32 s = lpal;                         // a3
            s32 psize = (s32)info[2];             // the palette file's unpacked size
            if (psize < (s32)(nbytes & 0xFF))
                nbytes = (u32)psize;
            u32 d = mem_u32(slot + SP_PAL) + off;  // a2
            s32 room = 512 - (s32)off;
            s32 cnt = room;                        // t1
            if ((s32)(nbytes & 0xFF) < room)
                cnt = (s32)(nbytes & 0xFF);
            if ((s16)cnt != 0) {
                u32 i = 0;
                s32 lim2 = (s16)cnt;
                do {
                    mem_w8(d, mem_u8(s));
                    s += 1;
                    i++;
                    d += 1;
                } while (i < (u32)lim2);
            }
            d = mem_u32(slot + SP_PAL) + (u32)band * 2;
            if (mem_u16(A_GREYSCALE) == 1)
                tlut_greyscale(d, (u16)((s32)(s16)cnt / 2));
        }
    }
    heap_free(lpal);
    heap_free(layer);
}

}  // namespace nm
