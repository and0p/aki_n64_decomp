// wm_main_object_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_object_fx.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// One 8-byte display-list command at `p` in the RDRAM image; returns the next slot.
// static: No Mercy's nm_main_object_fx.cpp keeps it file-local (no N64 address of its own; inlined in the asm).
static u32 put(u32 p, u32 w0, u32 w1) {
    mem_w32(p + 0, w0);
    mem_w32(p + 4, w1);
    return p + 8;
}

// The texture load dl_load_ci4_texture and dl_textured_quad both have inline, word for word: the 16-colour RGBA16
// palette (tex +4) into TMEM 256 through tile 7, then the CI4 image (8 bytes after the header at tex +0) as one block
// (loaded as 16-bit texels) and tile 0 set up for it. The header: +4 S clamp / mirror (cms), +5 T (cmt), +6 log2
// width, +7 log2 height; the same values serve as the masks. Returns the next free slot.
// static: as No Mercy's put_ci4_load (file-local there; no N64 address of its own). WrestleMania 2000's two copies
// (0x8001F9EC-0x8001FBC4, 0x80020164-0x80020398) match it word for word.
static u32 put_ci4_load(u32 p, u32 tex) {
    u32 hdr = mem_u32(tex + 0);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 lw = mem_u8(hdr + 6);
    u32 lh = mem_u8(hdr + 7);
    u32 w = 1u << (lw & 31);
    u32 h = 1u << (lh & 31);
    p = put(p, 0xFD100000, mem_u32(tex + 4) - 0x80000000);  // G_SETTIMG RGBA 16b: the palette (physical)
    p = put(p, 0xE8000000, 0);                               // G_RDPTILESYNC
    p = put(p, 0xF5000100, 0x07000000);                      // G_SETTILE tile 7, TMEM 256
    p = put(p, 0xE6000000, 0);                               // G_RDPLOADSYNC
    p = put(p, 0xF0000000, 0x0703C000);                      // G_LOADTLUT tile 7, 16 colours
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    // The image: the original reloads tex +0 here; +0x80000008 wraps to physical + 8.
    p = put(p, 0xFD500000, mem_u32(tex + 0) + 0x80000008);   // G_SETTIMG CI 16b
    u32 tw = ((cmt & 3) << 18) | ((lh & 0xF) << 14) | ((cms & 3) << 8) | ((lw & 0xF) << 4);
    p = put(p, 0xF5500000, 0x07000000 | tw);                 // G_SETTILE G_TX_LOADTILE, CI 16b
    p = put(p, 0xE6000000, 0);                               // G_RDPLOADSYNC
    // G_LOADBLOCK: lrs = texel pairs-of-4 - 1 (capped at 2047), dxt = CALC_DXT_4b(w) (2048 when w < 16).
    u32 words = w >> 4;
    u32 dxt = 2048;
    if (words != 0)
        dxt = words + 2047;
    u32 lrs = ((w * h + 3) >> 2) - 1;
    if (lrs >= 2048)
        lrs = 2047;
    u32 lb = ((lrs & 0xFFF) << 12) | 0x07000000;
    if (words != 0)
        lb |= WM_DIVU(dxt, words) & 0xFFF;
    else
        lb |= dxt & 0xFFF;
    p = put(p, 0xF3000000, lb);                              // G_LOADBLOCK tile 7
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    p = put(p, 0xF5400000 | (((((w >> 1) + 7) >> 3) & 0x1FF) << 9), tw);  // G_SETTILE tile 0, CI 4b, line
    p = put(p, 0xF2000000, ((((w - 1) << 2) & 0xFFF) << 12) | (((h - 1) << 2) & 0xFFF));  // G_SETTILESIZE tile 0
    return p;
}

