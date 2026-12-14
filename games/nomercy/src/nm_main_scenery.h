// Declarations for nm_main_scenery.cpp: main-segment ring-arena scenery (0x8001C62C-0x8001DA6C): switching the ring
// arena's ring / cage / ladder models, the backdrop node tree under 0x80077ED0 (build, palette-swap animation, free,
// rebuild) and the single far prop node under 0x8007B6E0. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void ring_arena_switch(s16 arena);                                     // 0x8001C62C
void backdrop_build();                                                 // 0x8001CD34
void backdrop_animate();                                               // 0x8001D21C
void backdrop_free();                                                  // 0x8001D354
void backdrop_rebuild(s16 arena);                                      // 0x8001D4D4
void arena_prop_build();                                               // 0x8001D8EC
void arena_prop_update();                                              // 0x8001DA04
void arena_prop_free();                                                // 0x8001DA24

}  // namespace nm
