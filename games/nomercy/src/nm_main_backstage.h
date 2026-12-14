// Declarations for nm_main_backstage.cpp: main-segment backstage arena scenery (0x8001ED20-0x8001FFA8): the camera glare
// billboards' update and free, the effect-node resets for arenas 21 and 24, the effect start and group show, and the
// backstage arena build. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void glare_update();                                                   // 0x8001ED20
void glare_free();                                                     // 0x8001EF40
void props_area21_reset();                                            // 0x8001EFB0
void props_area24_reset();                                              // 0x8001F088
void props_start(s32 arg);                                              // 0x8001F1C4
void backstage_group_show(s32 group);                                     // 0x8001F1F0
// `xform` is the caller's four floats (x, y, z, yaw in degrees); the original takes a pointer to them.
void backstage_build(s16 idx, f32 scale, const f32 *xform);            // 0x8001F2D8

}  // namespace nm
