// rv_main_object_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_object_fx.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80011460: writes at `dl` the set-up for one CI4 texture with a 16-colour palette from texture record `tex`
// ({u32 image header pointer, u32 palette pointer}; header bytes 4-7 = cms, cmt, log2 w, log2 h, image at header +8).
// Returns the G_ENDDL slot, which the caller (object_fx_draw) writes over to carry on the list.
// - render mode 0x00504340; gDPSetAlphaCompare(G_AC_DITHER) unless kind is 6 (then no alpha compare command at all);
//   combine mode 0xFC119623 / 0xFF2FFFFF.
// - palette: SetTextureImage (RGBA16, physical address = palette - 0x80000000), tile sync, SetTile tile 7 at tmem
//   0x100, load sync, LoadTLUT (tile 7, 16 colours), pipe sync.
// - image: SetTextureImage (CI16, header + 8 physical), SetTile tile 7, load sync, LoadBlock with dxt, pipe sync,
//   SetTile tile 0 (CI4, line ((w / 2) + 7) / 8), SetTileSize, G_ENDDL.
// No Mercy: dl_load_ci4_texture (0x80023250). Kind 6 gets no alpha compare command (No Mercy writes G_AC_NONE), the
// test is kind != 6 (not kind < 6), and there is no gDPSetCycleType. The loads are inline (No Mercy's
// put_ci4_load) and the addresses are made physical by subtracting 0x80000000 inline, not by virt_to_phys.
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind) {
    u32 header = mem_u32(tex);
    u32 cms = mem_u8(header + 4);
    u32 cmt = mem_u8(header + 5);
    u32 log2w = mem_u8(header + 6);
    u32 log2h = mem_u8(header + 7);
    u32 width = 1u << (log2w & 31);   // sllv
    u32 height = 1u << (log2h & 31);
    mem_w32(dl + 4, 0x00504340);
    mem_w32(dl + 0, 0xE200001C);                     // gDPSetRenderMode
    u32 p = dl + 8;
    if (kind != 6) {
        mem_w32(p + 0, 0xE2001E01);                  // gDPSetAlphaCompare(G_AC_DITHER)
        mem_w32(p + 4, 3);
        p += 8;
    }
    mem_w32(p + 0, 0xFC119623);                      // gDPSetCombineMode
    mem_w32(p + 4, 0xFF2FFFFF);
    p += 8;
    mem_w32(p + 0, 0xFD100000);                      // gDPSetTextureImage(RGBA, 16b, 1): the palette
    mem_w32(p + 4, mem_u32(tex + 4) - 0x80000000u);
    p += 8;
    mem_w32(p + 0, 0xE8000000);                      // gDPTileSync
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 0, 0xF5000100);                      // gDPSetTile tile 7, tmem 0x100
    mem_w32(p + 4, 0x07000000);
    p += 8;
    mem_w32(p + 0, 0xE6000000);                      // gDPLoadSync
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 0, 0xF0000000);                      // gDPLoadTLUTCmd(tile 7, 15)
    mem_w32(p + 4, 0x0703C000);
    p += 8;
    mem_w32(p + 0, 0xE7000000);                      // gDPPipeSync
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 0, 0xFD500000);                      // gDPSetTextureImage(CI, 16b, 1): the image
    mem_w32(p + 4, header + 0x80000008u);            // header + 8, physical (wraps in 32 bits)
    p += 8;
    u32 tile_w1 = ((cmt & 3) << 18) | ((log2h & 0xF) << 14) | ((cms & 3) << 8) | ((log2w & 0xF) << 4);
    mem_w32(p + 0, 0xF5500000);                      // gDPSetTile(CI, 16b) tile 7
    mem_w32(p + 4, tile_w1 | 0x07000000);
    p += 8;
    mem_w32(p + 0, 0xE6000000);                      // gDPLoadSync
    mem_w32(p + 4, 0);
    p += 8;
    // gDPLoadBlock tile 7: texels - 1 (capped at 2047) and dxt = 2048 + words - 1 over words (16 texels a word).
    u32 words = width >> 4;
    u32 dxt_num = 2048;
    if (words != 0)
        dxt_num = words + 2047;
    u32 texels = ((width * height + 3) >> 2) - 1;
    if (!(texels < 2048))
        texels = 2047;
    u32 block_w1 = ((texels & 0xFFF) << 12) | 0x07000000;
    u32 dxt = words != 0 ? (RV_DIVU(dxt_num, words) & 0xFFF) : (dxt_num & 0xFFF);
    mem_w32(p + 0, 0xF3000000);
    mem_w32(p + 4, block_w1 | dxt);
    p += 8;
    mem_w32(p + 0, 0xE7000000);                      // gDPPipeSync
    mem_w32(p + 4, 0);
    p += 8;
    mem_w32(p + 0, ((((width >> 1) + 7) >> 3) & 0x1FF) << 9 | 0xF5400000);  // gDPSetTile(CI, 4b) tile 0
    mem_w32(p + 4, tile_w1);
    p += 8;
    mem_w32(p + 0, 0xF2000000);                      // gDPSetTileSize tile 0
    mem_w32(p + 4, ((((width - 1) << 2) & 0xFFF) << 12) | (((height - 1) << 2) & 0xFFF));
    p += 8;
    mem_w32(p + 0, 0xDF000000);                      // G_ENDDL
    mem_w32(p + 4, 0);
    return p;
}

