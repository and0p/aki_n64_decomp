// wt_hud_draw.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud_draw.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80092A00: binds a texture / palette file pair to a HUD sprite and writes its textured header.
// - texture_load_bind binds the pair.
// - tlut_channel_to_ia16_alpha tints its palette (+28) on the given channel.
// - Writes render mode and combiner at the start of the sprite's per-frame list (+16), and TLUT type IA16 over the
//   first command (RGBA16) of its fixed quad list (+20).
// Revenge: hud_sprite_set_texture (0x800906D8). What differs:
// - The palette step is the overlay's tlut_channel_to_ia16_alpha (Revenge calls the main-code
//   tlut_channel_to_ia16_alpha, 0x80007960).
// - The commands are F3D (render mode 0xB900031D, Revenge's F3DEX2 0xE200001C).
// - A third command, G_SETOTHERMODE_H TLUT type IA16, goes into the second list at +20.
void hud_sprite_set_texture(u32 sprite, s16 texture_file, s16 palette_file, u8 channel) {
    texture_load_bind(sprite, texture_file, palette_file);
    tlut_channel_to_ia16_alpha(mem_u32(sprite + 28), channel);
    u32 list = mem_u32(sprite + 16);
    mem_w32(list, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode 0x00504240
    mem_w32(list + 4, 0x00504240);
    mem_w32(list + 8, 0xFC121824);  // G_SETCOMBINE (texture x shade)
    mem_w32(list + 12, 0xFF33FFFF);
    u32 list2 = mem_u32(sprite + 20);
    mem_w32(list2 + 4, 0xC000);  // G_SETOTHERMODE_H (F3D) shift 14, 2 bits: G_TT_IA16
    mem_w32(list2, 0xBA000E02);
}

// N64 0x80098B84: draws a text item into the list at *dl, nothing when item +0 is -1.
// - The item: s16 +0 palette index into the u32 table 0x800E64F0; s16 +2 alignment (x -= image width * align *
//   0.5); s16 +4 x; s16 +6 y; u32 +8 the image (+4 texels, s16 +12 / +14 / +16 sizes passed to dl_textured_rect;
//   +16 is the width used to align).
// - Writes the combine and render mode, loads the palette, opaque black primitive, white environment, point
//   filtering and no perspective; then the textured rectangle; then restores perspective and bilinear filtering.
// Revenge: hud_text_dl (0x800986DC). What differs:
// - F3D commands instead of F3DEX2 (render mode 0xB900031D, G_SETOTHERMODE_H 0xBA..., the order of filter and
//   perspective words the same).
// - The palette table is 0x800E64F0 and the palette address is made by adding 0x80000000 (the same bits as
//   Revenge's subtraction).
void hud_text_dl(u32 *dl, u32 item) {
    if (mem_s16(item) == text_palette::Hidden)
        return;
    u32 cur = *dl;
    s32 align = mem_s16(item + 2);
    u32 image = mem_u32(item + 8);
    mem_w32(cur, 0xFC5196A3);  // G_SETCOMBINE
    mem_w32(cur + 4, 0x112CFE7F);
    mem_w32(cur + 8, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode 0x0F0A7008
    mem_w32(cur + 12, 0x0F0A7008);
    mem_w32(cur + 16, 0xFD100000);  // G_SETTIMG: the palette
    // u32[] 16-colour palettes by index (0x800E64F0); the index is not checked.
    mem_w32(cur + 20, mem_u32(0x800E64F0 + 4 * mem_s16(item)) + 0x80000000u);
    f32 align_factor = (f32)((f64)align * 0.5);
    mem_w32(cur + 24, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(cur + 28, 0);
    mem_w32(cur + 32, 0xF5000100);  // G_SETTILE tile 7, TMEM 0x100
    mem_w32(cur + 36, 0x07000000);
    mem_w32(cur + 40, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(cur + 44, 0);
    mem_w32(cur + 48, 0xF0000000);  // G_LOADTLUT tile 7, 16 colours
    mem_w32(cur + 52, 0x0703C000);
    mem_w32(cur + 56, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 60, 0);
    mem_w32(cur + 64, 0xFA000000);  // G_SETPRIMCOLOR 0, 0, 0, 255
    mem_w32(cur + 68, 0x000000FF);
    mem_w32(cur + 72, 0xFB000000);  // G_SETENVCOLOR white
    mem_w32(cur + 76, 0xFFFFFFFF);
    mem_w32(cur + 80, 0xBA000C02);  // G_SETOTHERMODE_H (F3D) G_TF_POINT
    mem_w32(cur + 84, 0);
    mem_w32(cur + 88, 0xBA001301);  // G_SETOTHERMODE_H (F3D) G_TP_NONE
    mem_w32(cur + 92, 0);
    cur += 96;
    f32 x = (f32)mem_s16(item + 4) - (f32)mem_s16(image + 16) * align_factor;
    f32 y = (f32)mem_s16(item + 6);
    dl_textured_rect(&cur, mem_u32(image + 4) + 0x80000000u, 2, 0, mem_s16(image + 12), mem_s16(image + 14), 64, 32,
                     0, 0, mem_s16(image + 16), mem_s16(image + 14), x, y);
    mem_w32(cur, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    mem_w32(cur + 8, 0xBA001301);  // G_SETOTHERMODE_H (F3D) G_TP_PERSP
    mem_w32(cur + 12, 0x00080000);
    mem_w32(cur + 16, 0xBA000C02);  // G_SETOTHERMODE_H (F3D) G_TF_BILERP
    mem_w32(cur + 20, 0x00002000);
    *dl = cur + 24;
}

// N64 0x800926E8: allocates a HUD sprite.
// - sprite_init, bytes +0 / +2 / +1 = 1 / 4 / 2.
// - Three heap buffers: 64-byte vertices at +12, 64-byte fixed list at +20, 512-byte per-frame list at +16.
// - Writes the fixed quad list (F3DEX commands), then hud_rect_dl writes the per-frame list that branches to it.
// Revenge: hud_sprite_alloc (0x80090380). What differs:
// - No mode argument: the fixed list always starts and ends with G_SETOTHERMODE_H G_TT_RGBA16 (0xBA000E02 / 0x8000,
//   the F3D encoding), and has no shading-mode commands.
// - The fixed list is 64 bytes (Revenge 96) and in the F3D/F3DEX encoding: G_VTX 0x0400103F, G_TRI2 0xB1,
//   G_RDPPIPESYNC, G_ENDDL 0xB8000000.
// - The per-frame list and halves +8 / +10 are written by hud_rect_dl (No Mercy's shape), not inline.
// - Fixed list: G_TT_RGBA16, G_VTX 4 vertices from +12, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, G_TT_RGBA16, G_ENDDL.
void hud_sprite_alloc(u32 sprite) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    mem_w32(sprite + 12, heap_alloc(64));   // vertices (4 x 16 bytes)
    mem_w32(sprite + 20, heap_alloc(64));   // fixed quad list
    mem_w32(sprite + 16, heap_alloc(512));  // per-frame list
    u32 cmd = mem_u32(sprite + 20);
    mem_w32(cmd + 4, 0x8000);      // G_SETOTHERMODE_H G_MDSFT_TEXTLUT: G_TT_RGBA16
    mem_w32(cmd + 0, 0xBA000E02);
    u32 vtx_cmd = cmd + 8;
    mem_w32(vtx_cmd, 0x0400103F);  // G_VTX (F3DEX) 4 vertices to slot 0
    cmd = vtx_cmd + 8;
    mem_w32(vtx_cmd + 4, virt_to_phys(mem_u32(sprite + 12)));
    mem_w32(cmd + 0, 0xB1000204);  // G_TRI2 (0,1,2) (2,1,3)
    mem_w32(cmd + 4, 0x00040206);
    mem_w32(cmd + 8, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 12, 0);
    mem_w32(cmd + 20, 0x8000);     // G_SETOTHERMODE_H G_MDSFT_TEXTLUT: G_TT_RGBA16 (the same command again)
    mem_w32(cmd + 16, 0xBA000E02);
    mem_w32(cmd + 24, 0xB8000000);  // G_ENDDL (F3D)
    mem_w32(cmd + 28, 0);
    hud_rect_dl(sprite);
}

// N64 0x800927EC: builds a HUD render node.
// Revenge: hud_node_build (0x800905A4). No difference found.
// - node_init (kind 5 at the origin), node_attach_display(node, 0), draw_list_add_unique.
// - Its matrix at +156 = look-at (eye (0, 240, -1), at (0, 240, 0), up (0, -1, 0)) x ortho (0..480, 0..240,
//   near -1, far 10, scale 1); mtx_mul writes straight into node + 156 in the original, the host multiplies into a
//   local and copies it there.
// - Byte +25 = 1; hidden (display record flag 0x80), display record +36 = -5000 (f32 0x800E6864), +32 = 100.
void hud_node_build(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    node_attach_display(node, 0);
    draw_list_add_unique(node);
    f32 ortho[16], look[16], product[16];
    mtx_ortho(ortho, 0.0f, 480.0f, 0.0f, 240.0f, -1.0f, 10.0f, 1.0f);
    mtx_lookat(look, 0.0f, 240.0f, -1.0f, 0.0f, 240.0f, 0.0f, 0.0f, -1.0f, 0.0f);
    mtx_mul(look, ortho, product);  // the original's third argument is node + 156 itself
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, product[i]);
    u32 disp = mem_u32(node + 20);
    mem_w8(node + 25, 1);
    mem_w32(disp, mem_u32(disp) | node_display::Hidden);
    mem_wf32(mem_u32(node + 20) + 36, -5000.0f);  // f32 0x800E6864
    mem_wf32(mem_u32(node + 20) + 32, 100.0f);
}

// The compiler's inline f32 -> u32 conversion as this game's hud_countout_digit_popup has it (no N64 address of its
// own; static
// here). Rounds toward zero; a value the s32 conversion rejects (>= 2^31, < -2^31, NaN) is converted less 2^31
// with the top bit set, or gives 0xFFFFFFFF if that fails too; a negative result (v <= -1) gives 0xFFFFFFFF.
// Unlike Revenge's hud_popup_f32_to_u32, which has no negative case.
u32 hud_panel_f32_to_u32(f32 v) {
    if (!(v >= -2147483648.0f && v < 2147483648.0f)) {  // cvt.w.s raised invalid / overflow
        f32 less = v - 2147483648.0f;
        if (!(less >= -2147483648.0f && less < 2147483648.0f))
            return 0xFFFFFFFFu;
        return (u32)(s32)less | 0x80000000u;
    }
    s32 r = (s32)v;
    if (r < 0)
        return 0xFFFFFFFFu;
    return (u32)r;
}

// N64 0x800925E0: sets up a HUD image node: node_init (kind 5 at the origin), an empty image list
// (hud_image_build with no image), node_tree_update, hidden (display record flag 0x80) at depth -3000 (display
// record +36, f32 0x800E6860).
void hud_node_init(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(node, 0, 0.0f, 0.0f);
    node_tree_update(node);
    u32 display = mem_u32(node + 20);
    mem_w32(display, mem_u32(display) | node_display::Hidden);
    mem_wf32(mem_u32(node + 20) + 36, -3000.0f);
}

// N64 0x80092660: writes a HUD sprite's per-frame list (+16): s16 +8 / +10 = 1, render mode, a shade-only combiner,
// then a branch to the fixed quad list (+20) when there is one, else G_ENDDL.
void hud_rect_dl(u32 sprite) {
    u32 list = mem_u32(sprite + 16);
    mem_w16(sprite + 8, 1);
    mem_w16(sprite + 10, 1);
    mem_w32(list + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode 0x0F0A4000
    mem_w32(list + 4, 0x0F0A4000);
    mem_w32(list + 8, 0xFCFFFFFF);  // G_SETCOMBINE (shade colour)
    mem_w32(list + 12, 0xFFFE793C);
    if (mem_u32(sprite + 20) != 0) {
        mem_w32(list + 16, 0x06010000);  // G_DL, no push: branch to the fixed list
        mem_w32(list + 20, mem_u32(sprite + 20) + 0x80000000u);
    } else {
        mem_w32(list + 16, 0xB8000000);  // G_ENDDL (F3D)
        mem_w32(list + 20, 0);
    }
}

// N64 0x80098E40: writes a translucent black filled rectangle into the display list at *dl and advances it:
// G_SETPRIMCOLOR (0, 0, 0, 128), G_SETOTHERMODE_L render mode 0x00504240, G_SETCOMBINE primitive colour,
// G_FILLRECT from (x0, y0) to (x1, y1) (each coordinate masked to 10 bits, x 4), G_RDPPIPESYNC.
void hud_quad_dl(u32 *dl, s16 x0, s16 y0, s16 x1, s16 y1) {
    u32 cur = *dl;
    mem_w32(cur + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cur + 4, 128);         // r 0, g 0, b 0, a 128
    cur += 8;
    mem_w32(cur + 4, 0x00504240);  // render mode
    mem_w32(cur + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D)
    cur += 8;
    mem_w32(cur + 0, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cur + 4, 0xFFFDF6FB);
    cur += 8;
    // G_FILLRECT: lower-right in the first word, upper-left in the second (10.2 fixed point)
    u32 word0 = 0xF6000000 | ((u32)(x1 & 0x3FF) << 14) | ((u32)(y1 & 0x3FF) << 2);
    u32 word1 = ((u32)(x0 & 0x3FF) << 14) | ((u32)(y0 & 0x3FF) << 2);
    mem_w32(cur + 4, word1);
    mem_w32(cur + 0, word0);
    cur += 8;
    mem_w32(cur + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    *dl = cur + 8;
}

// N64 0x80098F04: allocates a HUD sprite node like hud_sprite_alloc, but leaves its per-frame list empty.
// - Like hud_sprite_alloc: kind bytes 1 / 2 / 4, 64-byte vertex buffer +12, 64-byte fixed quad list +20,
//   512-byte per-frame list +16.
// - The fixed list differs only in its first TLUT mode, G_TT_IA16 instead of G_TT_RGBA16: G_TT_IA16 (0xC000),
//   G_VTX 4 vertices from +12, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, G_TT_RGBA16, G_ENDDL.
// - Instead of building the per-frame list with hud_rect_dl, it sets the s16 width and height at +8 / +10 to 1
//   and leaves the per-frame list as a lone G_ENDDL.
void hud_sprite_alloc_b(u32 sprite) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    mem_w32(sprite + 12, heap_alloc(64));   // vertices (4 x 16 bytes)
    mem_w32(sprite + 20, heap_alloc(64));   // fixed quad list
    mem_w32(sprite + 16, heap_alloc(512));  // per-frame list
    u32 cmd = mem_u32(sprite + 20);
    mem_w32(cmd + 4, 0xC000);      // G_SETOTHERMODE_H G_MDSFT_TEXTLUT: G_TT_IA16
    mem_w32(cmd + 0, 0xBA000E02);
    u32 vtx_cmd = cmd + 8;
    mem_w32(vtx_cmd, 0x0400103F);  // G_VTX 4 vertices to slot 0
    cmd = vtx_cmd + 8;
    mem_w32(vtx_cmd + 4, virt_to_phys(mem_u32(sprite + 12)));
    mem_w32(cmd + 0, 0xB1000204);  // G_TRI2 (0,1,2) (2,1,3)
    mem_w32(cmd + 4, 0x00040206);
    mem_w32(cmd + 8, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 12, 0);
    mem_w32(cmd + 20, 0x8000);     // G_SETOTHERMODE_H G_TT_RGBA16
    mem_w32(cmd + 16, 0xBA000E02);
    mem_w32(cmd + 24, 0xB8000000);  // G_ENDDL
    mem_w32(cmd + 28, 0);
    u32 frame_list = mem_u32(sprite + 16);
    mem_w16(sprite + 8, 1);   // width
    mem_w16(sprite + 10, 1);  // height
    mem_w32(frame_list + 4, 0);
    mem_w32(frame_list + 0, 0xB8000000);  // G_ENDDL: the per-frame list is empty
}

// N64 0x80099018: binds a texture to a HUD quad node: copies the two words at `texture_pair` (texture and
// palette buffers, as tex_pal_load fills them) to the node's +24 / +28, calls texture_load_bind(quad, 0, 0),
// clears +24 / +28 again, then writes the start of its per-frame list (+16): G_SETOTHERMODE_L render mode
// 0x00504240 and G_SETCOMBINE 0xFC121824 / 0xFF33FFFF.
void hud_quad_bind_texture(u32 quad, u32 texture_pair) {
    mem_w32(quad + 24, mem_u32(texture_pair + 0));
    mem_w32(quad + 28, mem_u32(texture_pair + 4));
    texture_load_bind(quad, 0, 0);
    u32 cmd = mem_u32(quad + 16);
    mem_w32(quad + 24, 0);
    mem_w32(quad + 28, 0);
    mem_w32(cmd + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D)
    mem_w32(cmd + 4, 0x00504240);  // render mode
    mem_w32(cmd + 8, 0xFC121824);  // G_SETCOMBINE
    mem_w32(cmd + 12, 0xFF33FFFF);
}

// N64 0x80099094: writes a HUD sprite's four vertices (vtx_set_xy) for `sprite` (s16 width / height at +8 / +10,
// its vertices at +12) placed at (x, y) by the anchors and scales, coloured r, g, b, a. The same computation as
// hud_text (0x80092AE4) without its node argument.
// - left / top: (f32)x - scaled width x anchor_x, (f32)y - scaled height x anchor_y, in f32;
// - right / bottom: (f64)x + scaled width x (1.0 - anchor_x), the same for y, in f64;
// - texture coordinates 32 and 32 x (size - 1) - 1;
// - vertices: (left, top), (left, bottom), (right, top), (right, bottom).
void hud_sprite_place(u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r, u8 g, u8 b,
                 u8 a) {
    s16 width = mem_s16(sprite + 8);
    f32 scaled_width = (f32)width * scale_x;
    s16 height = mem_s16(sprite + 10);
    s16 left = (s16)(s32)((f32)x - scaled_width * anchor_x);                       // sp+74
    s16 right = (s16)(s32)((f64)x + (f64)scaled_width * (1.0 - (f64)anchor_x));    // sp+72
    s16 s_far = (s16)((width - 1) << 5);                                             // sp+66
    s16 t_far = (s16)((height - 1) << 5);                                            // sp+64
    f32 scaled_height = (f32)height * scale_y;
    s16 top = (s16)(s32)((f32)y - scaled_height * anchor_y);                        // sp+70
    s16 bottom = (s16)(s32)((f64)y + (f64)scaled_height * (1.0 - (f64)anchor_y));  // sp+68
    u32 verts = mem_u32(sprite + 12);
    vtx_set_xy(verts, left, top, 32, 32, r, g, b, a);
    verts += 16;
    s32 t_last = (s16)(t_far - 1);  // sp+60
    vtx_set_xy(verts, left, bottom, 32, t_last, r, g, b, a);
    verts += 16;
    s32 s_last = (s16)(s_far - 1);  // sp+56
    vtx_set_xy(verts, right, top, s_last, 32, r, g, b, a);
    verts += 16;
    vtx_set_xy(verts, right, bottom, s_last, t_last, r, g, b, a);
}
}  // namespace wt