// N64 0x8001F8D0: writes at `dl` the set-up for one CI4 texture with a 16-colour palette from texture record `tex`
// ({u32 image header, u32 palette}): render mode 0x00504340, then, only when `kind` < 7, alpha compare dither (3);
// combine mode 0xFC119623 / 0xFF2FFFFF, one-cycle, the palette and image loads (put_ci4_load), and a G_ENDDL.
// Returns the G_ENDDL slot, which the caller (object_fx_draw) writes over to carry on the list.
// No Mercy: dl_load_ci4_texture (0x80023250). The alpha-compare test is kind < 7 (sltiu 7), not kind < 6, and when
// it fails no alpha-compare command is written at all (No Mercy writes G_AC_NONE): every effect kind 0-6 is dithered.
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind) {
    u32 p = put(dl, 0xE200001C, 0x00504340);                 // gDPSetRenderMode
    if (kind < 7)
        p = put(p, 0xE2001E01, 3);                           // gDPSetAlphaCompare(G_AC_DITHER)
    p = put(p, 0xFC119623, 0xFF2FFFFF);                      // gDPSetCombineMode
    p = put(p, 0xE3000A01, 0);                               // gDPSetCycleType(G_CYC_1CYCLE)
    p = put_ci4_load(p, tex);
    mem_w32(p + 0, 0xDF000000);                              // G_ENDDL
    mem_w32(p + 4, 0);
    return p;
}

// The effect state after an object's three 512-byte buffers: 0x8007E070 (the effect display lists, 1544 bytes per
// object) + 0x600. +0 u8 buffer the next frame is built in (0-2), +1 u8 kind, +2 u8 frame shown next, +3 s8 draws to
// skip before the next frame.
// static: No Mercy's fx_state (file-local there; no N64 address of its own).
static inline u32 fx_state(s16 obj) { return 0x8007E670u + 1544u * (u32)(s32)obj; }

