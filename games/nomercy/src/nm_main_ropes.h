// Declarations for nm_main_ropes.cpp: the ring ropes (build, free, show / hide, the per-rope bounce records, the
// pushes and the ropes held by a limb) and the barrier sides' camera test (main segment 0x80021F38-0x8002324C).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void rope_build_side(s32 side, s16 style);                                      // 0x80021F38
void rope_side_free(u32 node);                                                  // 0x80022098
void rope_anim_set(u32 rec, s16 kind, s16 frames, f32 along, f32 out, f32 up); // 0x800220D0
void ropes_follow_limbs();                                                      // 0x80022178
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height);  // 0x80022448
void ring_rope_push(s16 kind, s16 side, f32 along);                             // 0x800225BC
void ropes_build(s16 arena);                                                    // 0x80022B98
void ropes_tick();                                                              // 0x80022CEC
void ropes_free();                                                              // 0x800230E4
void ropes_set_visible(s16 show);                                               // 0x8002312C
s32 ropes_visible();                                                            // 0x80023190
void barrier_update();                                                          // 0x800231A4
u32 barrier_side_get(s32 q);                                                    // 0x80023234

}  // namespace nm
