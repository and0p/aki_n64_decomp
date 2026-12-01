// Main segment 0x8000CEEC-0x8000E1D8: a sprite's texture overlaid from a texture / palette file pair, model meshes
// (load, free, the seam split of a part's vertices between three nodes), CI texture files and their load display
// lists, the triple-buffered vertex ring, binding a mesh to a render node, and camera_set_view. Static port from the
// asm, not yet run against a recording; nothing calls these yet.
#include "nm_funcs.h"
#include "nm_main_mesh_tex.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_texdl.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_GREYSCALE = 0x80047EB0,     // u16: 1 = palettes loaded from now on are greyed (tlut_greyscale). nm_hud_bars
                                  // and nm_match name it A_SFX_HOLD / A_GFX_BUSY; the greying is this file's reading.
    A_LIGHT_TINTED = 0x80047EB2,  // u16: 1 once light0_color_set ran, 0 after lights_init (nm_main_cam_material.cpp)
    A_CAM_PROJ = 0x80069850,      // f32[16]: perspective matrix (guPerspectiveF)
    A_CAM_VIEW = 0x80069890,      // f32[16]: look-at matrix (guLookAtF)
    A_CAM_EYE = 0x800698D0,       // f32[3]: last eye passed to the view builders
    A_VIEW_TARGET = 0x800698DC,    // f32[3]: last target
    A_MESH_HDR = 0x800698F0,      // mesh file buffer for mesh_load: +1 vertex count (bit 7 cleared), +2 triangles
};

// One 64-bit display-list command at `at`.
inline void gfx(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

inline void mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// A 4-bit palette index `base + n`, clamped to 15 (the sum is taken as a byte first).
inline u8 nibble_add(u8 base, u32 n) {
    u8 v = (u8)(base + n);
    if (v >= 16)
        v = 15;
    return v;
}

}  // namespace

// N64 0x8000CEEC: overlays texture file `tex_file` (a CI4 texture, 8-byte header: +2 1 = CI8, +6 / +7 log2
// width / height) on the sprite's own texture (+32, same header; +8 s16 the sprite width; +36 its 16-entry 5551
// palette), then copies palette entries from file `pal_file` into the sprite's palette. Nothing when either file
// is 0 or the sprite's texture is CI8. Both files are read into heap buffers and freed at the end. Only when the
// overlay's width matches the sprite's and the overlay is CI4, texel by texel (two per byte):
//  - mode 0: where the sprite's texel indexes a 0x0000 (transparent) palette entry, it becomes the overlay's
//    texel + `base` (clamped to 15);
//  - mode != 0: where the overlay's texel indexes a non-zero entry of the palette file, the sprite's texel
//    becomes the overlay's + `base` (clamped to 15).
// Then the palette: bytes from palette-file entry `first` to sprite entry `base`, `count` entries but at most
// (file size / 2) when the file size in bytes is below `count`, counted in bytes as a byte (2 * count & 0xFF), and
// at most up to the end of the 16 entries (32 - 2 * base; negative for base > 16, and then the copy loop would run
// on with an unsigned count). With 0x80047EB0 == 1 those entries are greyed (tlut_greyscale).
// No callers found in the main segment or the match overlay (a menu / create-a-wrestler path?).
void sprite_tex_overlay(u32 sprite, u16 tex_file, u16 pal_file, u8 base, u8 count, u8 first, u8 mode) {
    if (!(mem_u8(mem_u32(sprite + 32) + 2) != 1 && tex_file != 0))
        return;
    if (pal_file == 0)
        return;
    u32 info[4];
    u32 rd_tex[4], rd_pal[4];
    file_lookup(info, tex_file);
    u32 tex = heap_alloc(info[2]);
    file_read(rd_tex, tex_file, tex);
    file_lookup(info, pal_file);
    u32 pal = heap_alloc(info[2]);
    file_read(rd_pal, pal_file, pal);
    u32 w = 1u << (mem_u8(tex + 6) & 31);
    u32 h = 1u << (mem_u8(tex + 7) & 31);
    if ((s32)w == (s32)mem_s16(sprite + 8) && mem_u8(tex + 2) != 1) {
        u32 src = tex + 8;
        u32 tlut = mem_u32(sprite + 36);
        u32 dst = mem_u32(sprite + 32) + 8;
        for (u32 row = 0; row < h; row++) {
            for (u32 i = 0; i < (w >> 1); i++, dst++) {
                if (mode == 0) {
                    u32 d = mem_u8(dst);
                    if (mem_u16(tlut + 2 * (d >> 4)) == 0) {
                        u8 n = nibble_add(base, (u32)mem_u8(src) >> 4);
                        mem_w8(dst, (u8)((d & 0xF) | ((u32)n << 4)));
                        d = mem_u8(dst);
                    }
                    if (mem_u16(tlut + 2 * (d & 0xF)) == 0) {
                        u8 n = nibble_add(base, (u32)mem_u8(src) & 0xF);
                        mem_w8(dst, (u8)((d & 0xF0) | n));
                    }
                } else {
                    u32 hi = (u32)mem_u8(src) >> 4;
                    if (mem_u16(pal + 2 * hi) != 0) {
                        u8 n = nibble_add(base, hi);
                        mem_w8(dst, (u8)((mem_u8(dst) & 0xF) | ((u32)n << 4)));
                    }
                    u32 lo = (u32)mem_u8(src) & 0xF;
                    if (mem_u16(pal + 2 * lo) != 0) {
                        u8 n = nibble_add(base, lo);
                        mem_w8(dst, (u8)((mem_u8(dst) & 0xF0) | n));
                    }
                }
                src++;
            }
        }
        // The palette entries.
        u32 from = pal + 2u * first;
        u32 to = mem_u32(sprite + 36) + 2u * base;
        s32 size = (s32)info[2];  // the palette file's unpacked size (the second file_lookup)
        u32 cnt = count;
        if (size < (s32)(cnt & 0xFF))
            cnt = ((u32)size + ((u32)size >> 31)) >> 1;  // srl: size / 2
        cnt = (cnt & 0xFF) << 1;
        s32 room = 32 - 2 * (s32)base;
        s32 n = room;
        if ((s32)(cnt & 0xFF) < room)
            n = (s32)(cnt & 0xFF);
        s32 n16 = (s16)n;
        for (u32 i = 0; i < (u32)n16; i++)
            mem_w8(to + i, mem_u8(from + i));
        u32 tl = mem_u32(sprite + 36) + 2u * base;
        if (mem_u16(A_GREYSCALE) == 1)
            tlut_greyscale(tl, (u16)(n16 >> 1));
    }
    heap_free(pal);
    heap_free(tex);
}

