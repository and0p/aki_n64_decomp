// Main segment 0x8000E1D8-0x8000F3B0: the camera's view / projection matrices (and the per-frame draw counter),
// eye / target getters, light colour setters, and the display-list builders for a model material (texture load,
// render mode, combiner). Static decomp, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_main_cam_material.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_scene.h"

namespace nm {

namespace {

enum : u32 {
    A_CAM_PROJ = 0x80069850,     // f32[16]: perspective matrix (guPerspectiveF)
    A_CAM_VIEW = 0x80069890,     // f32[16]: look-at matrix (guLookAtF)
    A_CAM_EYE = 0x800698D0,      // f32[3]: last eye passed to the view builders
    A_VIEW_TARGET = 0x800698DC,   // f32[3]: last target
    A_LIGHT_TINTED = 0x80047EB2, // u16: 1 once light0_color_set ran, 0 after lights_init; picks the combiners below
    A_VIEW_COUNT = 0x80047EBC,   // u16: +1 per camera_view_build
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

// G_SETTILE w1 bits shared by the builders: cmt (header byte 5) << 18, maskt (byte 7) << 14, cms (byte 4) << 8,
// masks (byte 6) << 4; shifts and palette 0. The tile index is or-ed in by the caller.
inline u32 tile_wrap_bits(u32 cms, u32 cmt, u32 masks, u32 maskt) {
    return ((cmt & 3) << 18) | ((maskt & 0xF) << 14) | ((cms & 3) << 8) | ((masks & 0xF) << 4);
}

// The common tail of the 4-bit CI texture load (gDPLoadTextureBlock_4b expanded by hand, plus the TLUT load).
// Writes from `t` and returns the cursor of the G_SETTILESIZE command (not past it). `wrap` is
// tile_wrap_bits(...). The 0x700 halves of G_SETTILE / G_LOADBLOCK are tile 7 (G_TX_LOADTILE).
u32 ci4_load(u32 mat, u32 t, u32 wrap) {
    gfx(t, 0xFD100000, mem_u32(mat + 36) - 0x80000000u);  // G_SETTIMG RGBA 16b, the palette (+36), physical
    t += 8;
    gfx(t, 0xE8000000, 0);                                // G_RDPTILESYNC
    t += 8;
    gfx(t, 0xF5000100, 0x07000000);                       // G_SETTILE tile 7, tmem 0x100 (TLUT area)
    t += 8;
    gfx(t, 0xE6000000, 0);                                // G_RDPLOADSYNC
    t += 8;
    gfx(t, 0xF0000000, 0x0703C000);                       // G_LOADTLUT tile 7, 16 colours
    t += 8;
    gfx(t, 0xE7000000, 0);                                // G_RDPPIPESYNC
    t += 8;
    gfx(t, 0xFD500000, mem_u32(mat + 32) + 0x80000008u);  // G_SETTIMG CI 16b: pixels after the 8-byte header
    t += 8;
    gfx(t, 0xF5500000, wrap | 0x07000000);                // G_SETTILE CI 16b tile 7 (load tile)
    t += 8;
    gfx(t, 0xE6000000, 0);                                // G_RDPLOADSYNC
    t += 8;
    // G_LOADBLOCK tile 7: lrs = min((w * h + 3) / 4 - 1, 2047) (texels in 16-bit words), dxt = CALC_DXT_4b(w).
    s32 w = mem_s16(mat + 8);
    s32 words = w / 16;
    s32 dxt_num = words > 0 ? words + 2047 : 2048;
    w = mem_s16(mat + 8);
    s32 lrs = ((w * mem_s16(mat + 10) + 3) >> 2) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    u32 hi = ((u32)(lrs & 0xFFF) << 12) | 0x07000000;
    s32 per = w / 16;
    u32 dxt = per > 0 ? (u32)((dxt_num / per) & 0xFFF) : (u32)(dxt_num & 0xFFF);
    gfx(t, 0xF3000000, hi | dxt);
    t += 8;
    gfx(t, 0xE7000000, 0);                                // G_RDPPIPESYNC
    t += 8;
    // G_SETTILE CI 4b tile 0 (render tile): line = (((s16)w >> 1) + 7) >> 3 64-bit words.
    s32 half = (s32)(s16)mem_u16(mat + 8) >> 1;
    u32 line = (u32)(((half + 7) >> 3) & 0x1FF) << 9;
    gfx(t, line | 0xF5400000, wrap);
    t += 8;
    return t;
}

// G_SETTILESIZE tile 0, (0, 0)-((w - 1) << 2, (h - 1) << 2), then a branch to the material's next display list
// (+28, gSPBranchList) or G_ENDDL when it has none. `t` is the cursor of the G_SETTILESIZE; returns the cursor of
// the last command written.
u32 tile_size_and_end(u32 mat, u32 t) {
    s32 w = mem_s16(mat + 8);
    s32 h = mem_s16(mat + 10);
    u32 lr = ((u32)(((w - 1) << 2) & 0xFFF) << 12) | (u32)(((h - 1) << 2) & 0xFFF);
    gfx(t, 0xF2000000, lr);
    t += 8;
    if (mem_u32(mat + 28) != 0)
        gfx(t, 0xDE010000, mem_u32(mat + 28) - 0x80000000u);  // G_DL, no push (branch)
    else
        gfx(t, 0xDF000000, 0);                                  // G_ENDDL
    return t;
}

// G_CULLDL (F3DEX2 0x03) over the material's vertices: start (+3, s8) * 2 to (start + count (+2, s8)) * 2. Only
// when it has a vertex buffer (+20) and fewer than 9 vertices. Returns the new cursor.
u32 cull_dl(u32 mat, u32 t) {
    if (mem_u32(mat + 20) != 0 && mem_s8(mat + 2) < 9) {
        mem_w32(t, ((u32)(mem_s8(mat + 3) << 1) & 0xFFFF) | 0x03000000);
        mem_w32(t + 4, (u32)((mem_s8(mat + 3) + mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    return t;
}

}  // namespace

// N64 0x8000E1D8: builds camera `cam`'s matrices for this frame. Remembers eye / target at 0x800698D0 /
// 0x800698DC; the projection is guPerspectiveF(33 degrees, 4:3 (0x3FAAAAAB), near 16, far 8192, scale 1) into
// 0x80069850; the view is guLookAtF(eye, target, up) into 0x80069890 with up tilted by `roll` about the view yaw
// (yaw = atan2f(ex - ax, az - ez)): up = (sin roll cos yaw, cos roll, sin roll sin yaw). camera_viewproj_set (0x80001580) forms the
// view-projection product, camera_persp_norm_set (0x800015A4) stores perspNorm in the camera record (+4). With `horizon` set it also
// projects a ground point 1280 units out along the yaw ((1280 sin yaw, 0, -1280 cos yaw), double maths) through
// view * proj, forces its third coordinate to at most -1, takes y * 120 / that as a 0-240 screen row, and passes
// (horizon & 0xFF, row) to camera_horizon_nop (0x800015AC), which is empty in this build. Counts the call at 0x80047EBC.
void camera_view_build(u32 cam, f32 roll, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, u16 horizon) {
    f32 yaw = atan2f_n64(ex - ax, az - ez);
    u32 flag = horizon;
    f32 px = 0.0f, pz = 0.0f;
    if (flag != 0) {
        f32 neg = -yaw;
        px = (f32)((f64)sinf_n64(neg) * -1280.0);  // 0x80055B68 (double)
        pz = (f32)((f64)cosf_n64(neg) * -1280.0);
    }
    f32 sr = sinf_n64(roll);
    f32 up_x = sr * cosf_n64(yaw);
    f32 up_z = sr * sinf_n64(yaw);
    f32 up_y = cosf_n64(roll);
    mem_wf32(A_CAM_EYE + 8, ez);
    mem_wf32(A_VIEW_TARGET, ax);
    mem_wf32(A_CAM_EYE, ex);
    mem_wf32(A_CAM_EYE + 4, ey);
    mem_wf32(A_VIEW_TARGET + 4, ay);
    mem_wf32(A_VIEW_TARGET + 8, az);
    f32 proj[16];
    u16 persp_norm = 0;
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 16.0f, 8192.0f, 1.0f);
    mtx_store(A_CAM_PROJ, proj);
    f32 view[16];
    mtx_look_at(view, ex, ey, ez, ax, ay, az, up_x, up_y, up_z);
    mtx_store(A_CAM_VIEW, view);
    camera_viewproj_set(cam, A_CAM_PROJ, A_CAM_VIEW);
    camera_persp_norm_set(cam, persp_norm);
    if (flag != 0) {
        f32 vp[16];
        mtx_mul(view, proj, vp);
        f32 ox, oy, oz;
        mtx_mul_point(vp, px, 0.0f, pz, &ox, &oy, &oz);
        if (-1.0 <= (f64)oz)  // 0x80055B70 (double); false for NaN
            oz = -1.0f;
        s32 row = (s32)((f64)oy * 120.0 / (f64)oz);  // 0x80055B78; trunc.w.d
        if (row < 0)
            row = 0;
        else if (!(row < 241))
            row = 240;
        camera_horizon_nop(cam, (u8)horizon, (u8)row);
    }
    mem_w16(A_VIEW_COUNT, (u16)(mem_u16(A_VIEW_COUNT) + 1));
}

// N64 0x8000E4BC: camera_view_build without the horizon row (match_draw's per-frame camera).
void camera_view_build_no_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz) {
    camera_view_build(cam, angle, ex, ey, ez, tx, ty, tz, 0);
}

// N64 0x8000E4F8: camera_view_build passing the caller's horizon flag through.
void draw_call_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz, u16 horizon) {
    camera_view_build(cam, angle, ex, ey, ez, tx, ty, tz, horizon);
}

// N64 0x8000E538: camera_view_build with the caller's own projection (guPerspectiveF(fovy, aspect, near, far,
// scale)) and an upright camera (up = (0, 1, 0)); no horizon and no view count. Same globals.
void camera_view_build_persp(u32 cam, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale, f32 ex, f32 ey, f32 ez,
                             f32 ax, f32 ay, f32 az) {
    mem_wf32(A_CAM_EYE, ex);
    mem_wf32(A_CAM_EYE + 4, ey);
    mem_wf32(A_CAM_EYE + 8, ez);
    mem_wf32(A_VIEW_TARGET, ax);
    mem_wf32(A_VIEW_TARGET + 4, ay);
    mem_wf32(A_VIEW_TARGET + 8, az);
    f32 proj[16];
    u16 persp_norm = 0;
    mtx_perspective(proj, &persp_norm, fovy, aspect, znear, zfar, scale);
    mtx_store(A_CAM_PROJ, proj);
    f32 view[16];
    mtx_look_at(view, ex, ey, ez, ax, ay, az, 0.0f, 1.0f, 0.0f);
    mtx_store(A_CAM_VIEW, view);
    camera_viewproj_set(cam, A_CAM_PROJ, A_CAM_VIEW);
    camera_persp_norm_set(cam, persp_norm);
}

// N64 0x8000E670: the eye last given to the view builders (0x800698D0).
void camera_eye_get(f32 *x, f32 *y, f32 *z) {
    *x = mem_f32(A_CAM_EYE);
    *y = mem_f32(A_CAM_EYE + 4);
    *z = mem_f32(A_CAM_EYE + 8);
}

// N64 0x8000E698: the target last given to the view builders (0x800698DC).
void camera_target_get(f32 *x, f32 *y, f32 *z) {
    *x = mem_f32(A_VIEW_TARGET);
    *y = mem_f32(A_VIEW_TARGET + 4);
    *z = mem_f32(A_VIEW_TARGET + 8);
}

// N64 0x8000E6C0: out[0..2] = (x, y, z) (raw word stores).
void vec3_set(u32 out, f32 x, f32 y, f32 z) {
    mem_wf32(out, x);
    mem_wf32(out + 4, y);
    mem_wf32(out + 8, z);
}

// N64 0x8000E6D0: light 0's colour = (r, g, b, a); marks the lights tinted (0x80047EB2 = 1), which switches the
// material builders to their two-cycle combiners.
void light0_color_set(u8 r, u8 g, u8 b, u8 a) {
    u8 rgba[4] = {r, g, b, a};
    tint_set_current(0, rgba);
    mem_w16(A_LIGHT_TINTED, 1);
}

// N64 0x8000E70C: lights 0-3 to grey (128, 128, 128, 255); clears the tinted flag (0x80047EB2).
void lights_init() {
    u8 rgba[4] = {128, 128, 128, 255};
    for (u32 i = 0; i < 4; i++)
        tint_set_current((u8)i, rgba);
    mem_w16(A_LIGHT_TINTED, 0);
}

// N64 0x8000E768: node byte +26 = light | 0x80 for lights 0-3; other values leave it unchanged.
void node_light_set(u32 node, u8 light) {
    if (light < 4)
        mem_w8(node + 26, (u8)(light | 0x80));
}

// N64 0x8000E784: writes a material's display list at its cursor (+24) and returns the cursor of the last command.
// The texture header (+32) gives cms / cmt / log2 width / log2 height in bytes 4-7 and its format in byte 2 (1 =
// CI 8-bit, else CI 4-bit); width / height (1 << log2) are stored at +8 / +10. With `state_from_caller` 0 (as
// texture_load_bind 0x8000CA40 passes): G_TEXTURE on, the render mode (0x0F0A7008) and a combiner picked by the
// material's byte +6 and the tinted flag (0x80047EB2): one-cycle FC15FE2B / FC127E24 : FFFFF3F9 untinted, two-cycle
// FC15FEA3 / FC127EA3 : F00FF23F tinted. Nonzero does not mean culled: the caller has set G_TEXTURE, render mode and
// combiner itself (nm_main_texdl's combined part list passes 1), and only a G_CULLDL over the vertices is written (and
// only when +20 != 0 and the s8 count at +2 is < 9). Then TLUT mode RGBA16, the palette load (+36; 16 or 256 colours), the
// texture block load as 16-bit texels, the render tile (CI 4b or 8b), the tile size and the branch to +28.
u32 material_dl_build(u32 mat, s16 state_from_caller) {
    u32 hdr = mem_u32(mat + 32);
    u32 t = mem_u32(mat + 24);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << masks));
    mem_w16(mat + 10, (u16)(1u << maskt));
    if (state_from_caller == 0) {
        gfx(t, 0xD7000002, 0xFFFFFFFF);  // G_TEXTURE: on, scale 0xFFFF / 0xFFFF, tile 0
        t += 8;
        gfx(t, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L: render mode
        t += 8;
        if (mem_u16(A_LIGHT_TINTED) == 0) {
            if (mem_u8(mat + 6) != 0)
                gfx(t, 0xFC15FE2B, 0xFFFFF3F9);  // G_SETCOMBINE
            else
                gfx(t, 0xFC127E24, 0xFFFFF3F9);
            t += 8;
            gfx(t, 0xE3000A01, 0);  // G_SETOTHERMODE_H cycle type: 1-cycle
            t += 8;
        } else {
            if (mem_u8(mat + 6) != 0)
                gfx(t, 0xFC15FEA3, 0xF00FF23F);  // G_SETCOMBINE
            else
                gfx(t, 0xFC127EA3, 0xF00FF23F);
            t += 8;
            gfx(t, 0xE3000A01, 0x00100000);  // G_SETOTHERMODE_H cycle type: 2-cycle
            t += 8;
        }
    } else {
        t = cull_dl(mat, t);
    }
    gfx(t, 0xE3001001, 0x8000);  // G_SETOTHERMODE_H texture LUT: RGBA16
    t += 8;
    u32 wrap = tile_wrap_bits(cms, cmt, masks, maskt);
    if (mem_u8(hdr + 2) != 1) {
        t = ci4_load(mat, t, wrap);
        return tile_size_and_end(mat, t);
    }
    // CI 8-bit: as ci4_load but 256 TLUT colours and gDPLoadTextureBlock (8b) arithmetic.
    gfx(t, 0xFD100000, mem_u32(mat + 36) - 0x80000000u);  // G_SETTIMG RGBA 16b, the palette
    t += 8;
    gfx(t, 0xE8000000, 0);                                // G_RDPTILESYNC
    t += 8;
    gfx(t, 0xF5000100, 0x07000000);                       // G_SETTILE tile 7, tmem 0x100
    t += 8;
    gfx(t, 0xE6000000, 0);                                // G_RDPLOADSYNC
    t += 8;
    gfx(t, 0xF0000000, 0x073FC000);                       // G_LOADTLUT tile 7, 256 colours
    t += 8;
    gfx(t, 0xE7000000, 0);                                // G_RDPPIPESYNC
    t += 8;
    gfx(t, 0xFD500000, mem_u32(mat + 32) + 0x80000008u);  // G_SETTIMG CI 16b: pixels after the header
    t += 8;
    gfx(t, 0xF5500000, wrap | 0x07000000);                // G_SETTILE CI 16b tile 7
    t += 8;
    gfx(t, 0xE6000000, 0);                                // G_RDPLOADSYNC
    t += 8;
    // G_LOADBLOCK tile 7: lrs = min((w * h + 1) / 2 - 1, 2047), dxt = CALC_DXT(w, 8b).
    s32 w = mem_s16(mat + 8);
    s32 words = w / 8;
    s32 dxt_num = words > 0 ? words + 2047 : 2048;
    w = mem_s16(mat + 8);
    s32 lrs = ((w * mem_s16(mat + 10) + 1) >> 1) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    u32 hi = ((u32)(lrs & 0xFFF) << 12) | 0x07000000;
    s32 per = w / 8;
    u32 dxt = per > 0 ? (u32)((dxt_num / per) & 0xFFF) : (u32)(dxt_num & 0xFFF);
    gfx(t, 0xF3000000, hi | dxt);
    t += 8;
    gfx(t, 0xE7000000, 0);  // G_RDPPIPESYNC
    t += 8;
    // G_SETTILE CI 8b tile 0: line = ((s16)w + 7) >> 3.
    u32 line = (u32)(((mem_s16(mat + 8) + 7) >> 3) & 0x1FF) << 9;
    gfx(t, line | 0xF5480000, wrap);
    t += 8;
    return tile_size_and_end(mat, t);
}

// N64 0x8000EE30: a material's display list at its cursor (+24) for a CI 4-bit texture drawn with a primitive
// alpha: the G_CULLDL (as material_dl_build), the render mode 0x00504240, G_SETPRIMCOLOR (8, 8, 8, alpha), the
// combiner FCFFB3FF : FF65FEFF, one-cycle, TLUT RGBA16, the 4-bit texture load (as material_dl_build), the tile
// size and the branch to +28. Sets +8 / +10 like material_dl_build. Returns nothing (v0 is left holding the last
// word computed).
void material_dl_build_prim(u32 mat, u8 alpha) {
    u32 hdr = mem_u32(mat + 32);
    u32 t = mem_u32(mat + 24);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << masks));
    mem_w16(mat + 10, (u16)(1u << maskt));
    t = cull_dl(mat, t);
    gfx(t, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L: render mode
    t += 8;
    gfx(t, 0xFA000000, (u32)alpha | 0x08080800);  // G_SETPRIMCOLOR (8, 8, 8, alpha)
    t += 8;
    gfx(t, 0xFCFFB3FF, 0xFF65FEFF);  // G_SETCOMBINE
    t += 8;
    gfx(t, 0xE3000A01, 0);  // G_SETOTHERMODE_H cycle type: 1-cycle
    t += 8;
    gfx(t, 0xE3001001, 0x8000);  // G_SETOTHERMODE_H texture LUT: RGBA16
    t += 8;
    t = ci4_load(mat, t, tile_wrap_bits(cms, cmt, masks, maskt));
    tile_size_and_end(mat, t);
}

// N64 0x8000F278: an untextured material's display list at its cursor (+24): the G_CULLDL (as
// material_dl_build), the render mode 0x0F0A4000, then a combiner by the tinted flag (0x80047EB2): one-cycle
// FC45FE8B : FFFFF9FC untinted, two-cycle FC45FEA3 : F00FF83F tinted; then the branch to +28 or G_ENDDL.
// Returns nothing.
void material_dl_build_untextured(u32 mat) {
    u32 t = mem_u32(mat + 24);
    t = cull_dl(mat, t);
    gfx(t, 0xE200001C, 0x0F0A4000);  // G_SETOTHERMODE_L: render mode
    t += 8;
    if (mem_u16(A_LIGHT_TINTED) == 0) {
        gfx(t, 0xFC45FE8B, 0xFFFFF9FC);  // G_SETCOMBINE
        t += 8;
        gfx(t, 0xE3000A01, 0);  // 1-cycle
        t += 8;
    } else {
        gfx(t, 0xFC45FEA3, 0xF00FF83F);  // G_SETCOMBINE
        t += 8;
        gfx(t, 0xE3000A01, 0x00100000);  // 2-cycle
        t += 8;
    }
    if (mem_u32(mat + 28) != 0)
        gfx(t, 0xDE010000, mem_u32(mat + 28) - 0x80000000u);  // G_DL branch
    else
        gfx(t, 0xDF000000, 0);  // G_ENDDL
}

}  // namespace nm
