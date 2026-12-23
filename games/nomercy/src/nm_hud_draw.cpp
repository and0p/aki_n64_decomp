// The HUD's drawing side: its four sprite records (52 bytes at 0x80158D30), their render nodes (220 bytes at 0x801589C0),
// the layout slots (36 bytes at 0x80158E04) and the RDP display lists they write (0x800DB420-0x800DCC70).
#include "nm_hud_draw.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_boot.h"
#include "nm_main_texdl.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_HUD_LAYOUT = 0x80158E04,   // 4 layout slots of 36 bytes (see hud_layout_init)
    A_TLUT_TABLE = 0x80144800,   // u32[]: 16-colour palettes by index (0x80144740 + 32 * i for 0-5, then 0)
};

// Sprite record offsets (52 bytes): +0 u8 1, +1 u8 2, +2 s8 4 (set by hud_sprite_alloc), +8 / +10 s16 size,
// +16 / +20 the vertex buffer (4 vertices, 64 bytes), +24 its per-frame display list (24 commands), +28 its fixed
// display list, +36 pointer to its 16-entry 5551 palette (lw 36(a0)). (OUT_RGB = 32: hud_palette_brightest_rgb writes its RGB888
// to +32..34 of its second argument `out`, which hud_msg_quad_set_texture passes as `rec`, not the sprite.)
enum : u32 { SPR_VERTS = 20, SPR_DL = 24, SPR_DL_FIXED = 28, OUT_RGB = 32, SPR_TLUT = 36 };

inline void dl_put(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// The three-command header hud_sprite_set_texture and hud_msg_quad_set_texture write over the start of the sprite's per-frame list.
void tex_header(u32 sprite) {
    u32 p = mem_u32(sprite + SPR_DL);
    dl_put(p, 0xE200001C, 0x00504240);       // G_SETOTHERMODE_L render mode 0x00504240
    dl_put(p + 8, 0xFC121824, 0xFF33FFFF);   // G_SETCOMBINE (texture x shade)
    dl_put(p + 16, 0xE3000A01, 0x00000000);  // G_SETOTHERMODE_H cycle type: G_CYC_1CYCLE
}

}  // namespace

// N64 0x800DB420: draws a paletted image at (x, y) into the list at *dl. The cursor is advanced by what it wrote.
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

// N64 0x800DB560: a filled rectangle (ulx, uly)-(lrx, lry) in primitive colour black, alpha 128, into the list at *dl:
// G_SETPRIMCOLOR, render mode 0x00504240, G_CC_PRIMITIVE combine, G_CYC_1CYCLE, G_FILLRECT, G_RDPPIPESYNC.
void hud_quad_dl(u32 *dl, s32 ulx, s32 uly, s32 lrx, s32 lry) {
    u32 start = *dl;
    dl_put(start, 0xFA000000, 0x00000080);       // G_SETPRIMCOLOR 0, 0, 0, 128
    dl_put(start + 8, 0xE200001C, 0x00504240);   // G_SETOTHERMODE_L render mode
    dl_put(start + 16, 0xFCFFFFFF, 0xFFFDF6FB);  // G_SETCOMBINE G_CC_PRIMITIVE
    dl_put(start + 24, 0xE3000A01, 0);           // G_SETOTHERMODE_H G_CYC_1CYCLE
    dl_put(start + 32, 0xF6000000 | ((u32)lrx & 0x3FF) << 14 | ((u32)lry & 0x3FF) << 2,
           ((u32)ulx & 0x3FF) << 14 | ((u32)uly & 0x3FF) << 2);  // G_FILLRECT
    dl_put(start + 40, 0xE7000000, 0);           // G_RDPPIPESYNC
    *dl = start + 48;
}

