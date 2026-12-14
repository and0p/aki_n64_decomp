// Declarations for nm_main_arena.cpp: main-segment arena dispatch (arena_tick, arena_free, arena_select) and the ring
// set's build / per-frame update / teardown (ring_build, ring_tick, ring_free) (0x8001B320-0x8001C62C). Static decomp,
// not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void arena_tick();                                                     // 0x8001B320
void arena_free();                                                     // 0x8001B39C
void arena_select(s16 id);                                             // 0x8001B3E4
void ring_build(s16 arena);                                            // 0x8001B548
void ring_tick();                                                      // 0x8001BDDC
void ring_free();                                                      // 0x8001C484

}  // namespace nm
