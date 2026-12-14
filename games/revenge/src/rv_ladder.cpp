// rv_ladder.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ladder.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800CDF40: the grapple's timer and input (for state_45_lockup_attacker_body): returns 2 when the timer (+0x16) runs
// out (after setting the break animation), 1 to go on (flags78 0x200000) or with a move input written to `out`, 3 for
// a C-button press under flags78 0x400, else 0.
// - The timer is cleared when the match is decided or on pressed 0x10, then counts down; below 0 the animation by
//   flags78 (0x400 3724, 0x40 3728, 0x80 3732, 0x100 3736, 0x200 3740, the last set wins), mode 1, returns 2.
// - With `in_byte` set: flags78 0x401 both set, or move_allowed(w, 0, 126), or move_allowed(w, 0, 110): flags78
//   0x200000, returns 1.
// - Under flags78 0x40 the pressed bits 0xC028, else 0xC004, with the held d-pad (0xF00) go to `out` (returns 1);
//   else under flags78 0x400 pressed 0x20 returns 3.
// No Mercy: state_AE_ladder_control (0x8012A648), paired by call graph; it is not this function (pairing wrong).
s16 grapple_timer(Wrestler *w, u16 buttons, u16 pressed, s8 in_byte, u32 out) {
    if (match_can_interrupt())
        w->count_timer = 0;
    if (pressed & btn::R)
        w->count_timer = 0;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        u32 flags = w->flags78;
        s32 anim;
        bool anim_chosen = false;
        if (flags & flags78::Lockup) { anim = 3724; anim_chosen = true; }
        if (flags & flags78::Rear) { anim = 3728; anim_chosen = true; }
        if (flags & flags78::CornerSlumped) { anim = 3732; anim_chosen = true; }
        if (flags & flags78::DefenderOnApron) { anim = 3736; anim_chosen = true; }
        if (flags & flags78::AttackerOnApron) { anim = 3740; anim_chosen = true; }
        // ? With none of the five bits the animation is whatever s1 held in the caller (state_45_lockup_attacker_body).
        if (!anim_chosen) RV_UNDECOMPILED("grapple_timer: animation from the caller's s1");
        wrestler_set_anim(w, (s16)anim, 1);
        return 2;
    }
    if ((w->flags78 & (flags78::Lockup | flags78::FinisherMode)) == (flags78::Lockup | flags78::FinisherMode) &&
        in_byte != 0) {
        w->flags78 |= flags78::FinisherCalled;
        return 1;
    }
    if (((u8)move_allowed(w, nullptr, 126) && in_byte != 0) ||
        ((u8)move_allowed(w, nullptr, 110) && in_byte != 0)) {
        w->flags78 |= flags78::FinisherCalled;
        return 1;
    }
    u32 flags = w->flags78;
    if (flags & flags78::Rear) {
        u16 move_bits = pressed & (btn::A | btn::B | btn::L | btn::CUp);
        if (move_bits == 0)
            return 0;
        mem_w16(out, (u16)(move_bits | (buttons & btn::DPad)));
        return 1;
    }
    u16 move_bits = pressed & (btn::A | btn::B | btn::CDown);
    if (move_bits != 0) {
        mem_w16(out, (u16)(move_bits | (buttons & btn::DPad)));
        return 1;
    }
    if ((flags & flags78::Lockup) && (pressed & btn::L))
        return 3;
    return 0;
}

}  // namespace revenge
