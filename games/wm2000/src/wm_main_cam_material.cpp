// wm_main_cam_material.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_cam_material.cpp; checked against the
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
// matrices, the asm builds them in the image.
static inline void mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// Copies an f32[16] from RDRAM at `addr` into a host matrix (static helper, no N64 address).
static inline void mtx_load(f32 *m, u32 addr) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}

// N64 0x8000D744: builds camera `cam`'s matrices for this frame. Remembers eye / target at 0x8005AAC0 /
// 0x8005AACC; the projection is guPerspectiveF(33 degrees, 4:3 (0x3FAAAAAB), near 16, far 8192, scale 1) into
// 0x8005AA40; the view is guLookAtF(eye, target, up) into 0x8005AA80 with up tilted by `roll` about the view yaw
// (yaw = atan2f(ex - ax, az - ez)): up = (sin roll cos yaw, cos roll, sin roll sin yaw). camera_viewproj_set
// (0x800016A8) forms the view-projection product, camera_persp_norm_set (0x800016CC) stores perspNorm in the camera
// record (+4). With `horizon` set it also projects a ground point 1280 units out along the yaw through view * proj,
// forces its third coordinate to at most -1, takes y * 120 / that as a 0-240 screen row and passes
// (horizon & 0xFF, row) to camera_horizon_set. Counts the call at 0x800413AC.
// No Mercy: camera_view_build (0x8000E1D8). Addresses only, except that the horizon callee (0x800016DC) is not empty
// here: it stores the horizon byte at cam+6 and row / 4 at cam+7.
// - yaw, then (horizon only) the ground point (sinf / cosf of -yaw times -1280.0 in f64)
// - the up vector from sinf(roll) * cosf(yaw), cosf(roll), sinf(roll) * sinf(yaw)
// - eye / target stored, projection and view built into RDRAM, combined, perspNorm stored
// - horizon only: the screen row of the ground point, clamped 0-240, handed to camera_horizon_set
// - the per-frame view counter +1
void camera_view_build(u32 cam, f32 roll, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, u16 horizon) {
    f32 yaw = atan2f_n64(ex - ax, az - ez);  // atan2f
    u32 flag = horizon;
    f32 px = 0.0f, pz = 0.0f;  // the asm leaves s6 / s5 unset without the horizon; only read with it
    if (flag != 0) {
        f32 neg = -yaw;
        px = (f32)((f64)sinf_n64(neg) * -1280.0);  // 0x8004AC50 (f64 -1280.0)
        pz = (f32)((f64)cosf_n64(neg) * -1280.0);
    }
    f32 sr = sinf_n64(roll);
    f32 up_x = sr * cosf_n64(yaw);
    f32 up_z = sr * sinf_n64(yaw);
    f32 up_y = cosf_n64(roll);
    mem_wf32(0x8005AAC8, ez);  // last eye z (No Mercy's A_CAM_EYE + 8)
    mem_wf32(0x8005AACC, ax);  // last target x (No Mercy's A_VIEW_TARGET)
    mem_wf32(0x8005AAC0, ex);  // last eye x (No Mercy's A_CAM_EYE)
    mem_wf32(0x8005AAC4, ey);  // last eye y (stored as the raw word)
    mem_wf32(0x8005AAD0, ay);  // last target y
    mem_wf32(0x8005AAD4, az);  // last target z
    // The projection matrix is built straight into RDRAM at 0x8005AA40 (No Mercy's A_CAM_PROJ): built in a host
    // temporary through the stub, then copied into the image.
    f32 proj[16];
    u16 persp_norm = 0;
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 16.0f, 8192.0f, 1.0f);
    mtx_store(0x8005AA40, proj);
    // The view matrix, likewise, at 0x8005AA80 (No Mercy's A_CAM_VIEW).
    f32 view[16];
    mtx_look_at(view, ex, ey, ez, ax, ay, az, up_x, up_y, up_z);
    mtx_store(0x8005AA80, view);
    camera_viewproj_set(cam, 0x8005AA40, 0x8005AA80);
    camera_persp_norm_set(cam, persp_norm);
    if (flag != 0) {
        // mtx_mul(view (0x8005AA80), proj (0x8005AA40), local): the RDRAM matrices read back into host copies.
        f32 view_m[16], proj_m[16], vp[16];
        mtx_load(view_m, 0x8005AA80);
        mtx_load(proj_m, 0x8005AA40);
        mtx_mul(view_m, proj_m, vp);
        f32 ox, oy, oz;
        mtx_mul_point(vp, px, 0.0f, pz, &ox, &oy, &oz);  // the matrix is a stack local: host overload
        if (-1.0 <= (f64)oz)  // 0x8004AC58 (f64 -1.0); false for NaN
            oz = -1.0f;
        // ? trunc.w.d: out of s32 range (or NaN) the R4300 gives 0x7FFFFFFF; the host cast is undefined there.
        s32 row = (s32)((f64)oy * 120.0 / (f64)oz);  // 0x8004AC60 (f64 120.0)
        if (row < 0)
            row = 0;
        else if (!(row < 241))
            row = 240;
        camera_horizon_set(cam, (u8)horizon, (u8)row);
    }
    mem_w16(0x800413AC, (u16)(mem_u16(0x800413AC) + 1));  // per-frame view counter (No Mercy's A_VIEW_COUNT)
}

