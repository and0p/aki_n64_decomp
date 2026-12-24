// rv_main_textures.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_textures.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x800046F0: writes a mesh part's triangle display list into the list at part +20, from the triangle
// entries that follow the vertices in the mesh file at `mesh` (3 bytes each, after the 8-byte header and
// vertex count * 8 bytes): cull-back geometry mode, one G_TRI2 per pair, a G_TRI1 for an odd last one, pipe sync,
// end. Vertex indices are written * 2 (F3DEX2).
// No Mercy: mesh_tris_build_b (0x8000C02C). No Mercy's is a call to its static tris_dl_write with the list at
// rec +8; Revenge writes the list inline, at part +20. The display-list code is the same.
void mesh_tris_build(u32 part, u32 mesh) {
    u32 dl = mem_u32(part + 20);   // a3: the part's triangle list
    mem_w32(dl + 0, 0xD9FFF9FF);   // G_GEOMETRYMODE: clear 0x600 (G_CULL_BOTH)
    mem_w32(dl + 4, 0);
    dl += 8;
    mem_w32(dl + 0, 0xD9FFFFFF);   // G_GEOMETRYMODE: set 0x400 (G_CULL_BACK)
    mem_w32(dl + 4, 1024);
    u32 e = mesh + (u32)((s32)mem_s8(part + 2) * 8 + 8);  // a1: first triangle entry (after the vertices)
    dl += 8;
    u32 i = 0;  // t1: triangles written
    // ? a triangle count of 0 makes tris - 1 = -1 and the loop runs (unsigned compare); the original does the
    // same. mesh_part_load only calls this with a count above zero.
    if ((s32)mem_s8(part + 1) - 1 != 0) {
        do {
            u32 w0 = (((u32)(mem_u8(e + 0) << 1) & 0xFF) << 16) | (((u32)mem_u8(e + 1) << 9) & 0xFE00) |
                     ((u32)(mem_u8(e + 2) << 1) & 0xFF);
            mem_w32(dl + 0, w0 | 0x06000000u);  // G_TRI2
            u32 w1 = (((u32)(mem_u8(e + 3) << 1) & 0xFF) << 16) | (((u32)mem_u8(e + 4) << 9) & 0xFE00) |
                     ((u32)(mem_u8(e + 5) << 1) & 0xFF);
            mem_w32(dl + 4, w1);
            dl += 8;
            e += 6;
            i += 2;
        } while (i < (u32)((s32)mem_s8(part + 1) - 1));
    }
    if (i < (u32)(s32)mem_s8(part + 1)) {
        mem_w32(dl + 4, 0);
        u32 w0 = (((u32)(mem_u8(e + 0) << 1) & 0xFF) << 16) | (((u32)mem_u8(e + 1) << 9) & 0xFE00) |
                 ((u32)(mem_u8(e + 2) << 1) & 0xFF);
        mem_w32(dl + 0, w0 | 0x05000000u);  // G_TRI1
        dl += 8;
    }
    mem_w32(dl + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(dl + 4, 0);
    dl += 8;
    mem_w32(dl + 0, 0xDF000000);  // G_ENDDL
    mem_w32(dl + 4, 0);
}

// N64 0x8000486C: builds 16-byte F3DEX2 vertices at `vtx` from the mesh file at `mesh`.
// Header: byte 0 + 1 = scale; byte 1 = count; bytes 4 / 5 / 6 (s8) * 16 = x / y / z offsets; byte 7: high
// nibble added to s, low nibble << 4 added to t. Each 8-byte entry (from +8): x, y, z (s8) -> (c + offset) * scale,
// flag 0; s = (byte 3 + hi) * 32 + 8, t = (byte 4 + lo << 4) * 32 + 8; colour bytes 5 / 6 / 7; alpha 255.
// No Mercy: mesh_verts_build (0x8000C1A8). Revenge has no wide-texture-coordinate mode: byte 0 is all scale
// (+1, no 0x7F mask, no bit-7 test), so there is no u16 s / t, fixed-colour-200 branch; the count (byte 1) is
// not masked with 0x7F here (mesh_part_load has already masked it) and is re-read every pass.
void mesh_verts_build(u32 vtx, u32 mesh) {
    u32 e = mesh + 8;  // t3: current packed vertex
    u32 out = vtx;     // t2
    u32 i = 0;         // t1
    u8 h7 = mem_u8(mesh + 7);
    s32 t_add = (s32)((u32)(h7 << 4) & 0xF0);    // t6
    s32 scale = (s32)mem_u8(mesh + 0) + 1;        // a1
    s32 xo = (s32)mem_s8(mesh + 4) * 16;          // a3
    s32 s_add = (s32)(h7 & 0xF0);                 // a0
    s32 yo = (s32)mem_s8(mesh + 5) * 16;          // a2
    s32 zo = (s32)mem_s8(mesh + 6) * 16;          // v1
    if (mem_u8(mesh + 1) == 0)
        return;
    do {
        mem_w16(out + 0, (u16)(((s32)mem_s8(e + 0) + xo) * scale));
        mem_w16(out + 2, (u16)(((s32)mem_s8(e + 1) + yo) * scale));
        s32 z = ((s32)mem_s8(e + 2) + zo) * scale;
        mem_w16(out + 6, 0);
        mem_w16(out + 4, (u16)z);
        mem_w16(out + 8, (u16)((((s32)mem_u8(e + 3) + s_add) << 5) + 8));
        mem_w16(out + 10, (u16)((((s32)mem_u8(e + 4) + t_add) << 5) + 8));
        mem_w8(out + 12, mem_u8(e + 5));
        mem_w8(out + 13, mem_u8(e + 6));
        mem_w8(out + 15, 255);
        mem_w8(out + 14, mem_u8(e + 7));
        e += 8;
        i++;
        out += 16;
    } while (i < (u32)mem_u8(mesh + 1));
}

// N64 0x8000498C: loads mesh part file `file` into a fresh heap buffer and sets the part record up from its
// header, then frees the buffer.
// No Mercy: mesh_part_load (0x8000C398). Revenge reads into a heap block sized from file_lookup (freed at the end)
// instead of a fixed buffer; the pool is at +40 (not +48), vertices +12, material list +16, triangle list +20;
// there is no single-block mesh_part_alloc path: with no pool each buffer is its own heap_alloc (vertices * 16,
// (tris / 2 + 5) * 8, 256). The triangle list is built by mesh_tris_build (the +20 list).
// - file_lookup for the size; heap_alloc a buffer; file_read the file into it.
// - +6 = byte 1 & 0x80 (byte 1 then masked to 0x7F in the buffer), +0 = 1, +2 = vertices (byte 1), +1 = triangles
//   (byte 2), +4 / +5 = byte 3's high / low nibble.
// - Vertices above zero: +12 = gfx_pool_take_vtx(pool, count) (pool's vertex block) or heap_alloc(count * 16) with no
//   pool; mesh_verts_build.
// - Triangles above zero: +20 = gfx_pool_take_cmds(pool, tris / 2 + 5), +16 = gfx_pool_take_cmds(pool, 24) (pool's
//   command blocks), or heap_alloc((tris / 2 + 5) * 8) and heap_alloc(256) with no pool; mesh_tris_build;
//   material_dl_build_untextured.
// - heap_free the buffer.
void mesh_part_load(u32 part, u16 file) {
    u32 info[4];  // sp+16: file_lookup's record (info[2] = size)
    file_lookup(info, file);
    u32 buf = heap_alloc(info[2]);  // s0
    u32 rd[4];    // sp+32
    file_read(rd, file, buf);
    mem_w8(part + 6, (u8)(mem_u8(buf + 1) & 0x80));
    mem_w8(buf + 1, (u8)(mem_u8(buf + 1) & 0x7F));
    mem_w8(part + 0, 1);
    mem_w8(part + 2, mem_u8(buf + 1));
    mem_w8(part + 1, mem_u8(buf + 2));
    mem_w8(part + 4, (u8)(mem_u8(buf + 3) >> 4));
    mem_w8(part + 5, (u8)(mem_u8(buf + 3) & 0xF));
    if (mem_s8(part + 2) > 0) {
        u32 pool = mem_u32(part + 40);
        if (pool != 0)
            mem_w32(part + 12, gfx_pool_take_vtx(pool, mem_u8(buf + 1)));
        else
            mem_w32(part + 12, heap_alloc((u32)mem_u8(buf + 1) << 4));
        mesh_verts_build(mem_u32(part + 12), buf);
    }
    s32 tris = mem_s8(part + 1);  // v1
    if (tris > 0) {
        u32 pool = mem_u32(part + 40);
        if (pool != 0) {
            mem_w32(part + 20, gfx_pool_take_cmds(pool, (u16)(tris / 2 + 5)));
            mem_w32(part + 16, gfx_pool_take_cmds(mem_u32(part + 40), 24));
        } else {
            mem_w32(part + 20, heap_alloc((u32)((tris / 2 + 5) << 3)));
            mem_w32(part + 16, heap_alloc(256));
        }
        mesh_tris_build(part, buf);
        material_dl_build_untextured(part);
    }
    heap_free(buf);
}

// N64 0x80004AFC: clears a sprite / mesh part record: bytes 0-5 and words 12-36 (bytes 6-11 and +40 on are left).
// No Mercy: sprite_init (0x8000C4FC). Revenge's record is shorter: byte 6, halves 8 / 10 and words 40 / 44 are not
// cleared.
void sprite_init(u32 sprite) {
    mem_w8(sprite + 0, 0);
    mem_w8(sprite + 1, 0);
    mem_w8(sprite + 2, 0);
    mem_w8(sprite + 3, 0);
    mem_w8(sprite + 4, 0);
    mem_w8(sprite + 5, 0);
    mem_w32(sprite + 12, 0);
    mem_w32(sprite + 16, 0);
    mem_w32(sprite + 20, 0);
    mem_w32(sprite + 24, 0);
    mem_w32(sprite + 28, 0);
    mem_w32(sprite + 32, 0);
    mem_w32(sprite + 36, 0);
}

// N64 0x80004BA8: loads mesh part `file` into `part` with pool `pool` (part +40; mesh_part_load) and hangs it on
// `node`: node +26 = the part's flag byte (+6), +12 = its vertices, node_attach_display(node, vertex count). The
// node's display record (+20): +0 = 1, +48 vertices, +44 / +46 = part bytes 2 / 3 (s8), +52 = the material list
// (part +16), or if that is 0 the triangle list (+20) when that is not 0. Then draw_list_add_unique(node) and
// node +0 / +4 / +8 = w0 / w1 / w2.
// No Mercy: node_setup_part (0x8000C58C). The part's pool is +40 (not +48) and its lists +16 / +20 (not +24 / +28);
// the code is otherwise the same.
void node_setup_part(u32 node, u32 part, u32 pool, s16 file, u32 w0, u32 w1, u32 w2) {
    mem_w32(part + 40, pool);
    mesh_part_load(part, (u16)file);
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 12));
    node_attach_display(node, mem_s8(part + 2));
    u32 d = mem_u32(node + 20);  // v1: the node's display record
    mem_w32(d + 0, 1);
    mem_w32(d + 48, mem_u32(part + 12));
    mem_w16(d + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(d + 46, (u16)(s16)mem_s8(part + 3));
    u32 vl = mem_u32(part + 16);
    if (vl != 0) {
        mem_w32(d + 52, vl);
    } else {
        u32 tl = mem_u32(part + 20);
        if (tl != 0)
            mem_w32(d + 52, tl);
    }
    draw_list_add_unique(node);
    mem_w32(node + 0, w0);
    mem_w32(node + 4, w1);
    mem_w32(node + 8, w2);
}

