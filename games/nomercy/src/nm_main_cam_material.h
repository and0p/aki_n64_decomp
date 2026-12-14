// Declarations for nm_main_cam_material.cpp: main-segment camera view / projection setup (0x8000E1D8-0x8000E538), the
// camera eye / target getters, the light colour setters, and the material display-list builders (0x8000E784-
// 0x8000F278). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void camera_view_build(u32 cam, f32 roll, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, u16 horizon);
void camera_view_build_no_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);
void draw_call_horizon(u32 cam, f32 angle, f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz, u16 horizon);
void camera_view_build_persp(u32 cam, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale, f32 ex, f32 ey, f32 ez,
                             f32 ax, f32 ay, f32 az);
void camera_eye_get(f32 *x, f32 *y, f32 *z);
void camera_target_get(f32 *x, f32 *y, f32 *z);
void vec3_set(u32 out, f32 x, f32 y, f32 z);
void light0_color_set(u8 r, u8 g, u8 b, u8 a);
void lights_init();
void node_light_set(u32 node, u8 light);
u32 material_dl_build(u32 mat, s16 state_from_caller);
void material_dl_build_prim(u32 mat, u8 alpha);
void material_dl_build_untextured(u32 mat);

}  // namespace nm