// N64 0x8001FBFC: draws object `obj`'s effect sprite. The wait byte (state +3) counts down; while it is still >= 0
// nothing changes (the node keeps the last list). Otherwise a new list is built in the current buffer
// (0x8007E070 + 1544 * obj + 512 * buf):
//  - frames left (frame < 0x80047DE0[kind]): the primitive colour (G_SETPRIMCOLOR) from the kind tables
//    0x80047DF0 / DF8 / E00 / E08 (r, g, b, a), or with A_TLUT_GREYSCALE == 1 0xFFFFFF7F for kind 6 and 0x7F7F7F7F
//    otherwise; the texture of frame 0x80047DE8[kind] + frame (record 0x8007F8D0 + 8 * that) through
//    dl_load_ci4_texture; then shading off, TLUT mode 0xC000, the 4 vertices at 0x8007F890 and two triangles
//    (0,1,2) (2,1,3), pipe sync, shading back on, alpha compare off, TLUT mode 0x8000, G_ENDDL; and frame + 1.
//  - frames done: the object's model record (A_OBJ_MODELS, 92 bytes) +0 = 1 and +3 = -1, and the list is a lone
//    G_ENDDL.
// Either way the object's node (0x8007D4D0 + 220 * obj) is pointed at the buffer with the 4 vertices (written inline
// here: node +26 = 0, +12 = vertices, node_attach_display(node, 4), then the display record), the wait set to 1 (a
// frame lasts two draws) and the buffer index advanced mod 3.
// No Mercy: object_fx_draw (0x8002365C). The node update No Mercy calls node_set_vtx_dl for is inline here (same
// writes); object model records are 92 bytes apart (No Mercy 140). Otherwise no difference found.
void object_fx_draw(s16 obj) {
    u32 s = fx_state(obj);
    mem_w8(s + 3, (u8)(mem_u8(s + 3) - 1));                  // wait - 1
    if (mem_s8(s + 3) >= 0)
        return;
    u32 buf = mem_u8(s + 0);
    u32 frame = mem_u8(s + 2);
    u32 p = 0x8007E070u + (buf << 9) + 1544u * (u32)(s32)obj;  // this buffer (effect display lists)
    u32 kind_b = mem_u8(s + 1);
    u16 kind = (u16)kind_b;
    u32 node = 0x8007D4D0u + 220u * (u32)(s32)obj;          // the object's render node (No Mercy A_OBJ_NODES)
    if (frame < mem_u8(0x80047DE0u + kind)) {               // u8[] by kind: frame count (No Mercy A_FX_FRAMES)
        if (mem_u16(A_TLUT_GREYSCALE) == 1) {
            if (kind == 6)
                p = put(p, 0xFA000000, 0xFFFFFF7F);          // G_SETPRIMCOLOR white, alpha 127
            else
                p = put(p, 0xFA000000, 0x7F7F7F7F);          // G_SETPRIMCOLOR grey, alpha 127
        } else {
            // u8[] by kind: red 0x80047DF0, green 0x80047DF8, blue 0x80047E00, alpha 0x80047E08 (No Mercy A_FX_R..A).
            u32 c = ((u32)mem_u8(0x80047DF0u + kind) << 24) | ((u32)mem_u8(0x80047DF8u + kind) << 16) |
                    ((u32)mem_u8(0x80047E00u + kind) << 8) | (u32)mem_u8(0x80047E08u + kind);
            p = put(p, 0xFA000000, c);                       // G_SETPRIMCOLOR
        }
        // 0x80047DE8[kind]: the kind's first frame (No Mercy A_FX_BASE); 0x8007F8D0: the 26 frame texture records.
        u32 tex = 0x8007F8D0u + ((frame + mem_u8(0x80047DE8u + (u16)kind_b)) << 3);
        u32 q = dl_load_ci4_texture(tex, p, (u16)kind_b);
        q = put(q, 0xD9DFFFFB, 0);                           // gSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE3001001, 0xC000);                      // gDPSetTextureLUT(0xC000: G_TT_IA16)
        mem_w32(q + 0, 0x01004008);                          // gSPVertex(0x8007F890, 4, 0)
        mem_w32(q + 4, virt_to_phys(0x8007F890));            // the effect quad's 4 vertices
        q += 8;
        q = put(q, 0x06000204, 0x00040206);                  // gSP2Triangles (0,1,2) (2,1,3)
        q = put(q, 0xE7000000, 0);                           // G_RDPPIPESYNC
        q = put(q, 0xD9FFFFFF, 0x00200004);                  // gSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE2001E01, 0);                           // gDPSetAlphaCompare(G_AC_NONE)
        q = put(q, 0xE3001001, 0x8000);                      // gDPSetTextureLUT(G_TT_RGBA16)
        put(q, 0xDF000000, 0);                               // G_ENDDL
        mem_w8(s + 2, (u8)(mem_u8(s + 2) + 1));              // frame + 1
    } else {
        u32 m = A_OBJ_MODELS + 92u * (u32)(s32)obj;
        mem_w8(m + 0, 1);
        mem_w8(m + 3, 0xFF);                                 // -1
        put(p, 0xDF000000, 0);                               // G_ENDDL
    }
    // Point the node at this buffer and the 4 vertices (No Mercy's node_set_vtx_dl, inline here).
    u32 dl = 0x8007E070u + 1544u * (u32)(s32)obj + ((buf & 0xFFFF) << 9);
    mem_w8(node + 26, 0);
    mem_w32(node + 12, 0x8007F890);
    node_attach_display(node, 4);
    u32 d = mem_u32(node + 20);
    mem_w32(d + 0, 1);
    mem_w16(d + 44, 4);
    mem_w16(d + 46, 0);
    mem_w32(d + 48, 0x8007F890);
    mem_w32(d + 52, dl);
    u32 next = (buf + 1) & 0xFFFF;
    mem_w8(s + 3, 1);                                        // wait 1
    mem_w8(s + 0, (u8)(next % 3));                           // next buffer
}

// N64 0x8001FFE4: object `obj`'s effect colour as RGBA5551 with the alpha bit set: each of r, g, b from the kind
// tables (kind 6 reads kind 5's) halved and, when not 0, raised by 64, then cut to 5 bits.
// object_model_update calls it for types 21 and 22 and keeps the result at 0x800974B8 + 2 x obj.
// No Mercy: object_fx_colour5551 (0x80023A20). No difference found.
u16 object_fx_colour5551(s16 obj) {
    u32 kind = mem_u8(fx_state(obj) + 1);
    if (kind == 6)
        kind = 5;
    u32 r = (u32)mem_u8(0x80047DF0u + kind) >> 1;           // kind red table
    if (r != 0)
        r += 64;
    u32 g = (u32)mem_u8(0x80047DF8u + kind) >> 1;           // kind green table
    if (g != 0)
        g += 64;
    u32 b = (u32)mem_u8(0x80047E00u + kind) >> 1;           // kind blue table
    if (b != 0)
        b += 64;
    return (u16)((((r & 0xF8) << 8) | 1) | ((g & 0xF8) << 3) | ((b & 0xF8) >> 2));
}