// No N64 address (No Mercy's nm_main_textures.cpp keeps it static): the compiler's f64 -> u32 conversion: values
// from 2^31 up are converted less 2^31 with bit 31 set.
static u32 dbl_to_u32(f64 d) {
    if (2147483648.0 <= d)
        return (u32)(s32)(d - 2147483648.0) | 0x80000000u;
    return (u32)(s32)d;
}

// N64 0x80004C90: turns `count` RGBA5551 colours at `tlut` grey, in doubles (constants 0x8003B0F0-0x8003B108):
// g' = (u16)(g * 0.7), b' = (u16)(b * 0.4), grey = (r + g' + b') * (1/3) truncated; the colour becomes grey in all
// three channels, alpha bit kept. Run when A_TLUT_GREYSCALE is 1.
// No Mercy: tlut_greyscale (0x8000C674). No difference found (identical machine code).
void tlut_greyscale(u32 tlut, u16 count) {
    u32 p = tlut;  // a3
    for (u32 i = 0; i < count; i++) {
        u16 c = mem_u16(p);
        u32 r = (u32)c >> 11;
        u32 g = ((u32)c >> 6) & 0x1F;
        u32 b = ((u32)c >> 1) & 0x1F;
        u32 a = c & 1;
        u32 g2 = dbl_to_u32((f64)(s32)g * 0.7);
        u32 b2 = dbl_to_u32((f64)(s32)(b & 0xFFFF) * 0.4);
        s32 sum = (s32)(r + (g2 & 0xFFFF) + (b2 & 0xFFFF));
        u32 grey = dbl_to_u32((f64)sum * 0.3333333333333333);
        mem_w16(p, (u16)(a | (grey << 11) | (grey << 6) | (grey << 1)));
        p += 2;
    }
}

