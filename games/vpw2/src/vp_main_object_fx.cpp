// vp_main_object_fx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_object_fx.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// One 8-byte display-list command at p; returns the next slot. A static helper of No Mercy's nm_main_object_fx.cpp
// (no N64 address of its own: the original writes the words inline).
static u32 put(u32 p, u32 w0, u32 w1) {
    mem_w32(p + 0, w0);
    mem_w32(p + 4, w1);
    return p + 8;
}

// The CI4 texture load that dl_textured_quad has inline (No Mercy's static put_ci4_load in nm_main_object_fx.cpp,
// no N64 address of its own): the 16-colour RGBA16 palette (tex +4) into TMEM 256 through tile 7, then the CI4 image
// (8 bytes after the header at tex +0) as one block and tile 0 set up for it. Header bytes: +4 cms, +5 cmt, +6 log2
// width, +7 log2 height (the same values serve as the masks). Returns the next free slot.
static u32 put_ci4_load(u32 p, u32 tex) {
    u32 hdr = mem_u32(tex + 0);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 lw = mem_u8(hdr + 6);
    u32 lh = mem_u8(hdr + 7);
    u32 w = 1u << (lw & 31);  // sllv
    u32 h = 1u << (lh & 31);
    p = put(p, 0xFD100000, mem_u32(tex + 4) - 0x80000000);  // G_SETTIMG RGBA 16b: the palette (physical)
    p = put(p, 0xE8000000, 0);                               // G_RDPTILESYNC
    p = put(p, 0xF5000100, 0x07000000);                      // G_SETTILE tile 7, TMEM 256
    p = put(p, 0xE6000000, 0);                               // G_RDPLOADSYNC
    p = put(p, 0xF0000000, 0x0703C000);                      // G_LOADTLUT tile 7, 16 colours
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    // The image: tex +0 is read again; +0x80000008 wraps to physical + 8 (past the header).
    p = put(p, 0xFD500000, mem_u32(tex + 0) + 0x80000008);   // G_SETTIMG CI 16b
    u32 tw = ((cmt & 3) << 18) | ((lh & 0xF) << 14) | ((cms & 3) << 8) | ((lw & 0xF) << 4);
    p = put(p, 0xF5500000, 0x07000000 | tw);                 // G_SETTILE G_TX_LOADTILE, CI 16b
    p = put(p, 0xE6000000, 0);                               // G_RDPLOADSYNC
    // G_LOADBLOCK: lrs = (w*h + 3)/4 - 1 capped at 2047; dxt = 2048 / words (2048 when w < 16).
    u32 words = w >> 4;
    u32 dxt = 2048;
    if (words != 0)
        dxt = words + 2047;
    u32 lrs = ((w * h + 3) >> 2) - 1;
    if (lrs >= 2048)
        lrs = 2047;
    u32 lb = ((lrs & 0xFFF) << 12) | 0x07000000;
    if (words != 0)
        lb |= VP_DIVU(dxt, words) & 0xFFF;
    else
        lb |= dxt & 0xFFF;
    p = put(p, 0xF3000000, lb);                              // G_LOADBLOCK tile 7
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    p = put(p, 0xF5400000 | (((((w >> 1) + 7) >> 3) & 0x1FF) << 9), tw);  // G_SETTILE tile 0, CI 4b, line
    p = put(p, 0xF2000000, ((((w - 1) << 2) & 0xFFF) << 12) | (((h - 1) << 2) & 0xFFF));  // G_SETTILESIZE tile 0
    return p;
}

// N64 0x80020680: writes at `dl` the set-up for one CI4 texture with a 16-colour palette from texture record `tex`
// ({u32 image header, u32 palette}): render mode 0x00504340, alpha compare dither (3) when `kind` < 6 else none (0),
// combine 0xFC119623 / 0xFF2FFFFF, one-cycle, the palette and image loads, and a G_ENDDL. Returns the G_ENDDL slot,
// which object_fx_draw writes over to carry on the list.
// No Mercy: dl_load_ci4_texture (0x80023250). No difference found.
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind) {
    u32 p = put(dl, 0xE200001C, 0x00504340);  // gDPSetRenderMode
    if (kind < 6)
        p = put(p, 0xE2001E01, 3);  // gDPSetAlphaCompare(G_AC_DITHER)
    else
        p = put(p, 0xE2001E01, 0);  // gDPSetAlphaCompare(G_AC_NONE)
    p = put(p, 0xFC119623, 0xFF2FFFFF);  // gDPSetCombineMode
    p = put(p, 0xE3000A01, 0);           // gDPSetCycleType(G_CYC_1CYCLE)
    p = put_ci4_load(p, tex);
    mem_w32(p + 0, 0xDF000000);  // G_ENDDL
    mem_w32(p + 4, 0);
    return p;
}

