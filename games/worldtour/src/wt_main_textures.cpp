// wt_main_textures.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_textures.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80004DDC: loads archive file `id` to `dest`. file_lookup fills a FileInfo (+0 ROM start, +4 ROM end,
// +8 unpacked size, +12 packed size or 0). A packed file is DMA'd into a temporary heap block, decompressed to
// `dest` and the block freed; an unpacked one is DMA'd straight to `dest`. The FileInfo is copied to `info`,
// which is returned.
// No Mercy: file_read (0x80003C94). Here: no check for a failed heap_alloc (No Mercy then zeroes the record and reads
// nothing).
// Revenge: file_read (0x80003684).
u32 *file_read(u32 *info, u16 id, u32 dest) {
    u32 fi[4];  // sp+32: the FileInfo
    file_lookup(fi, id);
    s32 packed = (s32)fi[3];
    if (packed > 0) {
        u32 tmp = heap_alloc((u32)packed);  // sp+28: the packed data
        rom_dma(fi[0], tmp, packed);
        lzss_decode(tmp, dest);
        heap_free(tmp);
    } else {
        rom_dma(fi[0], dest, (s32)fi[2]);
    }
    info[0] = fi[0];
    info[1] = fi[1];
    info[2] = fi[2];
    info[3] = fi[3];
    return info;
}

// N64 0x80005AE0: writes the triangle display list (part +20) for the mesh file at `mesh`, using the part's counts
// (+1 triangles, +2 vertices; s8). The 3-byte triangles follow the 8-byte header and the 8-byte vertices; each
// index is doubled (F3DEX vertex index * 2):
//   G_TRI2 (B1) for each pair while i < tris - 1, G_TRI1 (BF, indices in the second word) for an odd last one,
//   G_RDPPIPESYNC (E7), G_ENDDL (B8).
// No Mercy: mesh_tris_build_b (0x8000C02C). Older microcode (F3DEX opcodes B1 / BF / E7 / B8 instead of F3DEX2's
// 06 / 05 / E7 / DF, G_TRI1's indices in word 1), no geometry-mode commands first, the list pointer at +20, and
// signed loop compares.
// Revenge: mesh_tris_build (0x800046F0).
void mesh_tris_build(u32 part, u32 mesh) {
    s32 tris = mem_s8(part + 1);
    u32 dl = mem_u32(part + 20);
    u32 tri = mesh + (u32)((s32)mem_s8(part + 2) * 8) + 8;  // first triangle, after the vertices
    s32 i = 0;
    if (tris - 1 > 0) {
        do {
            u32 w0 = ((u32)((mem_u8(tri + 0) << 1) & 0xFF) << 16) | ((u32)((mem_u8(tri + 1) << 1) & 0xFF) << 8) |
                     (u32)((mem_u8(tri + 2) << 1) & 0xFF);
            mem_w32(dl + 0, w0 | 0xB1000000u);  // G_TRI2
            i += 2;
            u32 w1 = ((u32)((mem_u8(tri + 3) << 1) & 0xFF) << 16) | ((u32)((mem_u8(tri + 4) << 1) & 0xFF) << 8) |
                     (u32)((mem_u8(tri + 5) << 1) & 0xFF);
            mem_w32(dl + 4, w1);
            tris = mem_s8(part + 1);
            dl += 8;
            tri += 6;
        } while (i < tris - 1);
    }
    if (i < tris) {
        mem_w32(dl + 0, 0xBF000000u);  // G_TRI1
        u32 w1 = ((u32)((mem_u8(tri + 0) << 1) & 0xFF) << 16) | ((u32)((mem_u8(tri + 1) << 1) & 0xFF) << 8) |
                 (u32)((mem_u8(tri + 2) << 1) & 0xFF);
        mem_w32(dl + 4, w1);
        dl += 8;
    }
    mem_w32(dl + 0, 0xE7000000u);  // G_RDPPIPESYNC
    mem_w32(dl + 4, 0);
    dl += 8;
    mem_w32(dl + 0, 0xB8000000u);  // G_ENDDL
    mem_w32(dl + 4, 0);
}