// N64 0x80011764: draws object `obj`'s effect sprite. Its effect record (16 bytes at 0x8005AAA0 + 16 x obj: +0 u32[3]
// display-list buffers, +12 u8 buffer index, +13 u8 kind, +14 u8 frame, +15 s8 wait) counts the wait down; while it
// is still >= 0 nothing changes. Otherwise a new list is built in the current buffer:
// - frames left (frame < 0x80036DEC[kind]): the primitive colour (G_SETPRIMCOLOR), from the kind tables
//   0x80036DFC / E04 / E0C / E14 (r, g, b, a), or with A_TLUT_GREYSCALE == 1 0xFFFFFF7F for kind 6 and 0x7F7F7F7F
//   otherwise; the texture of frame 0x80036DF4[kind] + frame (record at 0x8005B220 + 8 x that) through
//   dl_load_ci4_texture; then shading off, TLUT mode 0xC000, the 4 vertices at the pointer 0x8005B218 and two
//   triangles (0,1,2) (2,1,3), pipe sync, shading back on, alpha compare off, TLUT mode 0x8000, G_ENDDL; frame + 1.
// - frames done: the object's model record (A_OBJ_MODELS + 92 x obj) +0 = 1 and +3 = -1, and the list is a lone
//   G_ENDDL.
// - either way the node (0x8005A3C0 + 220 x obj) gets +26 = 0, +12 = the vertices, a display record
//   (node_attach_display(node, 4)) with +0 = 1, +44 = 4 vertices, +46 = 0, +48 = vertices, +52 = the buffer; the
//   wait is set to 1 and the buffer index advanced mod 3.
// No Mercy: object_fx_draw (0x8002365C). The effect state is a 16-byte record holding three buffer pointers (No
// Mercy: fixed 512-byte buffers at 0x80085720 + 1544 x obj); the vertices come from the pointer at 0x8005B218 (No
// Mercy: the fixed address 0x80088158); No Mercy's node_set_vtx_dl is inlined with 4 vertices; model records are 92
// bytes (No Mercy 140).
void object_fx_draw(s16 obj) {
    const u32 A_FX = 0x8005AAA0;            // 16-byte effect records, one per object
    const u32 A_FX_NODES = 0x8005A3C0;      // object render nodes, 220 bytes
    const u32 A_FX_FRAMES = 0x80036DEC;     // u8[kind]: frames in the flipbook
    const u32 A_FX_BASE = 0x80036DF4;       // u8[kind]: first texture record of the kind
    const u32 A_FX_R = 0x80036DFC, A_FX_G = 0x80036E04, A_FX_B = 0x80036E0C, A_FX_A = 0x80036E14;  // u8[kind]
    const u32 A_FX_TEX = 0x8005B220;        // 8-byte texture records (image header pointer, palette pointer)
    const u32 A_FX_VTX_PTR = 0x8005B218;    // u32: the effect quad's 4 vertices
    u32 s = A_FX + 16u * (u32)(s32)obj;
    mem_w8(s + 15, (u8)(mem_u8(s + 15) - 1));
    if (mem_s8(s + 15) >= 0)
        return;
    u32 buf = mem_u8(s + 12);
    u32 frame = mem_u8(s + 14);
    u32 kind = mem_u8(s + 13);
    u32 p = mem_u32(s + 4 * buf);
    u32 node = A_FX_NODES + 220u * (u32)(s32)obj;
    if (frame < mem_u8(A_FX_FRAMES + kind)) {
        mem_w32(p + 0, 0xFA000000);                  // G_SETPRIMCOLOR
        if (mem_u16(A_TLUT_GREYSCALE) == 1) {
            if (kind == 6)
                mem_w32(p + 4, 0xFFFFFF7F);          // white, alpha 127
            else
                mem_w32(p + 4, 0x7F7F7F7F);          // grey, alpha 127
        } else {
            mem_w32(p + 4, ((u32)mem_u8(A_FX_R + kind) << 24) | ((u32)mem_u8(A_FX_G + kind) << 16) |
                               ((u32)mem_u8(A_FX_B + kind) << 8) | (u32)mem_u8(A_FX_A + kind));
        }
        p += 8;
        u32 tex = A_FX_TEX + ((frame + mem_u8(A_FX_BASE + kind)) << 3);
        u32 q = dl_load_ci4_texture(tex, p, (u16)kind);
        mem_w32(q + 0, 0xD9DFFFFB);                  // gSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        mem_w32(q + 4, 0);
        mem_w32(q + 8, 0xE3001001);                  // gDPSetTextureLUT(0xC000)
        mem_w32(q + 12, 0xC000);
        mem_w32(q + 16, 0x01004008);                 // gSPVertex(4 vertices, 0)
        mem_w32(q + 20, virt_to_phys(mem_u32(A_FX_VTX_PTR)));
        mem_w32(q + 24, 0x06000204);                 // gSP2Triangles (0,1,2) (2,1,3)
        mem_w32(q + 28, 0x00040206);
        mem_w32(q + 32, 0xE7000000);                 // gDPPipeSync
        mem_w32(q + 36, 0);
        mem_w32(q + 40, 0xD9FFFFFF);                 // gSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        mem_w32(q + 44, 0x00200004);
        mem_w32(q + 48, 0xE2001E01);                 // gDPSetAlphaCompare(G_AC_NONE)
        mem_w32(q + 52, 0);
        mem_w32(q + 56, 0xE3001001);                 // gDPSetTextureLUT(G_TT_RGBA16)
        mem_w32(q + 60, 0x8000);
        mem_w32(q + 64, 0xDF000000);                 // G_ENDDL
        mem_w32(q + 68, 0);
        mem_w8(s + 14, (u8)(mem_u8(s + 14) + 1));
    } else {
        u32 m = A_OBJ_MODELS + 92u * (u32)(s32)obj;
        mem_w8(m + 0, 1);                            // remove
        mem_w8(m + 3, 0xFF);                         // -1
        mem_w32(p + 0, 0xDF000000);                  // G_ENDDL
        mem_w32(p + 4, 0);
    }
    u32 vtx = mem_u32(A_FX_VTX_PTR);
    u32 dlbuf = mem_u32(s + 4 * (buf & 0xFFFF));
    mem_w8(node + 26, 0);
    mem_w32(node + 12, vtx);
    node_attach_display(node, 4);
    u32 rec = mem_u32(node + 20);
    u32 next = (buf + 1) & 0xFFFF;
    mem_w32(rec + 0, 1);
    mem_w16(rec + 44, 4);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, vtx);
    mem_w32(rec + 52, dlbuf);
    mem_w8(s + 15, 1);
    mem_w8(s + 12, (u8)(next % 3));
}

