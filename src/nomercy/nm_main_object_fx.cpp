// Main segment 0x80023250-0x80023E9C: F3DEX2 display lists that load a CI4 texture with a 16-colour RGBA16 palette and
// draw it on a 4-vertex quad, and the loose objects' effect sprite (object types 31 / 32): a flipbook of 12 or 14 frames
// with a per-kind primitive colour, rebuilt every second draw into one of three display-list buffers per object.
// Static port, not yet run against a recording.
#include "nm_main_object_fx.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"

namespace nm {

namespace {

enum : u32 {
    A_GREYSCALE = 0x80047EB0,   // u16: 1 = palettes / colours are greyed as they load (nm_main_textures.cpp)
    A_FX_FRAMES = 0x80052CB4,   // u8[8] by kind: frame count (kinds 0-5: 14, kind 6: 12)
    A_FX_BASE = 0x80052CBC,     // u8[8] by kind: first frame's index in A_FX_TEX (kinds 0-5: 12, kind 6: 0)
    A_FX_R = 0x80052CC4,        // u8[8] by kind: primitive colour red
    A_FX_G = 0x80052CCC,        // u8[8] by kind: green
    A_FX_B = 0x80052CD4,        // u8[8] by kind: blue
    A_FX_A = 0x80052CDC,        // u8[8] by kind: alpha
    // Kind colours (r, g, b, a) from the ROM: 0 (0, 255, 0, 127) green; 1 (0, 0, 255, 127) blue; 2 (255, 0, 0, 127)
    // red; 3 (255, 255, 255, 127) white; 4 (255, 0, 191, 127) pink; 5 (31, 31, 31, 191) dark grey; 6 (255, 96, 0, 191)
    // orange. Kind 6 is what object type 31 starts (object_model_update); type 32 takes 0x80052CE4[debris pick]
    // = {0, 1, 2, 3, 4, 5, 2, 0}.
    A_OBJ_NODES = 0x80084630,   // the objects' render nodes, 220 bytes each
    A_FX_DL = 0x80085720,       // per object 1544 bytes: three 512-byte display-list buffers, then FX_* below
    A_FX_VTX = 0x80088158,      // the effect quad's 4 vertices (16 bytes each; filled elsewhere)
    A_FX_TEX = 0x80088198,      // 8-byte texture records {u32 image header, u32 palette}, 26 of them (filled at run time)
    A_FX_KIND2 = 0x8009FF78,    // u8 per object: the kind again (texture_stamp_by_class reads the same array by slot)
    A_OBJ_MODELS = 0x800A9C70,  // the objects' 140-byte model records (nm_object.cpp)
};

// The effect state after an object's three buffers (A_FX_DL + 1544 * obj + 0x600 = 0x80085D20 + 1544 * obj).
enum : u32 {
    FX_BUF = 0,    // u8: buffer the next frame is built in (0-2)
    FX_KIND = 1,   // u8: kind (colour, frame count, first frame)
    FX_FRAME = 2,  // u8: frame shown next
    FX_WAIT = 3,   // s8: draws to skip before the next frame (1 after each frame; 0 at the start)
};

inline u32 fx_block(s16 obj) { return A_FX_DL + 1544u * (u32)(s32)obj; }
inline u32 fx_state(s16 obj) { return fx_block(obj) + 0x600; }

// One 8-byte display-list command.
inline u32 put(u32 p, u32 w0, u32 w1) {
    mem_w32(p + 0, w0);
    mem_w32(p + 4, w1);
    return p + 8;
}

// The texture load shared by dl_load_ci4_texture and dl_textured_quad (both have it inline, word for word): the
// 16-colour RGBA16 palette (tex +4) into TMEM 256 through tile 7, then the CI4 image (8 bytes after the header at
// tex +0) as one block (loaded as 16-bit texels) and tile 0 set up for it. The header: +4 S clamp / mirror (cms),
// +5 T (cmt), +6 log2 width, +7 log2 height; the same values serve as the masks. Returns the next free slot.
u32 put_ci4_load(u32 p, u32 tex) {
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
    // The image: the header is read again here (the original reloads tex +0); +0x80000008 wraps to physical + 8.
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
        lb |= (dxt / words) & 0xFFF;
    else
        lb |= dxt & 0xFFF;
    p = put(p, 0xF3000000, lb);                              // G_LOADBLOCK tile 7
    p = put(p, 0xE7000000, 0);                               // G_RDPPIPESYNC
    p = put(p, 0xF5400000 | (((((w >> 1) + 7) >> 3) & 0x1FF) << 9), tw);  // G_SETTILE tile 0, CI 4b, line
    p = put(p, 0xF2000000, ((((w - 1) << 2) & 0xFFF) << 12) | (((h - 1) << 2) & 0xFFF));  // G_SETTILESIZE tile 0
    return p;
}

}  // namespace

// N64 0x80023250: writes at `dl` the set-up for one CI4 texture with a 16-colour palette from texture record `tex`
// ({u32 image header, u32 palette}): render mode 0x00504340 (G_SETOTHERMODE_L shift 3, 29 bits), alpha compare
// dither (3) when `kind` < 6 else none (0), combine mode 0xFC119623 / 0xFF2FFFFF, one-cycle, then the palette and
// image loads (put_ci4_load), and a G_ENDDL. Returns the G_ENDDL slot, which the caller (object_fx_draw) writes over
// to carry on the list. `kind` is the effect kind: kind 6 (type-31 object) gets no dithered alpha.
u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind) {
    u32 p = put(dl, 0xE200001C, 0x00504340);                 // gDPSetRenderMode
    if (kind < 6)
        p = put(p, 0xE2001E01, 3);                           // gDPSetAlphaCompare(G_AC_DITHER)
    else
        p = put(p, 0xE2001E01, 0);                           // gDPSetAlphaCompare(G_AC_NONE)
    p = put(p, 0xFC119623, 0xFF2FFFFF);                      // gDPSetCombineMode
    p = put(p, 0xE3000A01, 0);                               // gDPSetCycleType(G_CYC_1CYCLE)
    p = put_ci4_load(p, tex);
    mem_w32(p + 0, 0xDF000000);                              // G_ENDDL
    mem_w32(p + 4, 0);
    return p;
}

