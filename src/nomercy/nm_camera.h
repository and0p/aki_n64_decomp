// Declarations for nm_camera.cpp: the match camera (slot points, the ring-arena framing target, smoothing, the
// parameter block camera_set fills), the camera mode word, and the full-screen fade steps. Static port, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void camera_floor_snap(u32 node, u32 place);   // 0x800E21B8
void joint_mirror(u32 out, s32 slot);          // 0x800E2230
void camera_set(u32 src);                      // 0x800E2284
s16 music_selected();                          // 0x800E2338
void camera_update(s32 hold);                  // 0x800E2344
void camera_smooth(u32 goal, u32 cur);         // 0x800E27C0
f32 angle_wrap_f(f32 a);                       // 0x800E284C
void camera_target();                          // 0x800E28C0
void nullsub_camera();                         // 0x800E4B38
void camera_mode_set(s16 mode);                // 0x800E4B48
s16 camera_mode_get();                         // 0x800E4B54
s32 fade_in_step(s32 r, s32 g, s32 b, s32 step);   // 0x800E5750
s32 fade_out_step(s32 r, s32 g, s32 b, s32 step);  // 0x800E57F8
s32 camera_state_class(s32 slot);              // 0x800ED844

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_camera_frame.h (camera_target_b, camera_frame_all),
// nm_camera_preset.h (camera_preset), nm_funcs.h (slots_in_use, wrestlers_status_bits, wrestler_byte_363 (misnamed:
// the opponent slot), hud_health_value (misnamed: low health), nm_hud.cpp; mtx_rotate_y, mtx_set_translation,
// absf_b, nm_model.cpp).

}  // namespace nm