// N64 0x8000DA28: camera_view_build without the horizon row (match_draw's per-frame camera).
// No Mercy: camera_view_build_no_horizon (0x8000E4BC). No difference found.
void camera_view_build_no_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz) {
    camera_view_build(cam, angle, ex, ey, ez, tx, ty, tz, 0);
}

// N64 0x8000DC2C: out[0..2] = (x, y, z) (raw word stores).
// No Mercy: vec3_set (0x8000E6C0). No difference found.
void vec3_set(u32 out, f32 x, f32 y, f32 z) {
    mem_wf32(out, x);
    mem_wf32(out + 4, y);
    mem_wf32(out + 8, z);
}

// N64 0x8000DC3C: light 0's colour = (r, g, b, a) through tint_set_current; marks the lights tinted (0x800413A2 = 1),
// which switches the material builders to their two-cycle combiners.
// No Mercy: light0_color_set (0x8000E6D0). Addresses only.
void light0_color_set(u8 r, u8 g, u8 b, u8 a) {
    u8 rgba[4] = {r, g, b, a};
    tint_set_current(0, rgba);  // No Mercy's tint_set_current
    mem_w16(0x800413A2, 1);  // lights tinted flag (No Mercy's A_LIGHT_TINTED)
}

// N64 0x8000DC78: lights 0-3 to grey (128, 128, 128, 255); clears the tinted flag (0x800413A2).
// No Mercy: lights_init (0x8000E70C). Addresses only.
void lights_init() {
    u8 rgba[4] = {128, 128, 128, 255};
    for (u32 i = 0; i < 4; i++)
        tint_set_current((u8)i, rgba);  // No Mercy's tint_set_current
    mem_w16(0x800413A2, 0);  // lights tinted flag (No Mercy's A_LIGHT_TINTED)
}

// G_SETTILE w1 bits shared by the builders (static helper, no N64 address; inlined in each builder): cmt (header
// byte 5) << 18, maskt (byte 7) << 14, cms (byte 4) << 8, masks (byte 6) << 4; shifts and palette 0.
static inline u32 tile_wrap_bits(u32 cms, u32 cmt, u32 masks, u32 maskt) {
    return ((cmt & 3) << 18) | ((maskt & 0xF) << 14) | ((cms & 3) << 8) | ((masks & 0xF) << 4);
}