// N64 0x8000D230: mirrors the sprite's texture (+32) left to right (tex_mirror_x). No callers found.
void sprite_flip_x(u32 sprite) { tex_mirror_x(mem_u32(sprite + 32)); }

// N64 0x8000D24C: sets a 184-byte display record's vertex load: +0 = 1, +44 = count, +46 = first index, +48 =
// verts + first * 16 (the first vertex), or 0 when count is 0.
void disp_rec_set_verts(u32 rec, u32 verts, s16 count, s16 first) {
    mem_w16(rec + 44, (u16)count);
    mem_w32(rec + 0, 1);
    mem_w16(rec + 46, (u16)first);
    if (count != 0)
        mem_w32(rec + 48, verts + (u32)((s32)first << 4));
    else
        mem_w32(rec + 48, 0);
}

// N64 0x8000D284: seam skinning of a model part (`part`: +2 s8 vertex count, +4 s8 count A, +5 s8 count B, +20
// its vertex buffer, +40 / +44 two extra display records, allocated here on first use with node_display_append(node)).
// The part's vertices are drawn in up to three loads chained through +8 of the node's display record (node +20):
//  - the node's own record: vertices from A + B on, count - (A + B), with the node's own matrix;
//  - record +44 (when B > 0): B vertices from index A, with node_b's matrix (record +4 = node_b);
//  - record +40 (when A > 0): A vertices from index 0, with node_a's matrix (record +4 = node_a).
// A record that is not used gets a zero-vertex load. The chain ends (+8 = 0) after the last one used.
// model_nodes_build calls it with fixed node pairs (bulk.toml).
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a) {
    u32 own = mem_u32(node + 20);
    if (mem_u32(part + 44) == 0)
        mem_w32(part + 44, node_display_append(node));
    if (mem_u32(part + 40) == 0)
        mem_w32(part + 40, node_display_append(node));
    u32 last = own;
    mem_w32(last + 8, 0);
    s32 a = mem_s8(part + 4);
    s32 b = mem_s8(part + 5);
    disp_rec_set_verts(last, mem_u32(part + 20), (s16)(mem_s8(part + 2) - (b + a)), (s16)(b + a));
    if (mem_s8(part + 5) > 0) {
        u32 r = mem_u32(part + 44);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 44) + 4, node_b);
        disp_rec_set_verts(mem_u32(part + 44), mem_u32(part + 20), mem_s8(part + 5), mem_s8(part + 4));
        last = r;
    } else {
        disp_rec_set_verts(mem_u32(part + 44), mem_u32(part + 20), 0, 0);
    }
    mem_w32(last + 8, 0);
    if (mem_s8(part + 4) > 0) {
        u32 r = mem_u32(part + 40);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 40) + 4, node_a);
        disp_rec_set_verts(mem_u32(part + 40), mem_u32(part + 20), mem_s8(part + 4), 0);
        last = r;
    } else {
        disp_rec_set_verts(mem_u32(part + 40), mem_u32(part + 20), 0, 0);
    }
    mem_w32(last + 8, 0);
}

