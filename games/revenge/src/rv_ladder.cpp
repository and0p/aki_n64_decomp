// rv_ladder.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ladder.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800CDF40: the grapple's timer and input (for state_45_lockup_attacker_body): returns 2 when the timer (+0x16)
// runs out (after setting the break animation), 1 to go on (grapple_flags 0x200000) or with a move input written to
// `out`, 3 for an L press under grapple_flags 0x400, else 0.
// - The timer is cleared when the match is decided or on pressed 0x10, then counts down; below 0 the animation by
//   grapple_flags (0x400 3724, 0x40 3728, 0x80 3732, 0x100 3736, 0x200 3740, the last set wins), mode 1, returns 2.
// - With `stick_pushed` set: grapple_flags 0x401 both set, or move_allowed(w, 0, 126), or move_allowed(w, 0, 110):
//   grapple_flags 0x200000, returns 1.
// - Under grapple_flags 0x40 the pressed bits 0xC028, else 0xC004, with the held d-pad (0xF00) go to `out` (returns 1);
//   else under grapple_flags 0x400 pressed 0x20 returns 3.
// No Mercy: state_AE_ladder_control (0x8012A648). Not the same function (the call graph paired it).
s16 grapple_timer(Wrestler *w, u16 buttons, u16 pressed, s8 stick_pushed, u32 out) {
    if (match_play_stopped())
        w->count_timer = 0;
    if (pressed & btn::R)
        w->count_timer = 0;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        u32 flags = w->grapple_flags;
        s32 anim;
        bool anim_chosen = false;
        if (flags & grapple_flags::Lockup) { anim = 3724; anim_chosen = true; }
        if (flags & grapple_flags::Rear) { anim = 3728; anim_chosen = true; }
        if (flags & grapple_flags::CornerSlumped) { anim = 3732; anim_chosen = true; }
        if (flags & grapple_flags::DefenderOnApron) { anim = 3736; anim_chosen = true; }
        if (flags & grapple_flags::AttackerOnApron) { anim = 3740; anim_chosen = true; }
        // ? With none of the five bits the animation is whatever s1 held in the caller (state_45_lockup_attacker_body).
        if (!anim_chosen) RV_UNDECOMPILED("grapple_timer: animation from the caller's s1");
        wrestler_set_anim(w, (s16)anim, 1);
        return 2;
    }
    if ((w->grapple_flags & (grapple_flags::Lockup | grapple_flags::FinisherMode)) == (grapple_flags::Lockup | grapple_flags::FinisherMode) &&
        stick_pushed != 0) {
        w->grapple_flags |= grapple_flags::FinisherCalled;
        return 1;
    }
    if (((u8)move_allowed(w, nullptr, 126) && stick_pushed != 0) ||
        ((u8)move_allowed(w, nullptr, 110) && stick_pushed != 0)) {
        w->grapple_flags |= grapple_flags::FinisherCalled;
        return 1;
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Rear) {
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
    if ((flags & grapple_flags::Lockup) && (pressed & btn::L))
        return 3;
    return 0;
}

}  // namespace revenge
