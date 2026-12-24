// wm_main_mesh_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_mesh_tex.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// One 64-bit display-list command at `at` (static helper, no N64 address: No Mercy's file keeps it in its
// anonymous namespace).
static inline void gfx(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// Copies a host f32[16] into RDRAM at `addr` (static helper, no N64 address): the gu* builders' stubs fill host
// matrices, the asm has them build straight into the image.
static inline void mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// A 4-bit palette index `base + n`, clamped to 15 when the sum's low byte is 16 or more (static helper, no N64
// address: No Mercy's file keeps it in its anonymous namespace). The asm keeps the unclamped sum in a register, but
// only its low byte ever reaches memory (sb), so the u8 result is the same.
static inline u8 nibble_add(u8 base, u32 n) {
    u8 v = (u8)(base + n);
    if (v >= 16)
        v = 15;
    return v;
}

// N64 0x8000C490: overlays texture file `tex_file` (a CI4 texture, 8-byte header: +2 1 = CI8, +6 / +7 log2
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
// at most up to the end of the 16 entries (32 - 2 * base). With A_TLUT_GREYSCALE == 1 those entries are greyed
// (tlut_greyscale, No Mercy's tlut_greyscale).
// No Mercy: sprite_tex_overlay (0x8000CEEC). No difference found (addresses only; heap free and the greying are
// still heap_free / tlut_greyscale in this game's symbols).
void sprite_tex_overlay(u32 sprite, u16 tex_file, u16 pal_file, u8 base, u8 count, u8 first, u8 mode) {
    if (!(mem_u8(mem_u32(sprite + 32) + 2) != 1 && tex_file != 0))
        return;
    if (pal_file == 0)
        return;
    u32 info[4];  // sp+16: file_lookup's record, reused for both files (+8 the unpacked size)
    u32 rd_tex[4], rd_pal[4];  // sp+32 / sp+48: file_read's records
    file_lookup(info, tex_file);
    u32 tex = heap_alloc(info[2]);
    file_read(rd_tex, tex_file, tex);
    file_lookup(info, pal_file);
    u32 pal = heap_alloc(info[2]);
    file_read(rd_pal, pal_file, pal);
    u32 w = 1u << (mem_u8(tex + 6) & 31);  // sllv: low 5 bits of the shift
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
        for (u32 i = 0; i < (u32)n16; i++)  // sltu: a negative count runs on as unsigned
            mem_w8(to + i, mem_u8(from + i));
        u32 tl = mem_u32(sprite + 36) + 2u * base;
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(tl, (u16)(n16 >> 1));  // greys the copied entries (No Mercy's tlut_greyscale)
    }
    heap_free(pal);  // heap free
    heap_free(tex);  // heap free
}

// N64 0x8000C7D4: mirrors the sprite's texture (+32) left to right (tex_mirror_x). model_build_textures calls it twice.
// No Mercy: sprite_flip_x (0x8000D230). No difference found.
void sprite_flip_x(u32 sprite) { tex_mirror_x(mem_u32(sprite + 32)); }

