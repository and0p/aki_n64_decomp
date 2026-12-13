// rv_hud_draw.cpp: see README.md. Ported by difference from src/nomercy/nm_hud_draw.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800905A4: builds a HUD render node.
// No Mercy: hud_node_build (0x800DC3F8). No difference found (the matrix multiply is sub_80001C28 here, which writes
// straight into the node's matrix at +156; the host multiplies into a local and copies it there).
// - node_init (kind 5 at the origin), node_attach_display(node, 0), draw_list_add_unique.
// - Its matrix at +156 = look-at (eye (0, 240, -1), at (0, 240, 0), up (0, -1, 0)) x ortho (0..480, 0..240,
//   near -1, far 10, scale 1).
// - Byte +25 = 1; hidden (display record flag 0x80), depth -5000 (0xC59C4000), +32 = 100.
void hud_node_build(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], look[16], out[16];
    mtx_mul4(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(look, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    func_80001C28(look, ortho, out);  // the original's third argument is node + 156 itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, out[i]);
    mem_w8(node + 25, 1);
    u32 disp = mem_u32(node + 20);
    mem_w32(disp, mem_u32(disp) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// No N64 address of its own: the compiler's f32 -> u32 conversion the original inlines (values from 2^31
// up are converted less 2^31 with the top bit set).
u32 hud_popup_f32_to_u32(f32 v) {
    if (2147483648.0f <= v)
        return (u32)(s32)(v - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)v;
}

// Writes one RDP command (two words) at `at` in the RDRAM image. A static helper, as No Mercy's nm_hud_draw.cpp keeps
// it (no N64 address of its own: the original stores the words inline).
static inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// N64 0x800986DC: draws a text item into the list at *dl, nothing when item +0 is -1.
// No Mercy: hud_text_dl (0x800DBE60). No G_SETOTHERMODE_H G_CYC_1CYCLE command after the render mode (the list is 8
// bytes shorter before the rectangle); the palette table is 0x800E2E80.
// - The item: s16 +0 palette index into 0x800E2E80; s16 +2 alignment (x -= image width * align * 0.5: 0 left,
//   1 centred, 2 right); s16 +4 x; s16 +6 y; u32 +8 the image (+4 texels, s16 +12 / +14 / +16 sizes passed to
//   dl_textured_rect; +16 is the width used to align).
// - Writes the combine and render mode, loads the palette, opaque black primitive, white environment, point
//   filtering and no perspective.
// - Then the textured rectangle, then restores perspective and bilinear filtering.
void hud_text_dl(u32 *dl, u32 item) {
    if (mem_s16(item) == -1)
        return;
    u32 start = *dl;
    u32 image = mem_u32(item + 8);
    s32 align = mem_s16(item + 2);
    dl_put(start, 0xFC5196A3, 0x112CFE7F);       // G_SETCOMBINE
    dl_put(start + 8, 0xE200001C, 0x0F0A7008);   // G_SETOTHERMODE_L render mode 0x0F0A7008
    // u32[] 16-colour palettes by index (No Mercy's A_TLUT_TABLE, 0x80144800); the index is not checked.
    u32 tlut = mem_u32(0x800E2E80 + 4 * mem_s16(item));
    dl_put(start + 16, 0xFD100000, tlut - 0x80000000u);  // G_SETTIMG: the palette
    dl_put(start + 24, 0xE8000000, 0);           // G_RDPTILESYNC
    dl_put(start + 32, 0xF5000100, 0x07000000);  // G_SETTILE tile 7, TMEM 0x100
    dl_put(start + 40, 0xE6000000, 0);           // G_RDPLOADSYNC
    dl_put(start + 48, 0xF0000000, 0x0703C000);  // G_LOADTLUT tile 7, 16 colours
    dl_put(start + 56, 0xE7000000, 0);           // G_RDPPIPESYNC
    dl_put(start + 64, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR 0, 0, 0, 255
    dl_put(start + 72, 0xFB000000, 0xFFFFFFFF);  // G_SETENVCOLOR white
    dl_put(start + 80, 0xE3001201, 0);           // G_SETOTHERMODE_H G_TF_POINT
    dl_put(start + 88, 0xE3000C00, 0);           // G_SETOTHERMODE_H G_TP_NONE
    u32 cur = start + 96;
    f32 align_factor = (f32)((f64)align * 0.5);  // double constant 0x800E4150
    f32 x = (f32)mem_s16(item + 4) - (f32)mem_s16(image + 16) * align_factor;
    f32 y = (f32)mem_s16(item + 6);
    dl_textured_rect(&cur, mem_u32(image + 4) - 0x80000000u, 2, 0, mem_s16(image + 12), mem_s16(image + 14), 64, 32,
                     0, 0, mem_s16(image + 16), mem_s16(image + 14), x, y);
    dl_put(cur, 0xE7000000, 0);                // G_RDPPIPESYNC
    dl_put(cur + 8, 0xE3000C00, 0x00080000);   // G_SETOTHERMODE_H G_TP_PERSP
    dl_put(cur + 16, 0xE3001201, 0x00002000);  // G_SETOTHERMODE_H G_TF_BILERP
    *dl = cur + 24;
}

// N64 0x80099E2C: draws a paletted image at (x, y) into the list at *dl. The cursor is advanced by what it wrote.
// No Mercy: dl_sprite (0x800DB420). No difference found.
// - Loads its 16-colour palette `tlut` (G_SETTIMG, G_SETTILE tile 7 at TMEM 0x100, G_LOADTLUT 16 colours).
// - dl_textured_rect (main segment) on the texels at image + 8 (image +0 / +1: width - 1 / height - 1, u8).
// - Then G_RDPPIPESYNC.
void dl_sprite(u32 *dl, u32 image, u32 tlut, f32 x, f32 y) {
    u32 start = *dl;
    dl_put(start, 0xFD100000, tlut - 0x80000000u);  // G_SETTIMG RGBA16 width 1: the palette (physical address)
    dl_put(start + 8, 0xE8000000, 0);               // G_RDPTILESYNC
    dl_put(start + 16, 0xF5000100, 0x07000000);     // G_SETTILE tile 7, TMEM 0x100
    dl_put(start + 24, 0xE6000000, 0);              // G_RDPLOADSYNC
    dl_put(start + 32, 0xF0000000, 0x0703C000);     // G_LOADTLUT tile 7, 16 colours
    dl_put(start + 40, 0xE7000000, 0);              // G_RDPPIPESYNC
    u32 cur = start + 48;
    s32 last_column = mem_u8(image), last_row = mem_u8(image + 1);
    dl_textured_rect(&cur, image + 0x80000008u, 2, 0, last_column + 1, last_row + 1, 128, 16, 0, 0, last_column,
                     last_row + 1, x, y);
    dl_put(cur, 0xE7000000, 0);  // G_RDPPIPESYNC
    *dl = cur + 8;
}

// N64 0x80090380: allocates a HUD sprite: three heap buffers (64-byte vertices at +12, 96-byte fixed list at +20,
// 512-byte per-frame list at +16), writes the fixed quad list and a per-frame list that sets the render mode and
// combiner and branches to the fixed list.
// No Mercy: hud_sprite_alloc (0x800DC260). Revenge does not call mesh_part_alloc or hud_rect_dl:
// - It allocates the three buffers itself with heap_alloc; the fixed list lives at +20 (not +28).
// - It writes the per-frame list (+16) itself: G_SETOTHERMODE_L 0x0F0A4000, G_SETCOMBINE 0xFFFE793C, then G_DL
//   branch to the fixed list (or G_ENDDL when that allocation failed).
// - Halves +8 / +10 are set to 1.
// - sprite_init, bytes +0 / +2 / +1 = 1 / 4 / 2.
// - Fixed list: [mode 2: G_TT_IA16 / other non-zero: G_TF_POINT], flat shading, G_VTX 4 vertices from +12,
//   G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, smooth shading, [mode 2: G_TT_RGBA16 / other non-zero: G_TF_BILERP],
//   G_ENDDL. Mode 0 writes neither optional command.
void hud_sprite_alloc(u32 sprite, u16 mode) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    u32 verts = heap_alloc(64);
    mem_w32(sprite + 12, verts);  // vertices (4 x 16 bytes)
    u32 fixed_list = heap_alloc(96);
    mem_w32(sprite + 20, fixed_list);  // fixed quad list
    u32 frame_list = heap_alloc(512);
    u32 cmd = mem_u32(sprite + 20);
    mem_w32(sprite + 16, frame_list);  // per-frame list
    if (mode != 0) {
        if (mode == 2) {
            mem_w32(cmd, 0xE3001001);  // G_SETOTHERMODE_H G_TT_IA16
            mem_w32(cmd + 4, 0x0000C000);
        } else {
            mem_w32(cmd, 0xE3001201);  // G_SETOTHERMODE_H G_TF_POINT
            mem_w32(cmd + 4, 0);
        }
        cmd += 8;
    }
    mem_w32(cmd, 0xD9DFFFFF);  // G_GEOMETRYMODE clear G_SHADING_SMOOTH
    mem_w32(cmd + 4, 0);
    cmd += 8;
    u32 vtx_cmd = cmd;
    mem_w32(vtx_cmd, 0x01004008);  // G_VTX 4 vertices to slot 0
    cmd += 8;
    mem_w32(vtx_cmd + 4, virt_to_phys(mem_u32(sprite + 12)));
    mem_w32(cmd, 0x06000204);  // G_TRI2 (0,1,2) (2,1,3)
    mem_w32(cmd + 4, 0x00040206);
    mem_w32(cmd + 8, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 12, 0);
    mem_w32(cmd + 16, 0xD9FFFFFF);  // G_GEOMETRYMODE set G_SHADING_SMOOTH
    mem_w32(cmd + 20, 0x00200000);
    cmd += 24;
    if (mode != 0) {
        if (mode == 2) {
            mem_w32(cmd, 0xE3001001);  // G_SETOTHERMODE_H G_TT_RGBA16
            mem_w32(cmd + 4, 0x00008000);
        } else {
            mem_w32(cmd, 0xE3001201);  // G_SETOTHERMODE_H G_TF_BILERP
            mem_w32(cmd + 4, 0x00002000);
        }
        cmd += 8;
    }
    mem_w32(cmd, 0xDF000000);  // G_ENDDL
    mem_w32(cmd + 4, 0);
    u32 list = mem_u32(sprite + 16);
    mem_w16(sprite + 8, 1);
    mem_w16(sprite + 10, 1);
    mem_w32(list, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x0F0A4000
    mem_w32(list + 4, 0x0F0A4000);
    mem_w32(list + 8, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(list + 12, 0xFFFE793C);
    list += 16;
    if (mem_u32(sprite + 20) != 0) {
        mem_w32(list, 0xDE010000);  // G_DL branch (no push) to the fixed list
        mem_w32(list + 4, mem_u32(sprite + 20) - 0x80000000u);
    } else {
        mem_w32(list, 0xDF000000);  // G_ENDDL
        mem_w32(list + 4, 0);
    }
}

// N64 0x800906D8: loads a HUD sprite's texture (texture_load_bind), converts its 16-colour palette (+28) to IA16
// on the given channel, and writes the textured header (render mode, combiner) at the start of its per-frame
// list (+16).
// No Mercy: hud_msg_quad_set_texture (0x800DC75C). Revenge takes the texture / palette files and the channel as
// arguments (no queue record, no brightest-colour store, no strongest-channel pick); the header is two commands
// (no G_SETOTHERMODE_H cycle type) at +16. It matches No Mercy's hud_sprite_set_texture better.
void hud_sprite_set_texture(u32 sprite, s16 texture_file, s16 palette_file, u8 channel) {
    texture_load_bind(sprite, texture_file, palette_file);
    // Revenge's symbol is hud_palette_strongest_channel, but the code converts the 16 TLUT entries to IA16
    // (No Mercy tlut_channel_to_ia16).
    hud_palette_strongest_channel(mem_u32(sprite + 28), channel);
    u32 list = mem_u32(sprite + 16);
    mem_w32(list, 0xE200001C);  // G_SETOTHERMODE_L render mode 0x00504240
    mem_w32(list + 4, 0x00504240);
    mem_w32(list + 8, 0xFC121824);  // G_SETCOMBINE (texture x shade)
    mem_w32(list + 12, 0xFF33FFFF);
}

// N64 0x80007960: converts a 16-entry RGBA5551 palette at `tlut` in place to IA16 texels of full intensity whose
// alpha comes from one channel: channel 0 red (entry >> 8), 1 green (entry >> 3), else blue (entry << 2), masked
// to 0xF8 (c); the alpha is c + 7, or 0 for c = 0; the intensity byte is 0xFF. Despite its name it returns nothing
// and picks no channel (the caller passes it).
// No Mercy: hud_palette_strongest_channel (0x800DC52C). A different function: No Mercy's scans a sprite's palette
// for the strongest channel and returns it; this one is a tlut_channel_to_ia16 variant (intensity 0xFF, alpha
// c + 7) and matches neither No Mercy's name nor its body.
void hud_palette_strongest_channel(u32 tlut, u8 channel) {
    for (u32 i = 0; i < 16; i++, tlut += 2) {
        u32 e = mem_u16(tlut);
        u32 v;
        if (channel == 1)
            v = e >> 3;
        else if (channel == 0)
            v = e >> 8;
        else
            v = e << 2;
        u32 c = v & 0xF8;
        if (c != 0)
            c += 7;
        mem_w16(tlut, (u16)(c | 0xFF00));
    }
}

// N64 0x80004B34: sets up node `node` with node_init(node, kind, x, y, z) and clears its part record `part`: bytes
// +0..+5 and the words +12..+36.
// No Mercy: hud_node_init (0x800DC100). Not the same function (the pairing is by name only): No Mercy's places a HUD
// glyph node; this one is node_init plus clearing a second record, as World Tour's hud_node_init (0x800925E0).
void hud_node_init(u32 node, u32 part, s8 kind, f32 x, f32 y, f32 z) {
    node_init(node, kind, x, y, z);
    mem_w8(part + 0, 0);
    mem_w8(part + 1, 0);
    mem_w8(part + 2, 0);
    mem_w8(part + 3, 0);
    mem_w8(part + 4, 0);
    mem_w8(part + 5, 0);
    mem_w32(part + 12, 0);
    mem_w32(part + 16, 0);
    mem_w32(part + 20, 0);
    mem_w32(part + 24, 0);
    mem_w32(part + 28, 0);
    mem_w32(part + 32, 0);
    mem_w32(part + 36, 0);
}

}  // namespace revenge
