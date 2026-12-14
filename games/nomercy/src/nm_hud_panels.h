// Declarations for nm_hud_panels.cpp: the HUD's per-frame entry (hud_draw_all), the four wrestler panels (frame,
// palette, spirit bar, badge, marker) and freeing the HUD's memory (0x800DE58C-0x800DFDCC). Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_hud_draw.h"    // hud_msg_quads_free, sprite_free
#include "nm_hud_layout.h"  // hud_panels_hide, hud_counts_tick, hud_entrance_tick, match_hud_hidden, hud_text
#include "nm_hud_bars.h"    // hud_message_tick (0x800DDAB4, return unused: v0 overwritten at 0x800DE5B0), hud_messages_play

namespace nm {

void hud_draw_all(s32 skip);      // 0x800DE58C
void hud_free_nodes();            // 0x800DE6EC
void hud_panel_copy_template(u8 slot);  // 0x800DEA00
void hud_slots_layout();          // 0x800DEAB0
void hud_panels_draw(s32 unused); // 0x800DEDE0

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp); nm_funcs.h (file_lookup, nm_model.cpp; apron_walk_dpad, nm_ai.cpp;
// wrestlers_status_bits, is_special, hud_spirit_value, slots_beaten, slots_in_state_c4, nm_hud.cpp).

}  // namespace nm