// N64 0x80023598: hangs vertices `vtx` and display list `dl` on scene node `node`: node +26 (byte) = 0, +12 = vtx,
// node_attach_display(node, count); the node's display record (+20): +0 = 1, +44 (half) = count, +46 = 0, +48 =
// vtx, +52 = dl. The same record layout node_setup_part (0x8000C58C) fills for a mesh part.
void node_set_vtx_dl(u32 node, u32 vtx, u32 dl, s16 count) {
    mem_w8(node + 26, 0);
    mem_w32(node + 12, vtx);
    node_attach_display(node, count);
    u32 d = mem_u32(node + 20);
    mem_w32(d + 0, 1);
    mem_w16(d + 44, (u16)count);
    mem_w16(d + 46, 0);
    mem_w32(d + 48, vtx);
    mem_w32(d + 52, dl);
}

// N64 0x8002360C: starts object `obj`'s effect sprite as `kind` (object_model_update: kind 6 for type 31, kind
// 0x80052CE4[debris pick] for type 32): state +1 = kind, frame (+2) = 0, wait (+3) = 0 (so the next draw builds frame
// 0); 0x8009FF78[obj] = kind. The buffer index (+0) is left as it was.
void object_fx_start(s16 obj, u8 kind) {
    u32 s = fx_state(obj);
    mem_w8(s + FX_KIND, kind);
    mem_w8(s + FX_FRAME, 0);
    mem_w8(s + FX_WAIT, 0);
    mem_w8(A_FX_KIND2 + (u32)(s32)obj, kind);
}

