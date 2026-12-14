// Declarations for nm_main_arena_fx.cpp (main segment 0x8001DA6C-0x8001ED20): the ring arenas' scenery model swap and
// show / hide, the crowd-effect nodes (the four animated panels at 0x8007AC40 announce_table_break starts and the two
// three-node groups at 0x8007B080) and the twelve flare sprites. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void arena_scenery_load(s16 arena);                                    // 0x8001DA6C
void crowd_fx_build();                                                 // 0x8001DB4C
void crowd_fx_tick();                                                  // 0x8001DF38
void crowd_fx_free();                                                  // 0x8001E3A8
void crowd_fx_reset();                                                 // 0x8001E488
void arena_scenery_show(s16 show);                                     // 0x8001E7A4
s32 arena_scenery_shown();                                             // 0x8001EB04
void flare_sprites_build();                                            // 0x8001EB18

}  // namespace nm