// N64 0x8000C7F0: seam skinning of a model part (`part`: +2 s8 vertex count, +4 s8 count A, +5 s8 count B, +20
// its vertex buffer, +40 / +44 two extra display records, allocated here on first use with node_display_append(node)).
// The part's vertices are drawn in up to three loads chained through +8 of the node's display record (node +20):
//  - the node's own record: vertices from A + B on, count - (A + B), with the node's own matrix;
//  - record +44 (when B > 0): B vertices from index A, with node_b's matrix (record +4 = node_b);
//  - record +40 (when A > 0): A vertices from index 0, with node_a's matrix (record +4 = node_a).
// A record that is not used gets a zero-vertex load. The chain ends (+8 = 0) after the last one used.
// Each load sets the record's +0 = 1, +44 s16 count, +46 s16 first, +48 = verts + first * 16 (0 when the count's
// low 16 bits are 0).
// No Mercy: mesh_split_seam (0x8000D284). No Mercy calls disp_rec_set_verts (0x8000D24C) for each load; here the
// same stores are inlined (this game has no such function), so the order of the +0 / +44 / +46 stores differs.
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a) {
    u32 own = mem_u32(node + 20);
    if (mem_u32(part + 44) == 0)
        mem_w32(part + 44, node_display_append(node));
    if (mem_u32(part + 40) == 0)
        mem_w32(part + 40, node_display_append(node));
    u32 last = own;
    mem_w32(last + 8, 0);
    // The node's own record: count - (A + B) vertices from A + B.
    {
        s32 total = mem_s8(part + 2);
        s32 b = mem_s8(part + 5);
        s32 a = mem_s8(part + 4);
        u32 verts = mem_u32(part + 20);
        mem_w32(last + 0, 1);
        s32 cnt = total - (b + a);
        s32 first_v = b + a;
        mem_w16(last + 44, (u16)cnt);
        mem_w16(last + 46, (u16)first_v);
        if ((u16)cnt != 0)
            mem_w32(last + 48, verts + (u32)((s32)(s16)first_v << 4));
        else
            mem_w32(last + 48, 0);
    }
    // Record +44: B vertices from A, on node_b.
    if (mem_s8(part + 5) > 0) {
        u32 r = mem_u32(part + 44);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 44) + 4, node_b);
        last = r;
        s32 b = mem_s8(part + 5);
        s32 a = mem_s8(part + 4);
        u32 rec = mem_u32(part + 44);
        u32 verts = mem_u32(part + 20);
        mem_w16(rec + 44, (u16)b);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 46, (u16)a);
        if ((u16)b != 0)
            mem_w32(rec + 48, verts + (u32)((s32)(s16)a << 4));
        else
            mem_w32(rec + 48, 0);
    } else {
        u32 rec = mem_u32(part + 44);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 0);
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, 0);
    }
    mem_w32(last + 8, 0);
    // Record +40: A vertices from 0, on node_a.
    if (mem_s8(part + 4) > 0) {
        u32 r = mem_u32(part + 40);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 40) + 4, node_a);
        last = r;
        s32 a = mem_s8(part + 4);
        u32 rec = mem_u32(part + 40);
        u32 verts = mem_u32(part + 20);
        mem_w16(rec + 44, (u16)a);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 46, 0);
        if ((u16)a != 0)
            mem_w32(rec + 48, verts);
        else
            mem_w32(rec + 48, 0);
    } else {
        u32 rec = mem_u32(part + 40);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 0);
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, 0);
    }
    mem_w32(last + 8, 0);
}