// N64 0x80011B24: builds an RGBA5551 colour (alpha 1) for entry `i` of the 16-byte records at 0x8005AAA0: the
// record's byte +13 (6 is read as 5) indexes three byte tables 0x80036DFC / 0x80036E04 / 0x80036E0C (red, green,
// blue); each value is halved and, when nonzero, raised by 64.
// No Mercy: object_fx_colour5551 (0x80023A20).
u16 object_fx_colour(s16 i) {
    u32 k = mem_u8(0x8005AAADu + (u32)((s32)i << 4));
    if (k == 6) k = 5;
    u32 r = (u32)mem_u8(0x80036DFCu + k) >> 1;
    if (r != 0) r += 64;
    u32 g = (u32)mem_u8(0x80036E04u + k) >> 1;
    if (g != 0) g += 64;
    u32 bl = (u32)mem_u8(0x80036E0Cu + k) >> 1;
    if (bl != 0) bl += 64;
    return (u16)((((r & 0xF8) << 8) | 1) | ((g & 0xF8) << 3) | ((bl & 0xF8) >> 2));
}

// N64 0x8001211C: frees a block of node lists and buffers: eleven node lists through scenery_object_free (each
// pointer cleared after its call), six one-entry lists 0x8005B110 + 44k from 0x8005B0F8[k], the buffer
// 0x8005B218, the 26 pointer pairs at 0x8005B220, and the three heap pointers of each 16-byte record at
// 0x8005AAA0 (4 records).
// No Mercy: arena_props_free (0x80024AE4).
void object_models_free() {
    scenery_object_free(0x8005AAE8u, mem_u32(0x8005AAE0), 2);
    mem_w32(0x8005AAE0, 0);
    scenery_object_free(0x8005AB48u, mem_u32(0x8005AB40), 2);
    mem_w32(0x8005AB40, 0);
    scenery_object_free(0x8005ABA8u, mem_u32(0x8005ABA0), 3);
    mem_w32(0x8005ABA0, 0);
    scenery_object_free(0x8005AC30u, mem_u32(0x8005AC2C), 3);
    mem_w32(0x8005AC2C, 0);
    scenery_object_free(0x8005ACB8u, mem_u32(0x8005ACB4), 3);
    mem_w32(0x8005ACB4, 0);
    scenery_object_free(0x8005AD40u, mem_u32(0x8005AD3C), 3);
    mem_w32(0x8005AD3C, 0);
    scenery_object_free(0x8005ADC8u, mem_u32(0x8005ADC4), 3);
    mem_w32(0x8005ADC4, 0);
    scenery_object_free(0x8005AE50u, mem_u32(0x8005AE4C), 2);
    mem_w32(0x8005AE4C, 0);
    scenery_object_free(0x8005AEB0u, mem_u32(0x8005AEA8), 7);
    mem_w32(0x8005AEA8, 0);
    scenery_object_free(0x8005AFE8u, mem_u32(0x8005AFE4), 3);
    mem_w32(0x8005AFE4, 0);
    scenery_object_free(0x8005B070u, mem_u32(0x8005B06C), 3);
    mem_w32(0x8005B06C, 0);
    for (u32 k = 0; k < 6; k++) {
        scenery_object_free(0x8005B110u + 44 * k, mem_u32(0x8005B0F8u + 4 * k), 1);
        mem_w32(0x8005B0F8u + 4 * k, 0);
    }
    heap_free(mem_u32(0x8005B218));
    mem_w32(0x8005B218, 0);
    for (u32 k = 0; k < 26; k++)
        ptr_pair_free(0x8005B220u + 8 * k);
    for (u32 i = 0; i < 4; i++) {
        for (u32 j = 0; j < 3; j++) {
            u32 p = 0x8005AAA0u + 16 * i + 4 * j;
            heap_free(mem_u32(p));
            mem_w32(p, 0);
        }
    }
}