// N64 0x800209C8: draws object `obj`'s effect sprite. The wait byte (state +3) counts down; while still >= 0 nothing
// changes. Otherwise a list is built in the current buffer (0x800876A0 + 1544 obj + 512 buf):
// No Mercy: object_fx_draw (0x8002365C). Same steps; the node set-up No Mercy calls node_set_vtx_dl for is inline
// here, and the model records are 92 bytes (A_OBJ_MODELS).
// - frames left (frame < 0x80047C50[kind]): G_SETPRIMCOLOR from the kind tables 0x80047C60 / 68 / 70 / 78, or with
//   A_TLUT_GREYSCALE == 1 0xFFFFFF7F for kind 6 and 0x7F7F7F7F otherwise; the texture of frame 0x80047C58[kind] +
//   frame (record 0x80088F00 + 8 * that) through dl_load_ci4_texture; shading off, TLUT 0xC000, the 4 vertices at
//   0x80088EC0, triangles (0,1,2) (2,1,3), pipe sync, shading on, alpha compare off, TLUT 0x8000, G_ENDDL; frame + 1.
// - frames done: the object's model record +0 = 1, +3 = -1, and the list is a lone G_ENDDL.
// - the node (0x80087020 + 220 obj): +26 = 0, +12 = the vertices, node_attach_display(node, 4), its record +0 = 1,
//   +44 = 4 vertices, +46 = 0, +48 = the vertices, +52 = the buffer; wait = 1, buffer = (buffer + 1) % 3.
void object_fx_draw(s16 obj) {
    const u32 off = 1544u * (u32)(s32)obj;
    const u32 s = 0x80087CA0 + off;  // the effect state: +0 buffer, +1 kind, +2 frame, +3 wait
    mem_w8(s + 3, (u8)(mem_u8(s + 3) - 1));
    if (mem_s8(s + 3) >= 0)
        return;
    const u32 buf = mem_u8(s + 0);
    const u32 frame = mem_u8(s + 2);
    u32 p = off + ((buf << 9) + 0x800876A0);  // the display-list buffer
    const u16 kind = mem_u8(s + 1);
    const u32 node = 0x80087020 + 220u * (u32)(s32)obj;  // the object's render node
    if (frame < mem_u8(0x80047C50 + kind)) {  // frame counts by kind
        if (mem_u16(A_TLUT_GREYSCALE) == 1) {
            if (kind == 6)
                p = put(p, 0xFA000000, 0xFFFFFF7F);  // G_SETPRIMCOLOR white, alpha 127
            else
                p = put(p, 0xFA000000, 0x7F7F7F7F);  // G_SETPRIMCOLOR grey, alpha 127
        } else {
            const u32 c = ((u32)mem_u8(0x80047C60 + kind) << 24) | ((u32)mem_u8(0x80047C68 + kind) << 16) |
                          ((u32)mem_u8(0x80047C70 + kind) << 8) | (u32)mem_u8(0x80047C78 + kind);
            p = put(p, 0xFA000000, c);  // G_SETPRIMCOLOR
        }
        const u32 tex = 0x80088F00 + ((frame + mem_u8(0x80047C58 + kind)) << 3);  // texture records, by first frame
        u32 q = dl_load_ci4_texture(tex, p, kind);
        q = put(q, 0xD9DFFFFB, 0);       // gSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE3001001, 0xC000);  // gDPSetTextureLUT(0xC000)
        mem_w32(q + 0, 0x01004008);      // gSPVertex(0x80088EC0, 4, 0)
        mem_w32(q + 4, virt_to_phys(0x80088EC0));
        q += 8;
        q = put(q, 0x06000204, 0x00040206);  // gSP2Triangles (0,1,2) (2,1,3)
        q = put(q, 0xE7000000, 0);           // G_RDPPIPESYNC
        q = put(q, 0xD9FFFFFF, 0x00200004);  // gSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE2001E01, 0);           // gDPSetAlphaCompare(G_AC_NONE)
        q = put(q, 0xE3001001, 0x8000);      // gDPSetTextureLUT(G_TT_RGBA16)
        put(q, 0xDF000000, 0);               // G_ENDDL
        mem_w8(s + 2, (u8)(mem_u8(s + 2) + 1));
    } else {
        const u32 m = A_OBJ_MODELS + 92u * (u32)(s32)obj;
        mem_w8(m + 0, 1);
        mem_w8(m + 3, 0xFF);    // -1
        put(p, 0xDF000000, 0);  // G_ENDDL
    }
    const u32 list = off + ((buf & 0xFFFF) << 9) + 0x800876A0;
    mem_w8(node + 26, 0);
    mem_w32(node + 12, 0x80088EC0);  // the vertices
    node_attach_display(node, 4);
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec + 0, 1);
    mem_w16(rec + 44, 4);  // vertex count
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0x80088EC0);
    mem_w32(rec + 52, list);
    mem_w8(s + 3, 1);
    mem_w8(s + 0, (u8)(((buf + 1) & 0xFFFF) % 3));
}

// N64 0x80020DB0: object `obj`'s effect colour as RGBA5551 with the alpha bit set: r, g, b from the kind tables
// (0x80047C60 / 68 / 70; kind 6 reads kind 5's), each halved and, when not 0, raised by 64, then cut to 5 bits.
// No Mercy: object_fx_colour5551 (0x80023A20). No difference found.
u16 object_fx_colour5551(s16 obj) {
    u32 kind = mem_u8(0x80087CA1 + 1544u * (u32)(s32)obj);  // the effect state's kind
    if (kind == 6)
        kind = 5;
    u32 r = (u32)mem_u8(0x80047C60 + kind) >> 1;
    if (r != 0)
        r += 64;
    u32 g = (u32)mem_u8(0x80047C68 + kind) >> 1;
    if (g != 0)
        g += 64;
    u32 b = (u32)mem_u8(0x80047C70 + kind) >> 1;
    if (b != 0)
        b += 64;
    return (u16)((((r & 0xF8) << 8) | 1) | ((g & 0xF8) << 3) | ((b & 0xF8) >> 2));
}

// N64 0x80020E54: writes at `dl` a list that draws the CI4 texture of record `tex` ({u32 image header, u32 palette})
// on the 4 vertices at `vtx`: render mode 0x00504340, combine 0xFCFFFFFF / 0xFFFCF279, one-cycle, the palette and
// image loads, shading off, point filtering, the quad (0,1,2) (2,1,3), shading on, bilinear filtering, G_ENDDL.
// Returns the G_ENDDL slot.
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

}  // namespace vpw2