// N64 0x80004E08: loads texture file `tex` into the sprite's texture buffer (+24) and palette file `pal` into its
// palette buffer (+28), each skipped when its id is 0.
// No Mercy: texture_load (0x8000C8CC). Buffers at +24 / +28 (not +32 / +36) and no capacity word: a texture buffer
// is kept when the file is at most 2056 bytes (the smallest allocation), else freed and replaced by one of the
// file's size; heap_free does not zero the pointer first. The palette colour count for tlut_greyscale is
// (size as f64 * 0.5) converted to u32, not an integer halving.
// - texture: a buffer exists and the file is at most 2056 bytes: reused. Otherwise freed (when there is one), and a
//   new one of max(size, 2056) bytes allocated.
// - palette: a buffer exists and the file is at most 32 bytes: reused. Otherwise freed (when there is one) and a new
//   one of max(size, 32) bytes allocated. Greyed (tlut_greyscale over size * 0.5 colours, the size as clamped)
//   when A_TLUT_GREYSCALE is 1.
void texture_load(u32 sprite, s16 tex, s16 pal) {
    u32 rd[4];  // sp+48
    if (tex != 0) {
        u32 info[4];  // sp+16
        file_lookup(info, (u16)tex);
        bool reuse = false;
        u32 p = mem_u32(sprite + 24);
        if (p != 0) {
            if ((s32)info[2] < 2057)
                reuse = true;
            else
                heap_free(p);
        }
        if (!reuse) {
            if ((s32)info[2] < 2056)
                info[2] = 2056;
            mem_w32(sprite + 24, heap_alloc(info[2]));
        }
        file_read(rd, (u16)tex, mem_u32(sprite + 24));
    }
    if (pal != 0) {
        u32 info[4];  // sp+32
        file_lookup(info, (u16)pal);
        bool reuse = false;
        u32 p = mem_u32(sprite + 28);
        if (p != 0) {
            if ((s32)info[2] < 33)
                reuse = true;
            else
                heap_free(p);
        }
        if (!reuse) {
            if ((s32)info[2] < 32)
                info[2] = 32;
            mem_w32(sprite + 28, heap_alloc(info[2]));
        }
        file_read(rd, (u16)pal, mem_u32(sprite + 28));
        if (mem_u16(A_TLUT_GREYSCALE) == 1) {
            u32 n = dbl_to_u32((f64)(s32)info[2] * 0.5);  // 0.5 at 0x8003B110
            tlut_greyscale(mem_u32(sprite + 28), (u16)n);
        }
    }
}