// N64 0x8000D3F0: node +16 = buf. sub_8001D21C / sub_8001FFA8 call it on 220-byte nodes with one of two
// alternating buffers (0x8007C098 / 0x8007C1D8 indexed by a frame parity).
void node_buffer_set(u32 node, u32 buf) { mem_w32(node + 16, buf); }

// N64 0x8000D3F8: frees a node's buffers when `rec` is loaded (byte +0, cleared here): node +16 (heap_free, then
// 0), node_attach_display(node, 0); then rec +16 (when set: freed, and +16 / +20 / +24 / +28 all zeroed), else
// each of +20 / +24 / +28 freed unless rec +48 is set (shared buffers), and zeroed either way; then +32 and +36
// freed when set and zeroed. Called by wrestler_model_free and the arena / prop teardown functions.
void node_buffers_free(u32 node, u32 rec) {
    if (mem_u8(rec) == 0)
        return;
    mem_w8(rec, 0);
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
    }
    node_attach_display(node, 0);
    if (mem_u32(rec + 16) != 0) {
        heap_free(mem_u32(rec + 16));
        mem_w32(rec + 16, 0);
        mem_w32(rec + 20, 0);
        mem_w32(rec + 24, 0);
        mem_w32(rec + 28, 0);
    } else {
        if (mem_u32(rec + 20) != 0) {
            if (mem_u32(rec + 48) == 0)
                heap_free(mem_u32(rec + 20));
            mem_w32(rec + 20, 0);
        }
        if (mem_u32(rec + 24) != 0) {
            if (mem_u32(rec + 48) == 0)
                heap_free(mem_u32(rec + 24));
            mem_w32(rec + 24, 0);
        }
        if (mem_u32(rec + 28) != 0) {
            if (mem_u32(rec + 48) == 0)
                heap_free(mem_u32(rec + 28));
            mem_w32(rec + 28, 0);
        }
    }
    if (mem_u32(rec + 32) != 0) {
        heap_free(mem_u32(rec + 32));
        mem_w32(rec + 32, 0);
    }
    if (mem_u32(rec + 36) != 0) {
        heap_free(mem_u32(rec + 36));
        mem_w32(rec + 36, 0);
    }
}