// N64 0x80020088: writes at `dl` a list that draws the CI4 texture of record `tex` ({u32 image header, u32 palette})
// on the 4 vertices at `vtx`: render mode 0x00504340, combine mode 0xFCFFFFFF / 0xFFFCF279, one-cycle, the palette
// and image loads (put_ci4_load), shading off, point filtering, the quad (0,1,2) (2,1,3), pipe sync, shading on,
// bilinear filtering, G_ENDDL. arena_props_build runs it twice (records 0x80080390 / 0x80080398 into 0x800803A0 /
// 0x800805A0). Returns the G_ENDDL slot (arena_props_build ignores it).
// No Mercy: dl_textured_quad (0x80023AC4). No difference found.
u32 dl_textured_quad(u32 tex, u32 dl, u32 vtx) {
    u32 p = put(dl, 0xE200001C, 0x00504340);                 // gDPSetRenderMode
    p = put(p, 0xFCFFFFFF, 0xFFFCF279);                      // gDPSetCombineMode
    p = put(p, 0xE3000A01, 0);                               // gDPSetCycleType(G_CYC_1CYCLE)
    p = put_ci4_load(p, tex);
    p = put(p, 0xD9DFFFFB, 0);                               // gSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH)
    p = put(p, 0xE3001201, 0);                               // gDPSetTextureFilter(G_TF_POINT)
    mem_w32(p + 0, 0x01004008);                              // gSPVertex(vtx, 4, 0)
    mem_w32(p + 4, virt_to_phys(vtx));
    p += 8;
    p = put(p, 0x06000204, 0x00040206);                      // gSP2Triangles (0,1,2) (2,1,3)
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    p = put(p, 0xD9FFFFFF, 0x00200004);                      // gSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH)
    p = put(p, 0xE3001201, 0x2000);                          // gDPSetTextureFilter(G_TF_BILERP)
    mem_w32(p + 0, 0xDF000000);                              // G_ENDDL
    mem_w32(p + 4, 0);
    return p;
}

extern const PropModel k_prop_models[21] = {  // shared with wm_main_object_models.cpp
    {0x8007D8A0, 0x80047CD8, 0x80047CDC, 2, 0x8007D880},  // type 16's; every object node starts bound to it
    {0x8007D908, 0x80047CE4, 0x80047CEC, 3, 0x8007D884},
    {0x8007D9A8, 0x80047CF4, 0x80047CFC, 3, 0x8007D888},
    {0x8007DA48, 0x80047D14, 0x80047D1C, 3, 0x8007D890},
    {0x8007DAE8, 0x80047D2C, 0x80047D34, 3, 0x8007D878},
    {0x8007DB88, 0x80047D24, 0x80047D28, 1, 0x8007D86C},
    {0x8007DC90, 0x80047D6C, 0x80047D70, 2, 0x8007D870},
    {0x8007DBC0, 0x80047D5C, 0x80047D60, 2, 0x8007D87C},
    {0x8007DC28, 0x80047D64, 0x80047D68, 2, 0x8007D840},
    {0x8007DCF8, 0x80047D74, 0x80047D78, 1, 0x8007D844},
    {0x8007DD30, 0x80047D7C, 0x80047D80, 1, 0x8007D848},
    {0x8007DD68, 0x80047D84, 0x80047D8C, 3, 0x8007D84C},
    {0x8007DE08, 0x80047D94, 0x80047D98, 1, 0x8007D850},
    {0x8007DE40, 0x80047D9C, 0x80047DA4, 1, 0x8007D854},  // shares its palette table with the next
    {0x8007DE78, 0x80047DA0, 0x80047DA4, 1, 0x8007D874},
    {0x8007DEB0, 0x80047DA8, 0x80047DAC, 1, 0x8007D858},
    {0x8007DEE8, 0x80047DB0, 0x80047DB4, 1, 0x8007D85C},
    {0x8007DF20, 0x80047DB8, 0x80047DBC, 1, 0x8007D860},
    {0x8007DF58, 0x80047DC0, 0x80047DC4, 1, 0x8007D864},
    {0x8007DF90, 0x80047DC8, 0x80047DCC, 1, 0x8007D868},
    {0x8007DFC8, 0x80047DD0, 0x80047DD8, 3, 0x8007D88C},
};

}  // namespace wm2000