// N64 0x80004F80: texture_load(node, a1, a2) (as s16), then material_dl_build(node, 0) to build its texture
// display list.
// No Mercy: texture_load_bind (0x8000CA18). No difference found.
void texture_load_bind(u32 node, s32 a1, s32 a2) {
    texture_load(node, (s16)a1, (s16)a2);
    material_dl_build(node, 0);
}

// N64 0x8000BC78: texture_load_bind(node, tex, pal), then, when `pal` is not 0, loads palette file `pal` a second
// time into the per-slot palette table entry [slot][idx] (u32 pointers at 0x8007C438, 23 per slot; the old buffer
// is freed and a new one of max(size, 32) bytes allocated; its colour count, size / 2, goes in the u16 table at
// 0x8007C318, 23 per slot), and finally calls part_palette_recolour(node's palette buffer +28, slot, idx). No greying
// here.
// The group pairs it with No Mercy's palette_load (0x8000BC10), a file-cache lookup it does not resemble: no
// counterpart difference is listed.
void texture_load_bind_recolour(u32 node, s16 tex, s16 pal, s16 slot, s16 idx) {
    texture_load_bind(node, (s32)tex, (s32)pal);
    if (pal != 0) {
        u32 info[4];  // sp+16
        file_lookup(info, (u16)pal);
        s32 row = (s32)slot * 23;  // s4
        u32 ent = 0x8007C438u + (u32)(row * 4) + (u32)((s32)idx * 4);  // s1: palette pointer table (u32[][23])
        if (mem_u32(ent) != 0) {
            heap_free(mem_u32(ent));
            mem_w32(ent, 0);
        }
        u32 size = info[2];  // s0
        if (size < 32)       // unsigned compare (sltiu)
            size = 32;
        u32 buf = heap_alloc(size);
        mem_w32(ent, buf);
        u32 rd[4];  // sp+32
        file_read(rd, (u16)pal, buf);
        // palette colour-count table (u16[][23])
        mem_w16(0x8007C318u + (u32)(row * 2) + (u32)((s32)idx * 2), (u16)(size >> 1));
    }
    part_palette_recolour(mem_u32(node + 28), slot, idx);
}