// N64 0x800DBE60: draws a text item into the list at *dl, nothing when item +0 is -1.
// - The item: s16 +0 palette index into 0x80144800; s16 +2 alignment (x -= image width * align * 0.5: 0 left,
//   1 centred, 2 right); s16 +4 x; s16 +6 y; u32 +8 the image (+4 texels, s16 +12 / +14 / +16 sizes passed to
//   dl_textured_rect; +16 is the width used to align).
// - Writes the combine / render mode / cycle, loads the palette, white environment, opaque black primitive, point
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
    dl_put(start + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H G_CYC_1CYCLE
    u32 tlut = mem_u32(A_TLUT_TABLE + 4 * mem_s16(item));
    dl_put(start + 24, 0xFD100000, tlut - 0x80000000u);  // G_SETTIMG: the palette
    dl_put(start + 32, 0xE8000000, 0);           // G_RDPTILESYNC
    dl_put(start + 40, 0xF5000100, 0x07000000);  // G_SETTILE tile 7, TMEM 0x100
    dl_put(start + 48, 0xE6000000, 0);           // G_RDPLOADSYNC
    dl_put(start + 56, 0xF0000000, 0x0703C000);  // G_LOADTLUT tile 7, 16 colours
    dl_put(start + 64, 0xE7000000, 0);           // G_RDPPIPESYNC
    dl_put(start + 72, 0xFA000000, 0x000000FF);  // G_SETPRIMCOLOR 0, 0, 0, 255
    dl_put(start + 80, 0xFB000000, 0xFFFFFFFF);  // G_SETENVCOLOR white
    dl_put(start + 88, 0xE3001201, 0);           // G_SETOTHERMODE_H G_TF_POINT
    dl_put(start + 96, 0xE3000C00, 0);           // G_SETOTHERMODE_H G_TP_NONE
    u32 cur = start + 104;
    f32 half = (f32)((f64)align * 0.5);  // double constant 0x8014E160
    f32 x = (f32)mem_s16(item + 4) - (f32)mem_s16(image + 16) * half;
    f32 y = (f32)mem_s16(item + 6);
    dl_textured_rect(&cur, mem_u32(image + 4) - 0x80000000u, 2, 0, mem_s16(image + 12), mem_s16(image + 14), 64, 32,
                     0, 0, mem_s16(image + 16), mem_s16(image + 14), x, y);
    dl_put(cur, 0xE7000000, 0);               // G_RDPPIPESYNC
    dl_put(cur + 8, 0xE3000C00, 0x00080000);  // G_SETOTHERMODE_H G_TP_PERSP
    dl_put(cur + 16, 0xE3001201, 0x00002000);  // G_SETOTHERMODE_H G_TF_BILERP
    *dl = cur + 24;
}

// N64 0x800DC100: sets up a HUD node (kind 5 at the origin), gives it an empty display list with room for `dl_commands`
// commands (hud_image_build in the main segment: with no glyph its dl_commands, here (f32)dl_commands taken unsigned, is the size to
// allocate, 8 bytes a command; y 0), updates its tree, then hides it (display record flag 0x80) at depth -3000.
void hud_node_init(u32 node, u32 dl_commands) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    f64 commands_f64 = (f64)(s32)dl_commands;
    if ((s32)dl_commands < 0)
        commands_f64 = commands_f64 + 4294967296.0;  // double constant 0x8014E170: the unsigned conversion
    hud_image_build(node, 0, (f32)commands_f64, 0.0f);
    node_tree_update(node);
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -3000.0f);
}

// N64 0x800DC1B4: sets the sprite's size to 1 x 1 and writes its per-frame list: render mode 0x0F0A4000, G_CC_SHADE
// combine, G_CYC_1CYCLE, then a branch (G_DL, no push) to its fixed list at +28, or G_ENDDL when there is none.
// The +24 pointer is not advanced: later writers overwrite the first three commands.
void hud_rect_dl(u32 sprite) {
    u32 list = mem_u32(sprite + SPR_DL);
    mem_w16(sprite + 8, 1);
    mem_w16(sprite + 10, 1);
    dl_put(list, 0xE200001C, 0x0F0A4000);       // G_SETOTHERMODE_L render mode 0x0F0A4000
    dl_put(list + 8, 0xFCFFFFFF, 0xFFFE793C);   // G_SETCOMBINE G_CC_SHADE
    dl_put(list + 16, 0xE3000A01, 0);           // G_SETOTHERMODE_H G_CYC_1CYCLE
    if (mem_u32(sprite + SPR_DL_FIXED))
        dl_put(list + 24, 0xDE010000, mem_u32(sprite + SPR_DL_FIXED) - 0x80000000u);  // G_DL branch
    else
        dl_put(list + 24, 0xDF000000, 0);  // G_ENDDL
}