// N64 0x8000D514: loads mesh file `file` into the fixed buffer 0x800698F0 and builds `mesh` (16 bytes: +0 1 =
// loaded, +1 s8 triangle count, +2 s8 vertex count, +4 vertex buffer, +8 display list, +12 the pool): the vertex
// count is the file's byte 1 with bit 7 cleared (written back), the triangle count its byte 2. Vertices (count *
// 16 bytes) and (triangles / 2 + 5) display-list commands come from `pool` (0 = the heap); mesh_verts_build fills
// the vertices, mesh_tris_build_b the display list. Called by scene_setup, arena_props_build and sub_80025C98.
// Byte +3 is never written here (nor by mesh_tris_build_b) but vtx_ring_draw / mesh_node_bind read it as the
// first-vertex index (display record +46); presumably 0 from static init (unverified).
void mesh_load(u32 mesh, u32 pool, u16 file) {
    u32 info[4];
    file_read(info, file, A_MESH_HDR);
    mem_w8(A_MESH_HDR + 1, mem_u8(A_MESH_HDR + 1) & 0x7F);
    mem_w8(mesh + 0, 1);
    mem_w8(mesh + 2, mem_u8(A_MESH_HDR + 1));
    u8 tris = mem_u8(A_MESH_HDR + 2);
    s32 verts = mem_s8(mesh + 2);
    mem_w32(mesh + 12, pool);
    mem_w8(mesh + 1, tris);
    if (verts > 0)
        mem_w32(mesh + 4, gfx_pool_take_vtx(pool, (u16)verts));
    s32 t = mem_s8(mesh + 1);
    if (t > 0) {
        // (t + sign bit) >> 1 with srl: t / 2 (t is positive here).
        u32 half = ((u32)t + ((u32)((u32)mem_u8(mesh + 1) << 24) >> 31)) >> 1;
        mem_w32(mesh + 8, gfx_pool_take_cmds(mem_u32(mesh + 12), (u16)(half + 5)));
    }
    if (mem_s8(mesh + 2) > 0)
        mesh_verts_build(mem_u32(mesh + 4), A_MESH_HDR);
    if (mem_s8(mesh + 1) > 0)
        mesh_tris_build_b(mesh, A_MESH_HDR);
}

// N64 0x8000D610: frees a mesh_load mesh when loaded (+0, cleared): its vertices (+4) and display list (+8) go
// back to the heap only when it had no pool (+12 0); both pointers and +12 are zeroed. (When +8 is 0, +12 is
// zeroed and +4 was already handled.) Called by models_reset, arena_props_free and sub_80025C98.
void mesh_free(u32 mesh) {
    if (mem_u8(mesh) == 0)
        return;
    mem_w8(mesh, 0);
    if (mem_u32(mesh + 4) != 0) {
        if (mem_u32(mesh + 12) == 0)
            heap_free(mem_u32(mesh + 4));
        mem_w32(mesh + 4, 0);
    }
    if (mem_u32(mesh + 8) == 0) {
        mem_w32(mesh + 12, 0);
        return;
    }
    if (mem_u32(mesh + 12) == 0)
        heap_free(mem_u32(mesh + 8));
    mem_w32(mesh + 8, 0);
    mem_w32(mesh + 12, 0);
}

