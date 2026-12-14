// Declarations for nm_camera_frame.cpp: the follow camera's two framing targets, the backstage one (camera_target_b)
// and the two-wrestler one with its scripted angles (camera_frame_pair). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_camera.h"

namespace nm {

void camera_target_b();                         // 0x800E30D8
void camera_frame_pair(s16 word, u16 *slots);    // 0x800E38A4

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_camera.h (camera_state_class, camera_smooth, camera_set,
// angle_wrap_f), nm_funcs.h (slots_in_use, wrestlers_status_bits, wrestler_opponent_slot, nm_hud.cpp; absf_b, nm_model.cpp).

}  // namespace nm
