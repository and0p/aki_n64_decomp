// wt_ladder.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_ladder.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800C46EC: the grapple input window: returns 1 with a move input (written to `out`, the slot's
// g_grapple_input entry) or the finisher call, 2 when the window runs out (after the break animation), else 0.
// - The window (count_timer) is cleared once the winner is decided (g_match_flags 0x40), then counts down;
//   below 0 the break animation by flags78 (0x80 2938, 0x08 2942, 0x10 2946, 0x20 2950, 0x40 2954; the last
//   set wins), mode 1, returns 2.
// - flags78 0x80 and 0x01 with `in_byte` set: flags78 0x80000, returns 1.
// - From behind (flags78 0x08): pressed A / B (and L / R when the match type has 0x600) with the held d-pad
//   go to `out`, returns 1. Else pressed A / B / C-down with the held d-pad, returns 1.
// Revenge: grapple_timer (0x800CDF40). What differs:
// - No pressed-R timer clear; the match-decided test is g_match_flags 0x40 directly.
// - No move_allowed tests (one flags78 0x81 + in_byte test).
// - The rear buttons are A / B, plus L / R in team / free-for-all matches (Revenge: A / B / L / C-up).
// - No return 3.
s32 grapple_timer(Wrestler *w, u16 buttons, u16 pressed, s8 in_byte, u32 out) {
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
        w->count_timer = 0;
    w->count_timer = (s16)(w->count_timer - 1);
    if (w->count_timer < 0) {
        s16 anim;
        bool anim_chosen = false;
        if (w->flags78 & flags78::Lockup) { anim = 2938; anim_chosen = true; }  // front grapple
        if (w->flags78 & flags78::Rear) { anim = 2942; anim_chosen = true; }    // from behind
        if (w->flags78 & flags78::CornerSlumped) { anim = 2946; anim_chosen = true; }
        if (w->flags78 & flags78::DefenderOnApron) { anim = 2950; anim_chosen = true; }
        if (w->flags78 & flags78::AttackerOnApron) { anim = 2954; anim_chosen = true; }
        // ? With none of the five bits the animation is an uninitialised stack local (sp+30).
        if (!anim_chosen)
            WT_UNDECOMPILED("grapple_timer: animation from an uninitialised local");
        wrestler_set_anim(w, anim, 1);
        return 2;
    }
    if ((w->flags78 & flags78::Lockup) && (w->flags78 & flags78::FinisherMode) && in_byte != 0) {
        w->flags78 |= flags78::FinisherCalled;  // the finisher / special input taken
        return 1;
    }
    if (w->flags78 & flags78::Rear) {  // from behind
        u16 rear_buttons;
        if (mem_u16(A_MATCH_TYPE) & (match_type::Tag | match_type::Elimination))  // two teams / everyone for themselves
            rear_buttons = btn::A | btn::B | btn::L | btn::R;
        else
            rear_buttons = btn::A | btn::B;
        if (pressed & rear_buttons) {
            mem_w16(out, (u16)((pressed & rear_buttons) | (buttons & btn::DPad)));
            return 1;
        }
        return 0;
    }
    if (pressed & (btn::A | btn::B | btn::CDown)) {
        mem_w16(out, (u16)((pressed & (btn::A | btn::B | btn::CDown)) | (buttons & btn::DPad)));
        return 1;
    }
    return 0;
}

}  // namespace wt