// G_CULLDL (F3DEX2 0x03) over the material's vertices (static helper, no N64 address; inlined in each builder):
// start (+3, s8) * 2 to (start + count (+2, s8)) * 2. Only when it has a vertex buffer (+20) and fewer than 9
// vertices. Returns the new cursor.
static u32 cull_dl(u32 mat, u32 t) {
    if (mem_u32(mat + 20) != 0 && mem_s8(mat + 2) < 9) {
        mem_w32(t, ((u32)(mem_s8(mat + 3) << 1) & 0xFFFF) | 0x03000000);
        mem_w32(t + 4, (u32)((mem_s8(mat + 3) + mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    return t;
}

// The 4-bit CI texture load with its 16-colour TLUT (static helper, no N64 address; inlined in material_dl_build
// and material_dl_build_prim): writes from `t` and returns the cursor of the G_SETTILESIZE command that follows
// (not written here). `wrap` is tile_wrap_bits(...). The 0x07000000 halves are tile 7 (G_TX_LOADTILE).
static u32 ci4_load(u32 mat, u32 t, u32 wrap) {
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
    // G_LOADBLOCK tile 7: lrs = min((w * h + 3) / 4 - 1, 2047), dxt = CALC_DXT_4b(w).
    s32 w = mem_s16(mat + 8);
    s32 words = w / 16;
    s32 dxt_num = words > 0 ? words + 2047 : 2048;
    w = mem_s16(mat + 8);
    s32 lrs = ((w * mem_s16(mat + 10) + 3) >> 2) - 1;
    if (!(lrs < 2048))
        lrs = 2047;
    u32 hi = ((u32)(lrs & 0xFFF) << 12) | 0x07000000;
    s32 per = w / 16;
    u32 dxt = per > 0 ? (u32)(WM_DIV(dxt_num, per) & 0xFFF) : (u32)(dxt_num & 0xFFF);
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
// (+28, gSPBranchList) or G_ENDDL when it has none (static helper, no N64 address; inlined in the builders). `t` is
// the cursor of the G_SETTILESIZE; returns the cursor of the last command written.
static u32 tile_size_and_end(u32 mat, u32 t) {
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

// N64 0x8000DCF0: writes a material's display list at its cursor (+24) and returns the cursor of the last command.
// The texture header (+32) gives cms / cmt / log2 width / log2 height in bytes 4-7 and its format in byte 2 (1 =
// CI 8-bit, else CI 4-bit); width / height (1 << log2) are stored at +8 / +10. With `state_from_caller` 0: the
// render mode (0x0F0A7008) and a combiner picked by the tinted flag (0x800413A2): one-cycle FC15FE2B : FFFFF3F9
// untinted, two-cycle FC15FEA3 : F00FF23F tinted. Nonzero: only the G_CULLDL over the vertices (when +20 != 0 and
// the s8 count at +2 is < 9). Then TLUT mode RGBA16, the palette load (+36; 16 or 256 colours), the texture block
// load, the render tile (CI 4b or 8b), the tile size and the branch to +28 / G_ENDDL.
// No Mercy: material_dl_build (0x8000E784). No G_TEXTURE command (No Mercy writes D7000002 : FFFFFFFF first), and
// the untinted / tinted combiner does not depend on the material's byte +6 (No Mercy picks FC127E24 / FC127EA3
// when it is 0).
u32 material_dl_build(u32 mat, s16 state_from_caller) {
    u32 hdr = mem_u32(mat + 32);
    u32 t = mem_u32(mat + 24);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << (masks & 31)));  // sllv: only the low 5 bits of the shift count
    mem_w16(mat + 10, (u16)(1u << (maskt & 31)));
    if (state_from_caller == 0) {
        gfx(t, 0xE200001C, 0x0F0A7008);  // G_SETOTHERMODE_L: render mode
        t += 8;
        if (mem_u16(0x800413A2) == 0) {  // lights tinted flag (No Mercy's A_LIGHT_TINTED)
            gfx(t, 0xFC15FE2B, 0xFFFFF3F9);  // G_SETCOMBINE
            t += 8;
            gfx(t, 0xE3000A01, 0);  // G_SETOTHERMODE_H cycle type: 1-cycle
            t += 8;
        } else {
            gfx(t, 0xFC15FEA3, 0xF00FF23F);  // G_SETCOMBINE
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
    if (mem_u8(mem_u32(mat + 32) + 2) != 1) {  // the header pointer is read again here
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
    u32 dxt = per > 0 ? (u32)(WM_DIV(dxt_num, per) & 0xFFF) : (u32)(dxt_num & 0xFFF);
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

// N64 0x8000E350: a material's display list at its cursor (+24) for a CI 4-bit texture drawn with a fixed
// primitive colour: the G_CULLDL (as material_dl_build), the render mode 0x00504240, G_SETPRIMCOLOR (0, 0, 0, 0xD0),
// the combiner FCFFB3FF : FF64FE7F, one-cycle, TLUT RGBA16, the 4-bit texture load, the tile size and the branch to
// +28 / G_ENDDL. Sets +8 / +10 like material_dl_build. Returns nothing.
// No Mercy: material_dl_build_prim (0x8000EE30). Takes no alpha argument: the prim colour word is the constant
// 0x000000D0 (No Mercy: 0x08080800 | alpha), and the combiner's second word is FF64FE7F (No Mercy: FF65FEFF).
void material_dl_build_prim(u32 mat) {
    u32 hdr = mem_u32(mat + 32);
    u32 t = mem_u32(mat + 24);
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << (masks & 31)));  // sllv: only the low 5 bits of the shift count
    mem_w16(mat + 10, (u16)(1u << (maskt & 31)));
    t = cull_dl(mat, t);
    gfx(t, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L: render mode
    t += 8;
    gfx(t, 0xFA000000, 0x000000D0);  // G_SETPRIMCOLOR (0, 0, 0, 0xD0)
    t += 8;
    gfx(t, 0xFCFFB3FF, 0xFF64FE7F);  // G_SETCOMBINE
    t += 8;
    gfx(t, 0xE3000A01, 0);  // G_SETOTHERMODE_H cycle type: 1-cycle
    t += 8;
    gfx(t, 0xE3001001, 0x8000);  // G_SETOTHERMODE_H texture LUT: RGBA16
    t += 8;
    t = ci4_load(mat, t, tile_wrap_bits(cms, cmt, masks, maskt));
    tile_size_and_end(mat, t);
}

// N64 0x8000E770: an untextured material's display list at its cursor (+24): the G_CULLDL (as
// material_dl_build), the render mode 0x0F0A4000, then a combiner by the tinted flag (0x800413A2): one-cycle
// FC45FE8B : FFFFF9FC untinted, two-cycle FC45FEA3 : F00FF83F tinted; then the branch to +28 or G_ENDDL.
// Returns nothing.
// No Mercy: material_dl_build_untextured (0x8000F278). Addresses only.
void material_dl_build_untextured(u32 mat) {
    u32 t = mem_u32(mat + 24);
    t = cull_dl(mat, t);
    gfx(t, 0xE200001C, 0x0F0A4000);  // G_SETOTHERMODE_L: render mode
    t += 8;
    if (mem_u16(0x800413A2) == 0) {  // lights tinted flag (No Mercy's A_LIGHT_TINTED)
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

// N64 0x8000DBDC: the eye last given to the view builders (0x8005AAC0..C8) into three out-pointers.
// No Mercy: camera_eye_get (0x8000E670). No difference found (the eye is at 0x8005AAC0 here).
void camera_eye_get(f32 *x, f32 *y, f32 *z) {
    *x = mem_f32(0x8005AAC0);  // the last eye (No Mercy A_CAM_EYE)
    *y = mem_f32(0x8005AAC4);
    *z = mem_f32(0x8005AAC8);
}

// N64 0x8000DC04: the target last given to the view builders (0x8005AACC..D4) into three out-pointers.
// No Mercy: camera_target_get (0x8000E698). No difference found (the target is at 0x8005AACC here).
void camera_target_get(f32 *x, f32 *y, f32 *z) {
    *x = mem_f32(0x8005AACC);  // the last target (No Mercy A_VIEW_TARGET)
    *y = mem_f32(0x8005AAD0);
    *z = mem_f32(0x8005AAD4);
}

}  // namespace wm2000
