// Declarations for nm_hud_layout.cpp: the HUD's per-frame tick (pin count, count-out, result message, falls panels),
// the entrance title slide and the falls / score digit panels. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_hud_bars.h"

namespace nm {

void hud_panels_show();                       // 0x800DFDCC
void hud_panels_hide();                       // 0x800DFE38
void hud_counts_tick();                       // 0x800E0304
void hud_entrance_tick();                     // 0x800E08C4
void hud_panel_positions(const s16 *values);  // 0x800E0A0C
void hud_panel_update(s32 value);             // 0x800E0D20
void nullsub_hud_a();                         // 0x800E144C
void nullsub_hud_b();                         // 0x800E14E8
void nullsub_hud_c();                         // 0x800E1510

// Callees: nm_funcs.h (nm_hud.cpp's HudTextStyle, hud_message_show, hud_text; match_hud_hidden, nm_frame.cpp;
// slot_stat, falls_total, falls_left, nm_hud.cpp), nm_hud_bars.h (hud_name_plate, hud_countout_digit_popup).

}  // namespace nm