// N64 0x8002365C: draws object `obj`'s effect sprite (objects_draw, types 31+). The wait byte counts down; while it
// is still >= 0 nothing changes (the node keeps the last list). Otherwise a new list is built in the current buffer:
//  - frames left (frame < 0x80052CB4[kind]): the primitive colour (G_SETPRIMCOLOR), from the kind tables, or with
//    0x80047EB0 == 1 (greyscale) 0xFFFFFF7F for kind 6 and 0x7F7F7F7F otherwise; the texture of frame
//    0x80052CBC[kind] + frame (record at 0x80088198 + 8 * that) through dl_load_ci4_texture; then shading off, TLUT
//    mode 0xC000, the 4 vertices at 0x80088158 and two triangles (0,1,2) (2,1,3), shading back on, alpha compare off,
//    TLUT mode 0x8000 (G_TT_RGBA16), G_ENDDL; and frame + 1.
//  - frames done: the object's model record +0 = 1 and +3 (type it was posed as) = -1, and the list is a lone G_ENDDL.
// Either way the node (0x80084630 + 220 * obj) is pointed at the buffer with the 4 vertices (node_set_vtx_dl), the
// wait set to 1 (so a frame lasts two draws) and the buffer index advanced mod 3.
void object_fx_draw(s16 obj) {
    u32 s = fx_state(obj);
    mem_w8(s + FX_WAIT, (u8)(mem_u8(s + FX_WAIT) - 1));
    if (mem_s8(s + FX_WAIT) >= 0)
        return;
    u32 buf = mem_u8(s + FX_BUF);
    u32 frame = mem_u8(s + FX_FRAME);
    u32 p = A_FX_DL + (buf << 9) + 1544u * (u32)(s32)obj;
    u16 kind = mem_u8(s + FX_KIND);
    u32 node = A_OBJ_NODES + 220u * (u32)(s32)obj;
    if (frame < mem_u8(A_FX_FRAMES + kind)) {
        if (mem_u16(A_GREYSCALE) == 1) {
            if (kind == 6)
                p = put(p, 0xFA000000, 0xFFFFFF7F);          // G_SETPRIMCOLOR white, alpha 127
            else
                p = put(p, 0xFA000000, 0x7F7F7F7F);          // G_SETPRIMCOLOR grey, alpha 127
        } else {
            u32 c = ((u32)mem_u8(A_FX_R + kind) << 24) | ((u32)mem_u8(A_FX_G + kind) << 16) |
                    ((u32)mem_u8(A_FX_B + kind) << 8) | (u32)mem_u8(A_FX_A + kind);
            p = put(p, 0xFA000000, c);                       // G_SETPRIMCOLOR
        }
        u32 tex = A_FX_TEX + ((frame + mem_u8(A_FX_BASE + kind)) << 3);
        u32 q = dl_load_ci4_texture(tex, p, kind);
        q = put(q, 0xD9DFFFFB, 0);                           // gSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE3001001, 0xC000);                      // gDPSetTextureLUT(0xC000: G_TT_IA16)
        mem_w32(q + 0, 0x01004008);                          // gSPVertex(0x80088158, 4, 0)
        mem_w32(q + 4, virt_to_phys(A_FX_VTX));
        q += 8;
        q = put(q, 0x06000204, 0x00040206);                  // gSP2Triangles (0,1,2) (2,1,3)
        q = put(q, 0xE7000000, 0);                           // G_RDPPIPESYNC
        q = put(q, 0xD9FFFFFF, 0x00200004);                  // gSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH)
        q = put(q, 0xE2001E01, 0);                           // gDPSetAlphaCompare(G_AC_NONE)
        q = put(q, 0xE3001001, 0x8000);                      // gDPSetTextureLUT(G_TT_RGBA16)
        put(q, 0xDF000000, 0);                               // G_ENDDL
        mem_w8(s + FX_FRAME, (u8)(mem_u8(s + FX_FRAME) + 1));
    } else {
        u32 m = A_OBJ_MODELS + 140u * (u32)(s32)obj;
        mem_w8(m + 0, 1);
        mem_w8(m + 3, 0xFF);                                 // -1: not posed as any type
        put(p, 0xDF000000, 0);                               // G_ENDDL
    }
    node_set_vtx_dl(node, A_FX_VTX, A_FX_DL + ((buf & 0xFFFF) << 9) + 1544u * (u32)(s32)obj, 4);
    u32 next = (buf + 1) & 0xFFFF;
    mem_w8(s + FX_WAIT, 1);
    mem_w8(s + FX_BUF, (u8)(next % 3));
}

// N64 0x80023A20: object `obj`'s effect colour as RGBA5551 with the alpha bit set: each of r, g, b from the kind
// tables (kind 6 reads kind 5's) halved and, when not 0, raised by 64, then cut to 5 bits. No caller found in the
// main-segment or overlay disassembly.
u16 object_fx_colour5551(s16 obj) {
    u32 kind = mem_u8(fx_state(obj) + FX_KIND);
    if (kind == 6)
        kind = 5;
    u32 r = (u32)mem_u8(A_FX_R + kind) >> 1;
    if (r != 0)
        r += 64;
    u32 g = (u32)mem_u8(A_FX_G + kind) >> 1;
    if (g != 0)
        g += 64;
    u32 b = (u32)mem_u8(A_FX_B + kind) >> 1;
    if (b != 0)
        b += 64;
    return (u16)((((r & 0xF8) << 8) | 1) | ((g & 0xF8) << 3) | ((b & 0xF8) >> 2));
}

// N64 0x80023AC4: writes at `dl` a list that draws the CI4 texture of record `tex` ({u32 image header, u32 palette})
// on the 4 vertices at `vtx`: render mode 0x00504340, combine mode 0xFCFFFFFF / 0xFFFCF279, one-cycle, the palette
// and image loads (put_ci4_load), shading off, point filtering, the quad (0,1,2) (2,1,3), shading on, bilinear
// filtering, G_ENDDL. arena_props_build runs it twice (records 0x80088AB8 / 0x80088AC0, files 4329/4328 and
// 4331/4330, into 0x80088AD0 / 0x80088CD0). Returns the G_ENDDL slot (left in v0; arena_props_build ignores it).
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

}  // namespace nm