// N64 0x80005C14: builds 16-byte Vtx at `vtx` from the mesh file at `mesh`.
// Header: byte 0 + 1 = scale; byte 1 = count; bytes 4 / 5 / 6 (s8) * 16 = x / y / z offsets; byte 7: high nibble
// (as & 0xF0) added to s, low nibble << 4 added to t.
// Each 8-byte entry (from +8): x, y, z (s8) -> (c + offset) * scale; flag 0; s = (byte3 + s_add) * 32 + 8,
// t = (byte4 + t_add) * 32 + 8; normal / colour bytes 5 / 6 / 7 copied; alpha 255.
// No Mercy: mesh_verts_build (0x8000C1A8). No "wide" mode (no bit-7 test, no u16 texture coordinates, no fixed
// 200 colour): the scale is the whole of byte 0 + 1 and the count the whole of byte 1 (mesh_part_load clears its bit 7
// first); the loop compare is signed and re-reads the count each pass.
// Revenge: mesh_verts_build (0x8000486C).
void mesh_verts_build(u32 vtx, u32 mesh) {
    s32 xo = (s32)mem_s8(mesh + 4) * 16;
    s32 yo = (s32)mem_s8(mesh + 5) * 16;
    s32 zo = (s32)mem_s8(mesh + 6) * 16;
    u8 h7 = mem_u8(mesh + 7);
    s32 s_add = (s32)(h7 & 0xF0);
    s32 t_add = (s32)((u32)(h7 << 4) & 0xF0);
    s32 scale = (s32)mem_u8(mesh + 0) + 1;
    u32 e = mesh + 8;
    u32 v = vtx;
    s32 i = 0;
    if ((s32)mem_u8(mesh + 1) <= 0)
        return;
    do {
        i++;
        e += 8;
        v += 16;
        mem_w16(v - 16, (u16)(((s32)mem_s8(e - 8) + xo) * scale));
        mem_w16(v - 14, (u16)(((s32)mem_s8(e - 7) + yo) * scale));
        mem_w16(v - 10, 0);
        mem_w16(v - 12, (u16)(((s32)mem_s8(e - 6) + zo) * scale));
        mem_w16(v - 8, (u16)((((s32)mem_u8(e - 5) + s_add) << 5) + 8));
        mem_w16(v - 6, (u16)((((s32)mem_u8(e - 4) + t_add) << 5) + 8));
        mem_w8(v - 4, mem_u8(e - 3));
        mem_w8(v - 3, mem_u8(e - 2));
        mem_w8(v - 1, 255);
        mem_w8(v - 2, mem_u8(e - 1));
    } while (i < (s32)mem_u8(mesh + 1));
}

// N64 0x80005D20: loads mesh part file `file` into a temporary heap block and sets the part record up from its
// header, then builds its buffers and frees the block.
// - +6 = byte 1 & 0x80 (the byte is then cleared to its low 7 bits in the block), +0 = 1, +2 = vertices (byte 1),
//   +1 = triangles (byte 2), +4 / +5 = byte 3's nibbles.
// - Vertices (+2 > 0): +12 = heap_alloc(vertices * 16), mesh_verts_build.
// - Triangles (+1 > 0): +20 = heap_alloc(tris / 2 * 8 + 40) (triangle list), +16 = heap_alloc(512) (the list
//   material_dl_build_untextured writes), mesh_tris_build, material_dl_build_untextured.
// No Mercy: mesh_part_load (0x8000C398). World Tour reads the file into a heap block it frees at the end (No Mercy
// uses the fixed buffer 0x800698F0), has no pool (+48) or single-block path (mesh_part_alloc): every buffer is a
// heap_alloc; the record is laid out differently (+12 vertices, +16 material list, +20 triangle list), and the
// material list is 512 bytes.
// Revenge: mesh_part_load (0x8000498C).
void mesh_part_load(u32 part, u16 file) {
    u32 fi[4];  // sp+56: the FileInfo (for the size)
    file_lookup(fi, file);
    u32 buf = heap_alloc(fi[2]);
    u32 info[4];  // sp+36: file_read's copy, unused after
    file_read(info, file, buf);
    mem_w8(part + 6, (u8)(mem_u8(buf + 1) & 0x80));
    mem_w8(buf + 1, (u8)(mem_u8(buf + 1) & 0x7F));
    mem_w8(part + 0, 1);
    mem_w8(part + 2, mem_u8(buf + 1));
    mem_w8(part + 1, mem_u8(buf + 2));
    mem_w8(part + 4, (u8)((mem_u8(buf + 3) >> 4) & 0xF));
    mem_w8(part + 5, (u8)(mem_u8(buf + 3) & 0xF));
    if (mem_s8(part + 2) > 0) {
        u32 vtx = heap_alloc((u32)mem_u8(buf + 1) << 4);
        mem_w32(part + 12, vtx);
        mesh_verts_build(vtx, buf);
    }
    s32 tris = mem_s8(part + 1);
    if (tris > 0) {
        mem_w32(part + 20, heap_alloc((u32)((tris / 2) * 8 + 40)));
        mem_w32(part + 16, heap_alloc(512));
        mesh_tris_build(part, buf);
        material_dl_build_untextured(part);
    }
    heap_free(buf);
}

