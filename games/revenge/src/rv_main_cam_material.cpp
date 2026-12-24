// rv_main_cam_material.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_cam_material.cpp;
// checked against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x800056F4: out[0..2] = (x, y, z), three raw word stores (the floats arrive in a1-a3).
// No Mercy: vec3_set (0x8000E6C0). No difference found.
void vec3_set(u32 out, f32 x, f32 y, f32 z) {
    mem_wf32(out, x);
    mem_wf32(out + 4, y);
    mem_wf32(out + 8, z);
}

// N64 0x80005CE0: a CI 4-bit material's display list, written at its cursor (+16), drawn with a fixed primitive
// colour (0, 0, 0, 0xD0). Sets +8 / +10 to the texture's width / height (1 << the header's mask bytes).
// No Mercy: material_dl_build_prim (0x8000EE30). Takes no alpha argument (the prim colour is the constant
// 0x000000D0, not (8, 8, 8, alpha)); the record is laid out differently (cull flag +12, cursor +16, branch +20,
// texture header +24, palette +28); combiner FCFFB3FF : FF64FE7F (No Mercy FF65FEFF); no G_SETOTHERMODE_H
// cycle-type or TLUT commands; the texture load and tile size are written inline.
// - G_CULLDL when +12 is set and the s8 +2 is below 9.
// - Render mode 0x00504240, prim colour, combiner.
// - The palette load: G_SETTIMG RGBA16 (+28, physical), tile sync, G_SETTILE tile 7 tmem 0x100, load sync,
//   G_LOADTLUT 16 colours, pipe sync.
// - The pixels: G_SETTIMG CI16 (+24 + 8), G_SETTILE tile 7 with the wrap bits, load sync, G_LOADBLOCK, pipe sync,
//   G_SETTILE CI4 tile 0 with the line width, G_SETTILESIZE.
// - G_DL branch to +20 when set, else G_ENDDL.
void material_dl_build_prim(u32 mat) {
    u32 hdr = mem_u32(mat + 24);  // the texture header
    u32 t = mem_u32(mat + 16);    // the display-list cursor
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << (masks & 31)));  // sllv: shift amount is the low 5 bits
    mem_w16(mat + 10, (u16)(1u << (maskt & 31)));
    if (mem_u32(mat + 12) != 0 && mem_s8(mat + 2) < 9) {
        // G_CULLDL: vertices +3 .. +3 + +2 (x2)
        mem_w32(t, ((u32)((s32)mem_s8(mat + 3) << 1) & 0xFFFF) | 0x03000000);
        mem_w32(t + 4, (u32)(((s32)mem_s8(mat + 3) + (s32)mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    mem_w32(t, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(t + 4, 0x00504240);
    t += 8;
    mem_w32(t, 0xFA000000);  // G_SETPRIMCOLOR (0, 0, 0, 0xD0)
    mem_w32(t + 4, 208);
    t += 8;
    mem_w32(t, 0xFCFFB3FF);  // G_SETCOMBINE
    mem_w32(t + 4, 0xFF64FE7F);
    t += 8;
    mem_w32(t, 0xFD100000);  // G_SETTIMG RGBA 16b: the palette (+28), physical
    mem_w32(t + 4, mem_u32(mat + 28) - 0x80000000u);
    t += 8;
    mem_w32(t, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t, 0xF5000100);  // G_SETTILE tile 7, tmem 0x100
    mem_w32(t + 4, 0x07000000);
    t += 8;
    mem_w32(t, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t, 0xF0000000);  // G_LOADTLUT tile 7, 16 colours
    mem_w32(t + 4, 0x0703C000);
    t += 8;
    mem_w32(t, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t, 0xFD500000);  // G_SETTIMG CI 16b: the pixels after the 8-byte header
    mem_w32(t + 4, mem_u32(mat + 24) + 0x80000008u);
    t += 8;
    mem_w32(t, 0xF5500000);  // G_SETTILE CI 16b tile 7 (load tile)
    mem_w32(t + 4, (cmt & 3) << 18 | ((maskt & 0xF) << 14 | 0x07000000) | (cms & 3) << 8 | (masks & 0xF) << 4);
    t += 8;
    mem_w32(t, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 4, 0);
    t += 8;
    // G_LOADBLOCK: last texel (w * h + 3) / 4 - 1, capped at 2047; dxt (w / 16 + 2047) / (w / 16), 2048 when w / 16 <=
    // 0
    mem_w32(t, 0xF3000000);
    s32 width = mem_s16(mat + 8);
    s32 words = width / 16;
    s32 dxt_num = 2048;
    if (words > 0)
        dxt_num = words + 2047;
    width = mem_s16(mat + 8);
    s32 lrs = ((width * (s32)mem_s16(mat + 10) + 3) >> 2) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    u32 hi = ((u32)lrs & 0xFFF) << 12 | 0x07000000;
    words = width / 16;
    u32 dxt;
    if (words <= 0)
        dxt = (u32)dxt_num & 0xFFF;
    else
        dxt = (u32)RV_DIV(dxt_num, words) & 0xFFF;
    mem_w32(t + 4, hi | dxt);
    t += 8;
    mem_w32(t, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 4, 0);
    t += 8;
    // G_SETTILE CI 4b tile 0: line ((w >> 1) + 7) >> 3 words, the wrap bits
    u32 line = ((u32)((((s32)(s16)mem_u16(mat + 8) >> 1) + 7) >> 3) & 0x1FF) << 9;
    mem_w32(t + 4, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
    mem_w32(t, line | 0xF5400000);
    t += 8;
    mem_w32(t, 0xF2000000);  // G_SETTILESIZE (0, 0) - ((w - 1) << 2, (h - 1) << 2)
    mem_w32(t + 4, ((u32)((s32)mem_s16(mat + 8) - 1) << 2 & 0xFFF) << 12 |
                       ((u32)((s32)mem_s16(mat + 10) - 1) << 2 & 0xFFF));
    t += 8;
    if (mem_u32(mat + 20) != 0) {
        mem_w32(t, 0xDE010000);  // G_DL, no push (branch)
        mem_w32(t + 4, mem_u32(mat + 20) - 0x80000000u);
    } else {
        mem_w32(t, 0xDF000000);  // G_ENDDL
        mem_w32(t + 4, 0);
    }
}

// N64 0x800060A4: an untextured material's display list at its cursor (+16): G_CULLDL (as material_dl_build_prim),
// render mode 0x0F0A4000, the one combiner FC45FE8B : FFFFF9FC, then the branch to +20 or G_ENDDL.
// No Mercy: material_dl_build_untextured (0x8000F278). No tinted / untinted choice (No Mercy's A_LIGHT_TINTED
// test and its two-cycle combiner are absent) and no G_SETOTHERMODE_H cycle-type command; record offsets differ
// (cull flag +12, cursor +16, branch +20).
void material_dl_build_untextured(u32 mat) {
    u32 t = mem_u32(mat + 16);
    if (mem_u32(mat + 12) != 0 && mem_s8(mat + 2) < 9) {
        // G_CULLDL: vertices +3 .. +3 + +2 (x2)
        mem_w32(t, ((u32)((s32)mem_s8(mat + 3) << 1) & 0xFFFF) | 0x03000000);
        mem_w32(t + 4, (u32)(((s32)mem_s8(mat + 3) + (s32)mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    mem_w32(t, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(t + 4, 0x0F0A4000);
    t += 8;
    mem_w32(t, 0xFC45FE8B);  // G_SETCOMBINE
    mem_w32(t + 4, 0xFFFFF9FC);
    t += 8;
    if (mem_u32(mat + 20) != 0) {
        mem_w32(t, 0xDE010000);  // G_DL, no push (branch)
        mem_w32(t + 4, mem_u32(mat + 20) - 0x80000000u);
    } else {
        mem_w32(t, 0xDF000000);  // G_ENDDL
        mem_w32(t + 4, 0);
    }
}

// N64 0x80005704: writes a textured part's display list at its cursor (+16) and returns the address of the last
// command. The texture header (+24) gives cms / cmt / log2 width / log2 height in bytes 4-7 and its format in byte
// 2 (1 = CI 8-bit, else CI 4-bit); width / height (1 << log2) are stored at +8 / +10.
// - mode 0: render mode 0x0F0A7008 and the combiner FC15FE2B : FFFFF3F9.
// - mode nonzero: only when +12 (the vertices) is set and the s8 +2 is below 9, a G_CULLDL (0x03) over vertices
//   (s8 +3) .. (s8 +3) + (s8 +2), as byte offsets * 2.
// - TLUT RGBA16 is not set here. The palette (+28) is loaded (16 or 256 colours), the pixels after the header are
//   loaded as a 16-bit block (lrs and dxt as gDPLoadTextureBlock_4b / _8b), the CI render tile is set, the tile
//   size, then a G_DL branch (0xDE01) to +20 or G_ENDDL when +20 is 0.
// No Mercy: material_dl_build (0x8000E784). Mode 0 writes no G_TEXTURE, no cycle-type command and no tint / +6
// combiner choice (one combiner, FC15FE2B : FFFFF3F9). No G_SETOTHERMODE_H TLUT command. The G_CULLDL test is on
// +12 and uses +2 / +3. Part offsets differ: cursor +16, header +24, palette +28, branch target +20.
u32 material_dl_build(u32 part, s16 mode) {
    u32 hdr = mem_u32(part + 24);  // texture header
    u32 t = mem_u32(part + 16);    // display-list cursor
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(part + 8, (u16)(1u << (masks & 31)));   // width
    mem_w16(part + 10, (u16)(1u << (maskt & 31)));  // height
    if (mode == 0) {
        mem_w32(t, 0xE200001C);  // G_SETOTHERMODE_L: render mode
        mem_w32(t + 4, 0x0F0A7008);
        mem_w32(t + 8, 0xFC15FE2B);  // G_SETCOMBINE
        mem_w32(t + 12, 0xFFFFF3F9);
        t += 16;
    } else if (mem_u32(part + 12) != 0 && mem_s8(part + 2) < 9) {
        // G_CULLDL: first vertex (s8 +3) * 2, last ((s8 +3) + (s8 +2)) * 2, each masked to 16 bits, as the asm writes
        mem_w32(t, 0x03000000 | (((u32)(s32)mem_s8(part + 3) << 1) & 0xFFFF));
        mem_w32(t + 4, ((u32)((s32)mem_s8(part + 3) + (s32)mem_s8(part + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    u32 fmt = mem_u8(mem_u32(part + 24) + 2);
    // the tile's clamp / mask bits (G_SETTILE word 1)
    u32 wrap = ((cmt & 3) << 18) | ((maskt & 0xF) << 14) | ((cms & 3) << 8) | ((masks & 0xF) << 4);
    mem_w32(t, 0xFD100000);  // G_SETTIMG RGBA 16b: the palette
    mem_w32(t + 4, mem_u32(part + 28) - 0x80000000u);
    mem_w32(t + 8, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(t + 12, 0);
    mem_w32(t + 16, 0xF5000100);  // G_SETTILE tile 7, tmem 0x100
    mem_w32(t + 20, 0x07000000);
    mem_w32(t + 24, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 28, 0);
    mem_w32(t + 32, 0xF0000000);  // G_LOADTLUT tile 7: 16 colours (4-bit) or 256 (8-bit)
    mem_w32(t + 36, fmt == 1 ? 0x073FC000u : 0x0703C000u);
    mem_w32(t + 40, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 44, 0);
    mem_w32(t + 48, 0xFD500000);  // G_SETTIMG CI 16b: the pixels after the 8-byte header
    mem_w32(t + 52, mem_u32(part + 24) + 0x80000008u);
    mem_w32(t + 56, 0xF5500000);  // G_SETTILE CI 16b, tile 7
    mem_w32(t + 60, wrap | 0x07000000);
    mem_w32(t + 64, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 68, 0);
    s32 w = mem_s16(part + 8);
    s32 dxt_num;
    s32 lrs;
    s32 per;
    if (fmt == 1) {
        // 8-bit: G_LOADBLOCK lrs = min((w * h + 1) / 2 - 1, 2047), dxt = CALC_DXT(w, 8b)
        s32 words = w / 8;
        dxt_num = words > 0 ? words + 2047 : 2048;
        w = mem_s16(part + 8);
        lrs = ((w * mem_s16(part + 10) + 1) >> 1) - 1;
        if (!(lrs < 2048))
            lrs = 2047;
        per = w / 8;
    } else {
        // 4-bit: G_LOADBLOCK lrs = min((w * h + 3) / 4 - 1, 2047), dxt = CALC_DXT(w, 4b)
        s32 words = w / 16;
        dxt_num = words > 0 ? words + 2047 : 2048;
        w = mem_s16(part + 8);
        lrs = ((w * mem_s16(part + 10) + 3) >> 2) - 1;
        if (!(lrs < 2048))
            lrs = 2047;
        per = w / 16;
    }
    u32 hi = ((u32)(lrs & 0xFFF) << 12) | 0x07000000;
    u32 dxt = per > 0 ? ((u32)RV_DIV(dxt_num, per) & 0xFFF) : ((u32)dxt_num & 0xFFF);
    mem_w32(t + 72, 0xF3000000);  // G_LOADBLOCK tile 7
    mem_w32(t + 76, hi | dxt);
    mem_w32(t + 80, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 84, 0);
    // G_SETTILE tile 0 (CI 4b: line ((s16)w / 2 + 7) >> 3; CI 8b: line ((s16)w + 7) >> 3)
    if (fmt == 1) {
        u32 line = (u32)((mem_s16(part + 8) + 7) >> 3) & 0x1FF;
        mem_w32(t + 92, wrap);
        mem_w32(t + 88, (line << 9) | 0xF5480000);
    } else {
        u32 line = (u32)(((mem_s16(part + 8) >> 1) + 7) >> 3) & 0x1FF;
        mem_w32(t + 92, wrap);
        mem_w32(t + 88, (line << 9) | 0xF5400000);
    }
    t += 96;
    // G_SETTILESIZE tile 0: (0, 0) - ((w - 1) * 4, (h - 1) * 4)
    mem_w32(t, 0xF2000000);
    u32 lrs_x = (u32)((mem_s16(part + 8) - 1) << 2) & 0xFFF;
    u32 lrt = (u32)((mem_s16(part + 10) - 1) << 2) & 0xFFF;
    mem_w32(t + 4, (lrs_x << 12) | lrt);
    t += 8;
    if (mem_u32(part + 20) != 0) {
        mem_w32(t, 0xDE010000);  // G_DL, no push: branch to the part's geometry
        mem_w32(t + 4, mem_u32(part + 20) - 0x80000000u);
    } else {
        mem_w32(t, 0xDF000000);  // G_ENDDL
        mem_w32(t + 4, 0);
    }
    return t;
}

// N64 0x800056CC: the eye last given to the view builders (0x80048580).
// No Mercy: camera_eye_get (0x8000E670). No difference found.
void camera_eye_get(f32 *x, f32 *y, f32 *z) {
    *x = mem_f32(0x80048580);  // camera eye (No Mercy A_CAM_EYE)
    *y = mem_f32(0x80048584);
    *z = mem_f32(0x80048588);
}

// N64 0x80002BA0: clears the graphics thread's frame record (0x800467FC) and wait flag (0x80046800), then sets
// halfword +10 of both camera records to 1.
// No Mercy: gfx_frame_clear (0x80003044). Revenge also clears 0x80046800 and writes 1 to cam_a +10 and cam_b +10
// (No Mercy reads no arguments).
void gfx_frame_clear(u32 cam_a, u32 cam_b) {
    mem_w32(0x800467FC, 0);  // u32: frame record to draw (No Mercy A_GFX_FRAME)
    mem_w32(0x80046800, 0);  // u32: wait-for-retrace flag (set to 1 by gfx_sync_reset)
    mem_w16(cam_a + 10, 1);  // ? camera record halfword +10, meaning not traced
    mem_w16(cam_b + 10, 1);
}

// N64 0x80005428: sets camera `cam`'s view with a roll of `angle` about the line of sight: the yaw of the view is
// atan2f_n64(eye_x - target_x, target_z - eye_z); up = (sin(angle) cos(yaw), cos(angle), sin(angle) sin(yaw)).
// Remembers the eye at 0x80048580, builds the projection (33 degrees, 4:3, near 100, far 4000, scale 1) into
// 0x80048500 and the view into 0x80048540, and hands both and the perspNorm to the camera.
// No Mercy: camera_view_build (0x8000E1D8). match_draw calls its no-horizon form, 0x8000E4BC. No horizon row and
// no view count here; the near / far planes are 100 / 4000 (No Mercy 16 / 8192); the target is not remembered.
// - The host matrices are copied into RDRAM after each gu* stub (the asm builds them in place at 0x80048500 /
//   0x80048540).
void camera_view_build(u32 cam, f32 angle, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    f32 yaw = atan2f_n64(eye_x - target_x, target_z - eye_z);  // f20
    f32 sin_roll = sinf_n64(angle);                               // f30
    f32 up_x = sin_roll * cosf_n64(yaw);                          // s2
    f32 up_z = sin_roll * sinf_n64(yaw);                          // f20
    f32 up_y = cosf_n64(angle);                                   // f30
    mem_wf32(0x80048580, eye_x);  // camera eye (No Mercy A_CAM_EYE)
    mem_wf32(0x80048584, eye_y);
    mem_wf32(0x80048588, eye_z);
    f32 proj[16];
    u16 persp_norm = 0;  // sp+40
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 100.0f, 4000.0f, 1.0f);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048500 + 4 * k, proj[k]);  // projection matrix (No Mercy A_CAM_PROJ)
    f32 view[16];
    mtx_look_at(view, eye_x, eye_y, eye_z, target_x, target_y, target_z, up_x, up_y, up_z);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048540 + 4 * k, view[k]);  // view matrix (No Mercy A_CAM_VIEW)
    camera_viewproj_set(cam, 0x80048500, 0x80048540);
    camera_persp_norm_set(cam, persp_norm);
}
}  // namespace revenge
