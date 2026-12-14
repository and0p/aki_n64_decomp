// wt_camera.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_camera.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009BA34: places a node on the floor; `place` is x, y, z, yaw (f32).
// Revenge: camera_floor_snap (0x8009A69C). No difference found (the in-ring test is called point_in_ring_area here,
// point_in_ring_area there; its result is tested as a full word, not s16).
// - place[1] becomes 90 (the mat) when point_in_ring_area(place x, place z) (|x| < 280 and |z| < 280: over the
//   ring) is nonzero, else 0.
// - Then the node's local matrix (node + 0x1C) becomes a turn of place[3] degrees about y, translated to
//   place[0..2]. The matrix is in RDRAM, so it is copied out and back.
void camera_floor_snap(u32 node, u32 place) {
    if (point_in_ring_area(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_wf32(place + 4, 0.0f);
    f32 matrix[16];
    for (u32 i = 0; i < 16; i++)
        matrix[i] = mem_f32(node + 28 + 4 * i);
    mtx_rotate_y(matrix, mem_f32(place + 12));
    mtx_set_translation(matrix, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 28 + 4 * i, matrix[i]);
}

// N64 0x8009DD58: one step of a fade in to colour (r, g, b): while the alpha (s16 0x800F043A) is under 255 it rises by
// 8 (capped at 255), the quad is rebuilt (fade_quad_build on the node 0x800F0440) and shown (bit 0x80 cleared in the
// word the node's +0x14 points at); returns 1. Returns 0 once the alpha has reached 255.
// Revenge: fade_in_step (0x8009D7A0). The alpha is passed to fade_quad_build as the s16 (Revenge: its low byte).
s32 fade_in_step(s32 r, s32 g, s32 b) {
    if (!(mem_s16(A_FADE_ALPHA) < 255))  // the fade alpha (Revenge A_FADE_ALPHA)
        return 0;
    mem_w16(A_FADE_ALPHA, (u16)(mem_s16(A_FADE_ALPHA) + 8));
    if (!(mem_s16(A_FADE_ALPHA) < 256))
        mem_w16(A_FADE_ALPHA, 255);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_s16(A_FADE_ALPHA));  // the fade node (Revenge A_FADE_NODE)
    u32 display_at = mem_u32(A_FADE_NODE_DISP);  // the node's +0x14 display record (Revenge A_FADE_NODE_DISP)
    mem_w32(display_at, mem_u32(display_at) & ~(u32)node_display::Hidden);
    return 1;
}

// N64 0x8009DDF0: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt;
// returns 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0.
// Revenge: fade_out_step (0x8009D844). The alpha is passed as the s16 re-read after the store (Revenge: its low byte).
s32 fade_out_step(s32 r, s32 g, s32 b) {
    if (mem_s16(A_FADE_ALPHA) < 17) {
        u32 display_at = mem_u32(A_FADE_NODE_DISP);
        mem_w32(display_at, mem_u32(display_at) | node_display::Hidden);
        return 0;
    }
    mem_w16(A_FADE_ALPHA, (u16)(mem_s16(A_FADE_ALPHA) - 8));
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_s16(A_FADE_ALPHA));
    return 1;
}

// N64 0x8009BDD4: the match camera each frame: picks the camera routine from the request word (s16 0x800F054C:
// low 6 bits a preset, bits 8-10 a slot) and the close-up flag (s16 0x800F0584).
// Revenge: camera_update (0x8009A75C). What differs:
// - `paused` is not read: the manual camera (camera_manual) runs instead whenever s16 0x800E6794 is 0.
// - No banner request, slot points, wrestler list, animation-event requests, low-health bytes or zoom easing.
// - The 3-or-more test reads the wrestler count (s16 0x800F0438), and the routines take only the request word.
// - camera_preset clears the request after it runs, as Revenge's camera_preset path; camera_frame_pair and
//   camera_target clear the close-up flag; no zoom goal is cleared.
// - 0x800E6794 == 0: camera_manual.
// - 3+ wrestlers and request preset < 32: camera_target, flag = 0.
// - Request preset < 20 or no slot: camera_frame_pair(request), flag = 0.
// - Else: on the close-up's first frame (flag 0) the request gets 0x40 (a cut); camera_preset(request); request
//   = 0, flag = 1.
void camera_update(s16 paused) {
    (void)paused;  // stored to the stack, never read
    if (mem_s16(0x800E6794) == 0) {  // ? not the automatic camera
        camera_manual();
        return;
    }
    if (mem_s16(A_WRESTLER_COUNT) >= 3 && (mem_s16(A_CAM_REQUEST) & cam_request::Preset) < 32) {  // wrestler_count; request preset
        camera_target();
        mem_w16(0x800F0584, 0);
        return;
    }
    s16 request = mem_s16(A_CAM_REQUEST);
    if ((request & cam_request::Preset) < 20 || (request & cam_request::Slot) == 0) {
        camera_frame_pair(request);
        mem_w16(0x800F0584, 0);
        return;
    }
    if (mem_s16(0x800F0584) == 0) {
        mem_w16(A_CAM_REQUEST, (u16)(request | cam_request::Cut));  // a cut on the close-up's first frame
        request = mem_s16(A_CAM_REQUEST);
    }
    camera_preset(request);
    mem_w16(A_CAM_REQUEST, 0);
    mem_w16(0x800F0584, 1);
}

}  // namespace wt