// N64 0x800DC260: allocates a HUD sprite.
// - sprite_init, bytes +0 / +1 / +2 = 1 / 2 / 4, mesh_part_alloc (4 vertices, 24, 24 commands).
// - Writes its fixed list at +28: [mode 2: G_TT_IA16 / other non-zero: G_TF_POINT], flat shading, G_VTX 4 vertices
//   from +20, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, smooth shading, [mode 2: G_TT_RGBA16 / other non-zero:
//   G_TF_BILERP], G_ENDDL. Mode 0 writes neither optional command.
// - Then hud_rect_dl.
void hud_sprite_alloc(u32 sprite, u16 mode) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    mesh_part_alloc(sprite, mem_s8(sprite + 2), 24, 24);
    u32 cmd = mem_u32(sprite + SPR_DL_FIXED);
    if (mode != 0) {
        if (mode == 2)
            dl_put(cmd, 0xE3001001, 0x0000C000);  // G_SETOTHERMODE_H G_TT_IA16
        else
            dl_put(cmd, 0xE3001201, 0);  // G_SETOTHERMODE_H G_TF_POINT
        cmd += 8;
    }
    dl_put(cmd, 0xD9DFFFFF, 0);  // G_GEOMETRYMODE clear G_SHADING_SMOOTH
    cmd += 8;
    u32 vtx_cmd = cmd;
    mem_w32(vtx_cmd, 0x01004008);  // G_VTX 4 vertices to slot 0
    cmd += 8;
    mem_w32(vtx_cmd + 4, virt_to_phys(mem_u32(sprite + SPR_VERTS)));
    dl_put(cmd, 0x06000204, 0x00040206);       // G_TRI2 (0,1,2) (2,1,3)
    dl_put(cmd + 8, 0xE7000000, 0);            // G_RDPPIPESYNC
    dl_put(cmd + 16, 0xD9FFFFFF, 0x00200000);  // G_GEOMETRYMODE set G_SHADING_SMOOTH
    cmd += 24;
    if (mode != 0) {
        if (mode == 2)
            dl_put(cmd, 0xE3001001, 0x00008000);  // G_SETOTHERMODE_H G_TT_RGBA16
        else
            dl_put(cmd, 0xE3001201, 0x00002000);  // G_SETOTHERMODE_H G_TF_BILERP
        cmd += 8;
    }
    dl_put(cmd, 0xDF000000, 0);  // G_ENDDL
    hud_rect_dl(sprite);
}

// N64 0x800DC3F8: builds a HUD render node.
// - node_init (kind 5 at the origin), node_attach_display(node, 0), draw_list_add_unique.
// - Its matrix at +156 = look-at (eye (0, 240, -1), at (0, 240, 0), up (0, -1, 0)) x ortho (0..480, 0..240,
//   near -1, far 10, scale 1).
// - Byte +25 = 1; hidden (display record flag 0x80), depth -5000, +32 = 100.
void hud_node_build(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], look[16], out[16];
    mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_look_at(look, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(look, ortho, out);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, out[i]);
    mem_w8(node + 25, 1);
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// N64 0x800DC52C: the colour channel (0 red, 1 green, 2 blue: shifts 11 / 6 / 1 from 0x80144C1C) holding the highest
// 5-bit value anywhere in the sprite's 16-entry palette (+36), skipping 0xFFFF entries; ties keep the first found.
// Not a width: tlut_channel_to_ia16 takes the result.
u8 hud_palette_strongest_channel(u32 sprite) {
    s32 best = 0;
    u32 channel = 0;
    u32 entry = mem_u32(sprite + SPR_TLUT);
    for (u32 i = 0; i < 16; i++, entry += 2) {
        u32 color = mem_u16(entry);
        if (color == 0xFFFF)
            continue;
        for (u32 component = 0; component < 3; component++) {
            s32 level = (s32)(color >> mem_s8(A_RGB_SHIFTS + component)) & 0x1F;
            if (best < level) {
                best = level;
                channel = component;
            }
        }
    }
    return (u8)channel;
}