// N64 0x8000C9E8: frees a node's buffers when `rec` is loaded (byte +0, cleared here): node +16 (heap free, then
// 0), node_attach_display(node, 0); then rec +16 (when set: freed, and +16 / +20 / +24 / +28 all zeroed), else
// each of +20 / +24 / +28 freed unless rec +48 (their pool) is set, and zeroed either way; then +32 and +36
// freed when set and zeroed.
// No Mercy: node_buffers_free (0x8000D3F8). No difference found.
void node_buffers_free(u32 node, u32 rec) {
    if (mem_u8(rec) == 0)
        return;
    mem_w8(rec, 0);
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));  // heap free
        mem_w32(node + 16, 0);
    }
    node_attach_display(node, 0);
    if (mem_u32(rec + 16) != 0) {
        heap_free(mem_u32(rec + 16));  // heap free
        mem_w32(rec + 16, 0);
        mem_w32(rec + 20, 0);
        mem_w32(rec + 24, 0);
        mem_w32(rec + 28, 0);
    } else {
        if (mem_u32(rec + 20) != 0) {
            if (mem_u32(rec + 48) == 0)
                heap_free(mem_u32(rec + 20));  // heap free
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

// N64 0x8000CB04: loads mesh file `file` into the fixed buffer 0x8005AAE0 and builds `mesh` (16 bytes: +0 1 =
// loaded, +1 s8 triangle count, +2 s8 vertex count, +4 vertex buffer, +8 display list, +12 the pool): the vertex
// count is the file's byte 1 with bit 7 cleared (written back), the triangle count its byte 2. Vertices (count *
// 16 bytes) and (triangles / 2 + 5) display-list commands come from `pool` (0 = the heap); mesh_verts_build fills
// the vertices, mesh_tris_build_b the display list. Byte +3 is never written here.
// No Mercy: mesh_load (0x8000D514). No difference found (the buffer is 0x8005AAE0, No Mercy's 0x800698F0).
void mesh_load(u32 mesh, u32 pool, s16 file) {
    u32 info[4];  // sp+16: file_read's record
    file_read(info, (u16)file, 0x8005AAE0);  // mesh file buffer (No Mercy's A_MESH_HDR)
    mem_w8(0x8005AAE1, mem_u8(0x8005AAE1) & 0x7F);
    mem_w8(mesh + 0, 1);
    mem_w8(mesh + 2, mem_u8(0x8005AAE1));
    u8 tris = mem_u8(0x8005AAE2);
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
        mesh_verts_build(mem_u32(mesh + 4), 0x8005AAE0);
    if (mem_s8(mesh + 1) > 0)
        mesh_tris_build_b(mesh, 0x8005AAE0);
}

// N64 0x8000CC00: frees a mesh_load mesh when loaded (+0, cleared): its vertices (+4) and display list (+8) go
// back to the heap only when it had no pool (+12 0); both pointers and +12 are zeroed. (When +8 is 0, +12 is
// zeroed and +4 was already handled.)
// No Mercy: mesh_free (0x8000D610). No difference found.
void mesh_free(u32 mesh) {
    if (mem_u8(mesh) == 0)
        return;
    mem_w8(mesh, 0);
    if (mem_u32(mesh + 4) != 0) {
        if (mem_u32(mesh + 12) == 0)
            heap_free(mem_u32(mesh + 4));  // heap free
        mem_w32(mesh + 4, 0);
    }
    if (mem_u32(mesh + 8) == 0) {
        mem_w32(mesh + 12, 0);
        return;
    }
    if (mem_u32(mesh + 12) == 0)
        heap_free(mem_u32(mesh + 8));  // heap free
    mem_w32(mesh + 8, 0);
    mem_w32(mesh + 12, 0);
}

// N64 0x8000CC78: loads a CI texture file and its palette file into the heap and builds the 18-command display
// list that loads them (24 commands allocated). `tex` (20 bytes): +0 / +2 s16 width / height (1 << header bytes 6
// / 7), +4 the texture's unpacked size, +8 the display list, +12 the texture (8-byte header: +2 1 = CI8 else CI4,
// +4 cms, +5 cmt, +6 masks / log2 width, +7 maskt / log2 height; pixels from +8), +16 the palette. Nothing when
// either file number is 0. With A_TLUT_GREYSCALE == 1 the palette is greyed (tlut_greyscale, file size / 2 entries).
// The list: render mode, combiner and cycle type (two-cycle with the 0x800413A2 light tint), TLUT mode RGBA16,
// the palette load (16 colours for CI4, 256 for CI8), the texture as a 16-bit block load on tile 7, the render
// tile 0 and its size, G_ENDDL (gDPLoadTextureBlock(_4b) expanded by hand).
// No Mercy: tex_file_load (0x8000D688). No difference found (the tinted flag is 0x800413A2, No Mercy's 0x80047EB2).
void tex_file_load(u32 tex, s16 tex_file, s16 pal_file) {
    if (!(tex_file != 0 && pal_file != 0))
        return;
    u32 info[4], info2[4], rd[4], rd2[4];  // sp+16 / sp+32: file_lookup's records; sp+48 / sp+64: file_read's
    file_lookup(info, (u16)tex_file);
    mem_w32(tex + 4, info[2]);
    u32 t = heap_alloc(info[2]);
    mem_w32(tex + 12, t);
    file_read(rd, (u16)tex_file, t);
    file_lookup(info2, (u16)pal_file);
    u32 p = heap_alloc(info2[2]);
    mem_w32(tex + 16, p);
    file_read(rd2, (u16)pal_file, p);
    if (mem_u16(A_TLUT_GREYSCALE) == 1) {
        s32 sz = (s32)info2[2];
        tlut_greyscale(mem_u32(tex + 16), (u16)((sz + (s32)((u32)sz >> 31)) >> 1));  // greys the palette
    }
    u32 dl = gfx_pool_take_cmds(0, 24);
    u32 c = dl + 8;
    u32 hdr = mem_u32(tex + 12);
    mem_w32(tex + 8, dl);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(tex + 0, (u16)(1u << (masks & 31)));  // sllv: low 5 bits of the shift
    mem_w16(tex + 2, (u16)(1u << (maskt & 31)));
    gfx(dl, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L render mode 0x0F0A7008
    if (mem_u16(0x800413A2) == 0) {  // lights tinted flag (No Mercy's A_LIGHT_TINTED)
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
    u32 dxt = per2 > 0 ? (u32)(WM_DIV(dxt_num, per2) & 0xFFF) : (u32)(dxt_num & 0xFFF);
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

// N64 0x8000D320: frees a tex_file_load texture when loaded (+4, the size, cleared): the display list (+8), the
// texture (+12) and the palette (+16), each freed and zeroed when set.
// No Mercy: tex_file_free (0x8000DD30). No difference found.
void tex_file_free(u32 tex) {
    if (mem_u32(tex + 4) == 0)
        return;
    mem_w32(tex + 4, 0);
    if (mem_u32(tex + 8) != 0) {
        heap_free(mem_u32(tex + 8));  // heap free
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

// N64 0x8000D394: sets up a vertex ring (36 bytes): +0 s16 1 (in use), +2 s16 0 (the current slot), +4 192
// vertices from the heap with +8 / +12 / +16 pointing at its three 64-vertex (1024-byte) thirds, +20 12 display-
// list commands from the heap with +24 / +28 / +32 pointing at its three 4-command (32-byte) slots.
// No Mercy: vtx_ring_init (0x8000DDA4). No difference found.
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

// N64 0x8000D430: frees a vertex ring (vtx_ring_init) when in use (+0, cleared before the first free): the
// vertices (+4) and their three slot pointers, the display lists (+20) and theirs, all zeroed.
// No Mercy: vtx_ring_free (0x8000DE40). No difference found.
void vtx_ring_free(u32 ring) {
    if (mem_u16(ring) == 0)
        return;
    mem_w16(ring, 0);
    heap_free(mem_u32(ring + 4));  // heap free
    mem_w32(ring + 4, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 8 + 4 * i, 0);
    heap_free(mem_u32(ring + 20));  // heap free
    mem_w32(ring + 20, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(ring + 24 + 4 * i, 0);
}

// N64 0x8000D4B4: draws `mesh` (mesh_load) on `node` through the vertex ring: steps the ring's slot (+2, (slot +
// 1) % 3), copies the mesh's vertices (+4, +2 s8 count x 16 bytes) into that slot's buffer, writes that slot's
// display list as G_DL to the texture's list (tex_file_load, +8), G_DL to the mesh's list (+8), G_ENDDL, then binds
// the node: +12 = the copied vertices, node_attach_display(node, mesh +2 s8), and in its display record (+20) +48
// the vertices, +44 / +46 the mesh's s8 +2 / +3 (vertex count / first), +52 the slot's display list; then queues
// the node (draw_list_add_unique).
// No Mercy: vtx_ring_draw (0x8000DEC4). No difference found.
void vtx_ring_draw(u32 ring, u32 node, u32 mesh, u32 tex) {
    s32 next = (s16)(u16)(mem_u16(ring + 2) + 1);
    next = next % 3;  // signed remainder by a constant (multiply by 0x55555556), no trap
    mem_w16(ring + 2, (u16)next);
    u32 buf = mem_u32(ring + 8 + (u32)((s32)(s16)next << 2));
    mem_copy(mem_u32(mesh + 4), buf, (u32)((s32)mem_s8(mesh + 2) << 4));
    u32 dl = mem_u32(ring + 24 + (u32)((s32)mem_s16(ring + 2) << 2));
    gfx(dl, 0xDE000000, mem_u32(tex + 8) - 0x80000000u);       // G_DL (push): the texture load list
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

// N64 0x8000D604: sets camera `cam`'s view with no roll: remembers eye / target at 0x8005AAC0 / 0x8005AACC, the
// projection guPerspectiveF(33 degrees, 4:3 (0x3FAAAAAB), near 16, far 8192, scale 1) into 0x8005AA40, the view
// guLookAtF(eye, target, up (0, 1, 0)) into 0x8005AA80; camera_viewproj_set forms the view-projection product,
// camera_persp_norm_set stores perspNorm in the camera record (+4). camera_view_build (0x8000D744) without the
// roll and the horizon, and without the view counter.
// No Mercy: camera_set_view (0x8000E098). No difference found (addresses only).
void camera_set_view(u32 cam, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz) {
    mem_wf32(0x8005AAC0, ex);  // last eye (No Mercy's A_CAM_EYE)
    mem_wf32(0x8005AAC4, ey);
    mem_wf32(0x8005AAC8, ez);
    mem_wf32(0x8005AACC, tx);  // last target (No Mercy's A_VIEW_TARGET)
    mem_wf32(0x8005AAD0, ty);
    mem_wf32(0x8005AAD4, tz);
    f32 proj[16];
    u16 persp_norm = 0;  // sp+40
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 16.0f, 8192.0f, 1.0f);
    mtx_store(0x8005AA40, proj);  // perspective matrix (No Mercy's A_CAM_PROJ)
    f32 view[16];
    mtx_look_at(view, ex, ey, ez, tx, ty, tz, 0.0f, 1.0f, 0.0f);
    mtx_store(0x8005AA80, view);  // look-at matrix (No Mercy's A_CAM_VIEW)
    camera_viewproj_set(cam, 0x8005AA40, 0x8005AA80);
    camera_persp_norm_set(cam, persp_norm);
}

// N64 0x8000C9E0: stores `value` in word +16 of `node` (a node's display list word, No Mercy's NODE_DL).
// No Mercy: node_buffer_set (0x8000D3F0).
void node_buffer_set(u32 node, u32 value) {
    mem_w32(node + 16, value);
}

}  // namespace wm2000
