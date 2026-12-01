// Declarations for nm_results.cpp: the match's screen-space text layer (the name banner, a second text record) and its
// double-buffered display list. Static port, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_hud_draw.h"

namespace nm {

void results_text_init();
void results_text_free();
void results_page_text(u32 *dl);
void results_text_init_b();
void results_text_free_b();
void results_text_draw(u32 *dl);
u32 text_for_id(u32 buf, s16 slot);
void results_screen_build();
void match_texts_free();
s32 results_page_draw();

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_hud_draw.h (hud_quad_dl, hud_text_dl).

}  // namespace nm
