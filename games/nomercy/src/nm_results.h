// Declarations for nm_results.cpp: the match's screen-space text layer (the name banner, a second text record) and its
// double-buffered display list. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_hud_draw.h"

namespace nm {

void banner_text_init();
void banner_text_free();
void results_page_text(u32 *dl);
void text_layer_b_init();
void text_layer_b_free();
void text_layer_b_draw(u32 *dl);
u32 slot_name_copy(u32 buf, s16 slot);
void text_layer_build();
void match_texts_free();
s32 results_page_draw();

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_hud_draw.h (hud_quad_dl, hud_text_dl).

}  // namespace nm