// N64 0x80005EA4: hangs an already loaded mesh part on `node`: node +26 = the part's flag byte (+6), +12 = its
// vertices (+12), node_attach_display(node, vertex count). The node's display record (+20): +0 = 1, +48 vertices,
// +44 / +46 = part bytes 2 / 3 (s8), +52 = the material list (+16), or if that is 0 the triangle list (+20) when
// that is not 0. Then draw_list_add_unique(node) and node +0 / +4 / +8 = w0 / w1 / w2.
// No Mercy: node_setup_part (0x8000C58C). World Tour does not load the part here (no pool / file arguments, no
// mesh_part_load call); the part's offsets differ (+12 vertices, +16 / +20 lists).
void node_attach_part(u32 node, u32 part, u32 w0, u32 w1, u32 w2) {
    mem_w8(node + 26, mem_u8(part + 6));
    mem_w32(node + 12, mem_u32(part + 12));
    node_attach_display(node, mem_s8(part + 2));
    u32 d = mem_u32(node + 20);
    mem_w32(d + 0, 1);
    mem_w32(d + 48, mem_u32(part + 12));
    mem_w16(d + 44, (u16)(s16)mem_s8(part + 2));
    mem_w16(d + 46, (u16)(s16)mem_s8(part + 3));
    u32 l = mem_u32(part + 16);
    if (l != 0) {
        mem_w32(d + 52, l);
    } else {
        l = mem_u32(part + 20);
        if (l != 0)
            mem_w32(d + 52, l);
    }
    draw_list_add_unique(node);
    mem_w32(node + 0, w0);
    mem_w32(node + 4, w1);
    mem_w32(node + 8, w2);
}

// N64 0x80006540: loads the mesh part's texture and palette files (texture_load), then builds its texture display list
// (material_dl_build(part, 0)).
// No Mercy: texture_load_bind (0x8000CA18). No difference found.
void texture_load_bind(u32 part, s16 a1, s16 a2) {
    texture_load(part, a1, a2);
    material_dl_build(part, 0);
}

// N64 0x80005E44: clears a sprite / part record: bytes 0-5 and words 12-36 (40 bytes; bytes 6-11 are left).
// No Mercy: sprite_init (0x8000C4FC). A smaller record: byte 6, halves 8 / 10 and words 40 / 44 are not cleared.
// Revenge: sprite_init (0x80004AFC).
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

// N64 0x80005E7C: mesh_part_load(part, mesh): a wrapper that only narrows the mesh file id to s16.
void mesh_part_load_s16(u32 part, s16 mesh) {
    mesh_part_load(part, (u16)mesh);
}

// N64 0x80005F5C: node_init(node, type, x, y, z) and sprite_init(part): a render node and its part record
// together.
void node_sprite_init(u32 node, u32 part, s8 type, f32 x, f32 y, f32 z) {
    node_init(node, type, x, y, z);
    sprite_init(part);
}

// N64 0x80005FA0: loads mesh file `mesh` into `part` (mesh_part_load_s16) and hangs it on `node`
// (node_attach_part(node, part, a3, a4, a5): a3 / a4 / a5 become node +0 / +4 / +8).
// Revenge: node_setup_part (0x80004BA8).
void node_setup_part(u32 node, u32 part, s16 mesh, u32 a3, u32 a4, u32 a5) {
    mesh_part_load_s16(part, mesh);
    node_attach_part(node, part, a3, a4, a5);
}

// N64 0x80006478: loads a texture file and a palette file into fresh heap buffers owned by `part`: for a nonzero
// id, file_lookup gives the file's size (info +8); the old buffer (+24 texture, +28 palette) is freed if there is
// one, a new one of that size is allocated and stored there, and the file is file_read'ed into it. file_lookup and
// file_read use separate 16-byte stack records (sp+64 / sp+48, and sp+32 shared by both loads).
// Revenge: texture_load (0x80004E08).
void texture_load(u32 part, s16 tex, s16 pal) {
    u32 io[4];  // sp+32: file_read's record, shared by both loads
    if (tex != 0) {
        u32 info[4];  // sp+64
        file_lookup(info, (u16)tex);
        u32 old = mem_u32(part + 24);
        if (old != 0)
            heap_free(old);
        u32 buf = heap_alloc(info[2]);
        mem_w32(part + 24, buf);
        file_read(io, (u16)tex, buf);
    }
    if (pal != 0) {
        u32 info[4];  // sp+48
        file_lookup(info, (u16)pal);
        u32 old = mem_u32(part + 28);
        if (old != 0)
            heap_free(old);
        u32 buf = heap_alloc(info[2]);
        mem_w32(part + 28, buf);
        file_read(io, (u16)pal, buf);
    }
}

// N64 0x80006584: loads the part's texture and palette files (texture_load), then builds its texture display list
// with material_dl_build(part, 1) (texture_load_bind passes 0).
void texture_load_bind_scenery(u32 part, s16 tex_file, s16 pal_file) {
    texture_load(part, tex_file, pal_file);
    material_dl_build(part, 1);
}
}  // namespace wt