// N64 0x800DC5A8: finds the palette entry (sprite +36) with the highest 5-bit channel (first found on ties; 0xFFFF
// entries count here) and writes its colour as RGB888 to out +32..34, each non-zero byte raised by 7; all 255 when
// every channel of every entry is 0. Not a height.
void hud_palette_brightest_rgb(u32 sprite, u32 out) {
    s32 best = 0;
    s32 entry = -1;
    u32 entry_addr = mem_u32(sprite + SPR_TLUT);
    for (u32 i = 0; i < 16; i++, entry_addr += 2) {
        u32 color = mem_u16(entry_addr);
        for (u32 component = 0; component < 3; component++) {
            s32 level = (s32)(color >> mem_s8(A_RGB_SHIFTS + component)) & 0x1F;
            if (best < level) {
                best = level;
                entry = (s32)i;
            }
        }
    }
    if ((s8)entry < 0) {
        for (u32 component = 0; component < 3; component++)
            mem_w8(out + OUT_RGB + component, 255);
        return;
    }
    u32 color = mem_u16(mem_u32(sprite + SPR_TLUT) + 2 * (u32)(s8)entry);
    mem_w8(out + OUT_RGB + 0, (u8)((color >> 8) & 0xF8));
    mem_w8(out + OUT_RGB + 1, (u8)((color >> 3) & 0xF8));
    mem_w8(out + OUT_RGB + 2, (u8)((color << 2) & 0xF8));
    for (u32 component = 0; component < 3; component++) {
        u8 byte = mem_u8(out + OUT_RGB + component);
        if (byte)
            mem_w8(out + OUT_RGB + component, (u8)(byte + 7));
    }
}

// N64 0x800DC6A4: binds a texture to the sprite (texture_load_bind, main segment).
// - Recolours its palette as intensity from `channel` (tlut_channel_to_ia16; channel 16 = pick the strongest with
//   hud_palette_strongest_channel).
// - Then writes the textured header over the start of its per-frame list.
void hud_sprite_set_texture(u32 sprite, s16 texture_file, s16 palette_file, u8 channel) {
    texture_load_bind(sprite, texture_file, palette_file);
    if (channel == 16)
        channel = hud_palette_strongest_channel(sprite);
    tlut_channel_to_ia16(mem_u32(sprite + SPR_TLUT), channel);
    tex_header(sprite);
}

// N64 0x800DC75C: as hud_sprite_set_texture for texture (u16 rec +4 + 1, rec +4), always picking the strongest
// channel, and first storing the palette's brightest colour in rec +32..34 (hud_palette_brightest_rgb).
void hud_msg_quad_set_texture(u32 sprite, u32 rec) {
    u16 palette_file = mem_u16(rec + 4);
    texture_load_bind(sprite, (s16)(palette_file + 1), (s16)palette_file);
    u8 channel = hud_palette_strongest_channel(sprite);
    hud_palette_brightest_rgb(sprite, rec);
    tlut_channel_to_ia16(mem_u32(sprite + SPR_TLUT), channel);
    tex_header(sprite);
}

// N64 0x800DCA68: sets up the four HUD layout slots (36 bytes at 0x80158E04: s16 +0 = 0, u8 +2 / +3 = 0, s16 +4 / +6 =
// 240 / 120, u32 +8 = 0, f32 +12 / +16 = 240 / 120, f32 +20 / +24 = 2.4 / 1.8, u8 +28..30 = 255), allocating each
// one's sprite (mode 2, the IA16 palette) and building its render node.
void hud_layout_init() {
    for (u32 i = 0; i < 4; i++) {
        u32 layout = A_HUD_LAYOUT + 36 * i;
        mem_w8(layout + 2, 0);
        mem_w16(layout + 0, 0);
        mem_w32(layout + 8, 0);
        mem_wf32(layout + 12, 240.0f);
        mem_wf32(layout + 16, 120.0f);
        mem_w8(layout + 3, 0);
        mem_w16(layout + 4, 240);
        mem_w16(layout + 6, 120);
        mem_wf32(layout + 20, 2.4f);  // 0x4019999A
        mem_wf32(layout + 24, 1.8f);  // 0x3FE66666
        mem_w8(layout + 28, 255);
        mem_w8(layout + 29, 255);
        mem_w8(layout + 30, 255);
        hud_sprite_alloc(A_MSG_SPRITES + 52 * i, 2);
        hud_node_build(A_MSG_NODES + 220 * i);
    }
}

// N64 0x800DCBF0: clears the HUD message and its timer, then hides the four HUD nodes and frees their sprites.
void hud_msg_quads_free() {
    mem_w32(A_MSG_PTR, 0);
    mem_w16(A_MSG_FILE_BASE, 0);
    for (u32 i = 0; i < 4; i++) {
        u32 rec = mem_u32(A_MSG_NODES + 220 * i + 20);
        mem_w32(rec, mem_u32(rec) | 0x80);
        sprite_free(A_MSG_SPRITES + 52 * i);
    }
}

}  // namespace nm