// N64 0x8002A5F4: frees a text record: when its string (+0) is a buffer of the string pool *0x8007FC3C (40 x
// 72 bytes) that buffer is released (its +64 / +68 words and first byte cleared); then the bitmap (+4) is freed and
// the string word cleared. Nothing for a free record.
// No Mercy: texture_release_shared (0x8000CAA8) by call graph only; the code is No Mercy's text_release
// (0x8000A1BC) with text_buf_free written inline. Unlike text_release it does not clear +4 after freeing it.
void text_release(u32 sprite) {
    const u32 text = sprite;
    const u32 str = mem_u32(text + 0);
    if (str == 0)
        return;
    const u32 pool = mem_u32(0x8007FC3C);  // the 2880-byte string buffer pool
    if (!(str < pool) && str < pool + 2880) {
        mem_w32(str + 64, 0);
        mem_w32(str + 68, 0);
        mem_w8(str + 0, 0);
    }
    heap_free(mem_u32(text + 4));
    mem_w32(text + 0, 0);
}

// N64 0x8000B884: recolours the 16-colour palette at `tlut` (RDRAM) for wrestler `slot`'s part `idx` from the
// colour ramps of file 2641 (read into 0x800485F0, 16 u16 colours per ramp).
// - When the part's palette length (u16 0x8007C318[slot][idx]) is 17 or more, for the two masks t = 1, 2
//   (u16 0x80030860[t], shift s8 0x80030868[t], ramp s16 0x80075440[slot][t]): every colour c of the part's
//   source palette's second half (+32 + 2 x n, the source being the word 0x8007C438[slot][idx]) that has bits
//   only inside the mask and is 2 or more becomes, with a ramp below 15, ramp colour 15 - ((c & mask) >> shift
//   >> 1); with a ramp of 15 up, the first half's colour n.
// - When s16 0x8003086C[idx] is a file number: that file is read into 0x800485F0 and the first half's colours,
//   tested against mask 0, become ramp colour ((c & mask) >> shift >> 1) of ramp 0x80075440[slot][0].
// - Greys the 16 colours when A_TLUT_GREYSCALE is 1.
void part_palette_recolour(u32 tlut, s16 slot, s16 idx) {
    const s32 s = slot;
    u32 info[4];  // sp+16
    file_read(info, 2641, 0x800485F0u);  // the colour ramps
    // A_GENERIC_MOVES+0x5A0: part palette lengths
    if (mem_u16(0x8007C318u + (u32)(s * 46) + (u32)((s32)idx * 2)) >= 17) {
        const u32 src_word = 0x8007C438u + (u32)(s * 92) + (u32)((s32)idx * 4);  // A_GENERIC_MOVES+0x6C0: part palettes
        for (u32 t = 1; t < 3; t++) {
            const u32 maskp = 0x80030860u + 2u * t;
            const u32 rampp = 0x80075440u + (u32)(s * 6) + 2u * t;
            u32 dst = tlut;
            for (u32 n = 0; n < 16; n++, dst += 2) {
                u32 src = mem_u32(src_word) + 2u * n;
                u32 colour = mem_u16(src + 32);
                u32 mask = mem_u16(maskp);
                if ((colour & ~mask) != 0)
                    continue;
                if (colour < 2)
                    continue;
                s32 ramp = mem_s16(rampp);
                if (ramp < 15) {
                    s32 shift = mem_s8(0x80030868u + t);
                    u32 level = (u32)((s32)(mask & colour) >> (shift & 31));
                    u32 col = 15u - (level >> 1);
                    mem_w16(dst, mem_u16(0x800485F0u + (((u32)ramp << 4) + col) * 2u));
                } else {
                    mem_w16(dst, mem_u16(src));
                }
            }
        }
    }
    s16 file = mem_s16(0x8003086Cu + 2u * (u32)(s32)idx);
    if (file != 0) {
        u32 info2[4];  // sp+32
        file_read(info2, (u16)file, 0x800485F0u);
        const u32 src_word = 0x8007C438u + (u32)(s * 92) + 4u * (u32)(s32)idx;
        u32 dst = tlut;
        for (u32 n = 0; n < 16; n++, dst += 2) {
            u32 colour = mem_u16(mem_u32(src_word) + 2u * n);
            u32 mask = mem_u16(0x80030860u);
            if ((colour & ~mask) != 0)
                continue;
            if (colour < 2)
                continue;
            s32 shift = mem_s8(0x80030868u);
            s32 ramp = mem_s16(0x80075440u + (u32)(s * 6));
            u32 level = (u32)((s32)(mask & colour) >> (shift & 31));
            mem_w16(dst, mem_u16(0x800485F0u + (((u32)ramp << 4) + (level >> 1)) * 2u));
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(tlut, 16);
}
}  // namespace revenge
