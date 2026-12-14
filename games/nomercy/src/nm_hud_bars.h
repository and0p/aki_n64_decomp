// Declarations for nm_hud_bars.cpp: the HUD message player and its four message quads, the pin-count and count-out
// number animations, the message timer and the match HUD's set-up (0x800DCC9C-0x800DE588). Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void hud_messages_play();                                           // 0x800DCC9C
s32 hud_name_plate(const u32 *nodes, f32 y, s32 step);          // 0x800DD340: nonzero when the animation is over
s32 hud_countout_digit_popup(const u32 *nodes, f32 x, s32 step, s32 count);  // 0x800DD5F4: nonzero when the animation is over
void hud_message_tick();                                        // 0x800DDAB4
void hud_init(s32 panels);                                      // 0x800DDB10

// Callees: the nm_main_*.h headers and nm_libultra.h (main segment; included by the .cpp), nm_hud_panels.h (hud_slots_layout), nm_funcs.h (nm_hud.cpp's
// node_set_xy, name_text_build).

}  // namespace nm
