// Declarations for nm_camera_preset.cpp: the match camera's close-up presets.
#pragma once
#include "nm_funcs.h"
#include "nm_camera.h"  // angle_wrap_f, camera_smooth, camera_set (decompiled there)

namespace nm {

// Same prototype as nm_camera.h's declaration, which camera_update (nm_camera.cpp) calls through: `word` is
// match_draw's s16 word 0x801594D2 (the asm reads only its low 16 bits), `slots` the stack list of slots in play.
void camera_preset(s16 word, u16 *slots);  // N64 0x800E4B60

// Callees: nm_camera.h (angle_wrap_f, camera_smooth, camera_set), nm_main_models.h (point_in_ring_area, s32:
// the asm tests only its low 16 bits, so the call sites cast to s16).

}  // namespace nm
