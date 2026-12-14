// Declarations for nm_main_ring.cpp (main segment 0x80020B58-0x80021F38): loading a ring-type arena's scenery (the
// ring object, an attached object, two prop sets and two node groups), showing / hiding it, and the ropes' vertex,
// shape and display-list builders. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void arena_ring_load(s16 ring, f32 scale, const f32 *pos);            // 0x80020B58: pos = the caller's stack copy (x, y, z, yaw)
void arena_ring_show(s16 show);                                        // 0x8002173C
void rope_vertices_init(u32 side, s16 which);                          // 0x80021980
void rope_shape(u32 vtx, s32 side);                                    // 0x80021B10
u32 rope_dl(u32 dl);                                                   // 0x80021D64

}  // namespace nm