// The colour nibble a text pixel ORs into the 4-bit image: the colour letter 0x80064AD8 ('B', 'D', 'G', 'R',
// 'Y', anything else white) picks the value, in the high nibble for an even x, the low nibble for an odd x.
// Jump tables 0x8003B9F0 / 0x8003BA50 (24 entries, letter - 66): 0 'B' -> 0xE0/0x0E, 2 'D' -> 0x10/0x01,
// 5 'G' -> 0xB0/0x0B, 16 'R' -> 0x70/0x07, 23 'Y' -> 0x80/0x08, the rest and out of range -> 0xF0/0x0F.
// Static helper (no N64 address): both copies are inline in 0x800291C0.
u32 text_pixel_colour(s32 px) {
    bool odd = (px & 1) != 0;
    switch ((u32)mem_u8(0x80064AD8) - 66) {  // u8: the current text colour letter
    case 16: return odd ? 7 : 112;   // 'R'
    case 5: return odd ? 11 : 176;   // 'G'
    case 0: return odd ? 14 : 224;   // 'B'
    case 23: return odd ? 8 : 128;   // 'Y'
    case 2: return odd ? 1 : 16;     // 'D'
    default: return odd ? 15 : 240;
    }
}

// N64 0x80012CD0: per frame, places the four loose objects' render nodes (0x8005A3C0 + 220 x i) from their
// model records (A_OBJ_MODELS + 92 x i) and the four body-prop nodes (0x8005A730 + 220 x i),
// one per slot (func_80012B38 hangs a one-part model on the slot's node; no match code calls it).
// - Record +3 (type) not -1: types below 11 get the rotation of the three s32 angles (+0x10 / +0x14 / +0x18,
//   x 0.087890625 degrees) times a y turn (+0x1C) into node +28; types 11 and up are drawn by object_fx_draw
//   and get func_8001A490(node +28, 0, pos - the camera point from camera_eye_get). Then the translation
//   (+4 / +8 / +0xC), the tree update, the world point of the origin into +0x20 and, with a probe count (+1),
//   the probe points (s8 tables 0x80036D30 / 0x80036D38 from index count) into +0x2C (12 bytes each); the
//   node's mode byte is the holder's (+2) node 17 mode byte. The holder is not tested: a loose object (-1) gets the
//   byte 0x80064C90, inside A_BUILD_MOVE_VARIANTS.
// - Then, when s8 0x80070478[2 i] is not -1, node 0x8005A730 + 220 x i takes the mode byte of slot i's node
//   0x80070479[2 i] and its tree is updated.
// No Mercy: objects_draw (0x80025F40).
void objects_draw() {
    const f64 k_deg = 0.087890625;  // 0x8003B310: 360 / 4096
    for (u32 i = 0; i < 4; i++) {
        const u32 rec = A_OBJ_MODELS + 92 * i;
        if (mem_s8(rec + 3) != -1) {
            const s32 type = mem_s8(rec + 3);
            const u32 node = 0x8005A3C0 + 220 * i;  // the object's render node
            const u32 m = node + 28;                // its local matrix
            f32 obj_m[16];
            if (type < 11) {
                f32 rot[16];  // sp+96
                f32 yaw[16];  // sp+32
                const f32 ax = (f32)((f64)mem_s32(rec + 0x10) * k_deg);
                const f32 ay = (f32)((f64)mem_s32(rec + 0x14) * k_deg);
                const f32 az = (f32)((f64)mem_s32(rec + 0x18) * k_deg);
                mtx_rotate_joint(rot, ax, ay, az);
                mtx_rotate_y(yaw, (f32)((f64)mem_s32(rec + 0x1C) * k_deg));
                mtx_mul(rot, yaw, obj_m);  // into node +28 in the original
            } else {
                object_fx_draw((s16)i);
                f32 cx, cy, cz;  // sp+160 / 164 / 168
                camera_eye_get(&cx, &cy, &cz);
                const f32 dx = mem_f32(rec + 0x4) - cx;
                const f32 dy = mem_f32(rec + 0x8) - cy;
                const f32 dz = mem_f32(rec + 0xC) - cz;
                for (u32 j = 0; j < 16; j++)
                    obj_m[j] = mem_f32(m + 4 * j);
                func_8001A490(obj_m, 0.0f, dx, dy, dz);  // a1 = 0 (integer zero, 0.0f)
            }
            // mtx_set_translation on node +28 in the original: done on the host copy, written back once
            mtx_set_translation(obj_m, mem_f32(rec + 0x4), mem_f32(rec + 0x8), mem_f32(rec + 0xC));
            for (u32 j = 0; j < 16; j++)
                mem_wf32(m + 4 * j, obj_m[j]);
            node_tree_update(node);
            {
                f32 ox, oy, oz;
                mtx_mul_point(node + 92, 0.0f, 0.0f, 0.0f, &ox, &oy, &oz);
                mem_wf32(rec + 0x20, ox);
                mem_wf32(rec + 0x24, oy);
                mem_wf32(rec + 0x28, oz);
            }
            if (mem_s8(rec + 3) != -1 && mem_s8(rec + 1) != 0) {
                u32 out = A_OBJ_MODELS + 0x2C + 92 * i;  // the probe points, 12 bytes each
                u32 p = 0;
                do {
                    const u32 at = (u32)(mem_s8(rec + 1) + (s32)p);  // indexed from the count
                    const f32 px = (f32)mem_s8(0x80036D30 + at);
                    const f32 pz = (f32)mem_s8(0x80036D38 + at);
                    f32 ox, oy, oz;
                    mtx_mul_point(node + 92, px, 0.0f, pz, &ox, &oy, &oz);
                    mem_wf32(out + 0, ox);
                    mem_wf32(out + 4, oy);
                    mem_wf32(out + 8, oz);
                    p++;
                    out += 12;
                } while (p < (u32)(s32)mem_s8(rec + 1));
            }
            // the holder's (+2) node 17 mode byte (A_MODEL_NODES + 5060 x holder + 220 x 17 + 24)
            mem_w8(node + 24, mem_u8(0x80066054 + 5060 * (u32)(s32)mem_s8(rec + 2)));
        }
        if (mem_s8(0x80070478 + 2 * i) != -1) {
            const s32 k = mem_s8(0x80070479 + 2 * i);  // the slot's node index
            const u32 node = 0x8005A730 + 220 * i;      // slot i's body-prop node
            mem_w8(node + 24, mem_u8(0x800651B8 + 220 * (u32)k + 5060 * i));  // slot i's node k mode byte
            node_tree_update(node);
        }
    }
}
}  // namespace revenge
