// Declarations for nm_match.cpp: the match's outer loop (start, frame loop, area-change reload, end), its set-up and
// tear-down, and the per-frame draw. Static port; nothing calls these yet.
#pragma once
#include "nm_strings.h"
#include "nm_camera.h"
#include "nm_pause.h"
#include "nm_results.h"
#include "nm_hud_bars.h"
#include "nm_hud_panels.h"

namespace nm {

// ---- nm_match.cpp ----
void match_main();
void match_globals_init();
void match_frame();
s32 match_rule_slot();
void match_tick_stub();
void match_setup(s32 arena);
void match_draw(s32 paused);
void match_free();
void match_load(s32 reload);
void match_load_wrestlers();
void match_unload();
void match_abort_draw();
void collision_segments_init();
void rng_seed_match(s32 skip);
void slot_load_a(s32 slot, s32 file);
void moveset_load(s32 slot, s32 file, u32 attrs);

// Main-segment callees: the nm_main_*.h headers and nm_libultra.h (included by the .cpp). Overlay callees ported in the other new files: their headers.

}  // namespace nm