// N64 0x8000D688: loads a CI texture file and its palette file into the heap and builds the 18-command display
// list that loads them (24 commands allocated). `tex` (20 bytes): +0 / +2 s16 width / height (1 << header bytes 6
// / 7), +4 the texture's unpacked size, +8 the display list, +12 the texture (8-byte header: +2 1 = CI8 else CI4,
// +4 cms, +5 cmt, +6 masks / log2 width, +7 maskt / log2 height; pixels from +8), +16 the palette. Nothing when
// either file number is 0. With 0x80047EB0 == 1 the palette is greyed (tlut_greyscale, file size / 2 entries).
// The list: render mode, combiner and cycle type (two-cycle with the 0x80047EB2 light tint), TLUT mode RGBA16,
// the palette load (16 colours for CI4, 256 for CI8), the texture as a 16-bit block load on tile 7, the render
// tile 0 and its size, G_ENDDL (gDPLoadTextureBlock(_4b) expanded by hand). Called by scene_setup (texture file
// n + 1 with palette file n), arena_props_build and sub_80025C98.
void tex_file_load(u32 tex, u16 tex_file, u16 pal_file) {
    if (!(tex_file != 0 && pal_file != 0))
        return;
    u32 info[4], info2[4], rd[4], rd2[4];
    file_lookup(info, tex_file);
    mem_w32(tex + 4, info[2]);
    u32 t = heap_alloc(info[2]);
    mem_w32(tex + 12, t);
    file_read(rd, tex_file, t);
    file_lookup(info2, pal_file);
    u32 p = heap_alloc(info2[2]);
    mem_w32(tex + 16, p);
    file_read(rd2, pal_file, p);
    if (mem_u16(A_GREYSCALE) == 1) {
        s32 sz = (s32)info2[2];
        tlut_greyscale(mem_u32(tex + 16), (u16)((sz + (s32)((u32)sz >> 31)) >> 1));
    }
    u32 dl = gfx_pool_take_cmds(0, 24);
    u32 c = dl + 8;
    u32 hdr = mem_u32(tex + 12);
    mem_w32(tex + 8, dl);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(tex + 0, (u16)(1u << (masks & 31)));
    mem_w16(tex + 2, (u16)(1u << (maskt & 31)));
    gfx(dl, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L render mode 0x0F0A7008
    if (mem_u16(A_LIGHT_TINTED) == 0) {
        gfx(c, 0xFC15FE2B, 0xFFFFF3F9);  // G_SETCOMBINE (one cycle)
        c += 8;
        gfx(c, 0xE3000A01, 0x00000000);  // G_SETOTHERMODE_H cycle type: G_CYC_1CYCLE
    } else {
        gfx(c, 0xFC15FEA3, 0xF00FF23F);  // G_SETCOMBINE (two cycles: the light tint)
        c += 8;
        gfx(c, 0xE3000A01, 0x00100000);  // G_SETOTHERMODE_H cycle type: G_CYC_2CYCLE
    }
    c += 8;
    gfx(c, 0xE3001001, 0x00008000);  // G_SETOTHERMODE_H G_TT_RGBA16
    c += 8;
    // G_SETTILE w1 bits: cmt << 18, maskt << 14, cms << 8, masks << 4.
    u32 wrap = ((cmt & 3) << 18) | (((maskt & 0xF) << 14) | 0x07000000u) | ((cms & 3) << 8) | ((masks & 0xF) << 4);
    u32 wrap0 = ((cmt & 3) << 18) | ((maskt & 0xF) << 14) | ((cms & 3) << 8) | ((masks & 0xF) << 4);
    bool ci8 = mem_u8(mem_u32(tex + 12) + 2) == 1;
    gfx(c, 0xFD100000, mem_u32(tex + 16) - 0x80000000u);  // G_SETTIMG RGBA 16b: the palette, physical
    c += 8;
    gfx(c, 0xE8000000, 0);                                 // G_RDPTILESYNC
    c += 8;
    gfx(c, 0xF5000100, 0x07000000);                        // G_SETTILE tile 7, tmem 0x100 (TLUT area)
    c += 8;
    gfx(c, 0xE6000000, 0);                                 // G_RDPLOADSYNC
    c += 8;
    gfx(c, 0xF0000000, ci8 ? 0x073FC000 : 0x0703C000);     // G_LOADTLUT tile 7: 256 / 16 colours
    c += 8;
    gfx(c, 0xE7000000, 0);                                 // G_RDPPIPESYNC
    c += 8;
    gfx(c, 0xFD500000, mem_u32(tex + 12) + 0x80000008u);   // G_SETTIMG CI 16b: pixels after the header, physical
    c += 8;
    gfx(c, 0xF5500000, wrap);                              // G_SETTILE CI 16b tile 7 (load tile)
    c += 8;
    gfx(c, 0xE6000000, 0);                                 // G_RDPLOADSYNC
    c += 8;
    // G_LOADBLOCK tile 7: lrs = min(texels in 16-bit words - 1, 2047), dxt = CALC_DXT (2048 + per - 1) / per with
    // per = the width in 64-bit words (w / 16 for CI4, w / 8 for CI8; 0 or less gives 2048).
    s32 w = mem_s16(tex + 0);
    s32 per = ci8 ? (w < 0 ? w + 7 : w) >> 3 : (w < 0 ? w + 15 : w) >> 4;
    s32 dxt_num = per > 0 ? per + 2047 : 2048;
    w = mem_s16(tex + 0);
    s32 area = (s32)((u32)w * (u32)(s32)mem_s16(tex + 2));
    s32 lrs = ci8 ? ((area + 1) >> 1) - 1 : ((area + 3) >> 2) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    u32 hi = ((u32)(lrs & 0xFFF) << 12) | 0x07000000u;
    s32 per2 = ci8 ? (w < 0 ? w + 7 : w) >> 3 : (w < 0 ? w + 15 : w) >> 4;
    u32 dxt = per2 > 0 ? (u32)((dxt_num / per2) & 0xFFF) : (u32)(dxt_num & 0xFFF);
    gfx(c, 0xF3000000, hi | dxt);
    c += 8;
    gfx(c, 0xE7000000, 0);  // G_RDPPIPESYNC
    c += 8;
    if (!ci8) {
        // G_SETTILE CI 4b tile 0 (render tile), line = ((((s16)w >> 1) + 7) >> 3) 64-bit words. w1 first.
        mem_w32(c + 4, wrap0);
        s32 half = (s32)(s16)mem_u16(tex + 0) >> 1;
        mem_w32(c, ((u32)(((half + 7) >> 3) & 0x1FF) << 9) | 0xF5400000u);
    } else {
        // G_SETTILE CI 8b tile 0 (render tile), line = (w + 7) >> 3 64-bit words. w1 first.
        s32 w8 = mem_s16(tex + 0);
        mem_w32(c + 4, wrap0);
        mem_w32(c, ((u32)(((w8 + 7) >> 3) & 0x1FF) << 9) | 0xF5480000u);
    }
    c += 8;
    // G_SETTILESIZE tile 0: (0, 0)-((w - 1) << 2, (h - 1) << 2).
    mem_w32(c, 0xF2000000);
    s32 tw = mem_s16(tex + 0);
    s32 th = mem_s16(tex + 2);
    mem_w32(c + 4, ((u32)(((tw - 1) << 2) & 0xFFF) << 12) | (u32)(((th - 1) << 2) & 0xFFF));
    c += 8;
    gfx(c, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x8000DD30: frees a tex_file_load texture when loaded (+4, the size, cleared): the display list (+8), the
// texture (+12) and the palette (+16), each freed and zeroed when set. Called by models_reset, arena_props_free
// and sub_80025C98.
void tex_file_free(u32 tex) {
    if (mem_u32(tex + 4) == 0)
        return;
    mem_w32(tex + 4, 0);
    if (mem_u32(tex + 8) != 0) {
        heap_free(mem_u32(tex + 8));
        mem_w32(tex + 8, 0);
    }
    if (mem_u32(tex + 12) != 0) {
        heap_free(mem_u32(tex + 12));
        mem_w32(tex + 12, 0);
    }
    if (mem_u32(tex + 16) != 0) {
        heap_free(mem_u32(tex + 16));
        mem_w32(tex + 16, 0);
    }
}

// N64 0x8000DDA4: sets up a vertex ring (36 bytes): +0 s16 1 (in use), +2 s16 0 (the current slot), +4 192
// vertices from the heap with +8 / +12 / +16 pointing at its three 64-vertex (1024-byte) thirds, +20 12 display-
// list commands from the heap with +24 / +28 / +32 pointing at its three 4-command (32-byte) slots.
// Called by scene_setup (records at 0x800765A0) and arena_props_build.
void vtx_ring_init(u32 ring) {
    mem_w16(ring + 0, 1);
    mem_w16(ring + 2, 0);
    mem_w32(ring + 4, gfx_pool_take_vtx(0, 192));
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 8 + 4 * i, mem_u32(ring + 4) + (i << 10));
    mem_w32(ring + 20, gfx_pool_take_cmds(0, 12));
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 24 + 4 * i, mem_u32(ring + 20) + (i << 5));
}

// N64 0x8000DE40: frees a vertex ring (vtx_ring_init) when in use (+0, cleared before the first free): the
// vertices (+4) and their three slot pointers, the display lists (+20) and theirs, all zeroed. The name came from
// Revenge by call graph; it frees a vertex ring, not a scene node. Called by models_reset and arena_props_free.
void node_free(u32 ring) {
    if (mem_u16(ring) == 0)
        return;
    mem_w16(ring, 0);
    heap_free(mem_u32(ring + 4));
    mem_w32(ring + 4, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 8 + 4 * i, 0);
    heap_free(mem_u32(ring + 20));
    mem_w32(ring + 20, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 24 + 4 * i, 0);
}

// N64 0x8000DEC4: draws `mesh` (mesh_load) on `node` through the vertex ring: steps the ring's slot (+2, (slot +
// 1) % 3), copies the mesh's vertices (+4, +2 s8 count x 16 bytes) into that slot's buffer, writes that slot's
// display list as G_DL to the texture's list (tex_file_load, +8), G_DL to the mesh's list (+8), G_ENDDL, then binds
// the node: +12 = the copied vertices, node_attach_display(node, mesh +2 s8), and in its display record (+20) +48
// the vertices, +44 / +46 the mesh's s8 +2 / +3 (vertex count / first), +52 the slot's display list; then queues
// the node (draw_list_add_unique). Three slots so the RSP can still read the previous frames' copies (a guess).
// Called by scene_draw (nodes at 0x80091CC0) and sub_80025C98.
void vtx_ring_draw(u32 ring, u32 node, u32 mesh, u32 tex) {
    s32 next = (s16)(u16)(mem_u16(ring + 2) + 1);
    next = next % 3;
    mem_w16(ring + 2, (u16)next);
    u32 buf = mem_u32(ring + 8 + (u32)((s32)(s16)next << 2));
    mem_copy(mem_u32(mesh + 4), buf, (u32)((s32)mem_s8(mesh + 2) << 4));
    u32 dl = mem_u32(ring + 24 + (u32)((s32)mem_s16(ring + 2) << 2));
    gfx(dl, 0xDE000000, mem_u32(tex + 8) - 0x80000000u);   // G_DL (push): the texture load list
    gfx(dl + 8, 0xDE000000, mem_u32(mesh + 8) - 0x80000000u);  // G_DL (push): the mesh's triangles
    gfx(dl + 16, 0xDF000000, 0);                               // G_ENDDL
    mem_w32(node + 12, buf);
    node_attach_display(node, mem_s8(mesh + 2));
    u32 rec = mem_u32(node + 20);
    mem_w32(rec + 48, buf);
    mem_w16(rec + 44, (u16)(s16)mem_s8(mesh + 2));
    mem_w16(rec + 46, (u16)(s16)mem_s8(mesh + 3));
    mem_w32(rec + 52, mem_u32(ring + 24 + (u32)((s32)mem_s16(ring + 2) << 2)));
    draw_list_add_unique(node);
}

// N64 0x8000E014: binds `mesh` (mesh_load) to `node` directly: node +12 = its vertices (+4),
// node_attach_display(node, mesh +2 s8), and in the node's display record (+20) +48 the vertices, +44 / +46 the
// mesh's s8 +2 / +3, +52 = rec +24 (a display list); then queues the node. scene_draw passes `rec` from 52-byte
// records at 0x800A4050 (the size of a HUD sprite record, whose +24 is its per-frame display list; a guess).
void mesh_node_bind(u32 node, u32 rec, u32 mesh) {
    mem_w32(node + 12, mem_u32(mesh + 4));
    node_attach_display(node, mem_s8(mesh + 2));
    u32 d = mem_u32(node + 20);
    mem_w32(d + 48, mem_u32(mesh + 4));
    mem_w16(d + 44, (u16)(s16)mem_s8(mesh + 2));
    mem_w16(d + 46, (u16)(s16)mem_s8(mesh + 3));
    mem_w32(d + 52, mem_u32(rec + 24));
    draw_list_add_unique(node);
}

// N64 0x8000E098: sets camera `cam`'s view with no roll: remembers eye / target at 0x800698D0 / 0x800698DC, the
// projection guPerspectiveF(33 degrees, 4:3 (0x3FAAAAAB), near 16, far 8192, scale 1) into 0x80069850, the view
// guLookAtF(eye, target, up (0, 1, 0)) into 0x80069890; camera_viewproj_set forms the view-projection product,
// camera_persp_norm_set stores perspNorm in the camera record (+4). camera_view_build (0x8000E1D8) without the roll and
// the horizon, and without the draw counter. Called by match_setup.
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz) {
    mem_wf32(A_CAM_EYE, ex);
    mem_wf32(A_CAM_EYE + 4, ey);
    mem_wf32(A_CAM_EYE + 8, ez);
    mem_wf32(A_VIEW_TARGET, tx);
    mem_wf32(A_VIEW_TARGET + 4, ty);
    mem_wf32(A_VIEW_TARGET + 8, tz);
    f32 proj[16];
    u16 persp_norm = 0;
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 16.0f, 8192.0f, 1.0f);
    mtx_store(A_CAM_PROJ, proj);
    f32 view[16];
    mtx_look_at(view, ex, ey, ez, tx, ty, tz, 0.0f, 1.0f, 0.0f);
    mtx_store(A_CAM_VIEW, view);
    camera_viewproj_set(cam, A_CAM_PROJ, A_CAM_VIEW);
    camera_persp_norm_set(cam, persp_norm);
}

}  // namespace nm
