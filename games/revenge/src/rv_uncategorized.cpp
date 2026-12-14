// rv_uncategorized.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_uncategorized.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800BC7D0: does nothing (jr ra).
// No Mercy: nullsub_5 (0x80119C20). No difference found.
void nullsub_5() {
}

// N64 0x800E1560: plays w's turn animation for the stance animation of its slot (0x800F98D8) and sets
// the turn step to cover the turn to `angle` over the animation.
// No Mercy: state_D2_test_pose (0x800EB51C) is a different function (pairing wrong; World Tour's name
// for this one is stance_turn_anim).
// - By the slot's s16 at 0x800F98D8: 3885 / 3891 / 3899-3902 play 3888, 3886 / 3892 play 3889,
//   3887 / 3893 play 3890, anything else `fallback_anim` (the caller's a2), mode 1.
// - turn_step = angle_diff(angle, facing) / anim_player +4.
void stance_turn_anim(Wrestler *w, s32 angle, s32 fallback_anim) {
    // The original takes the default animation from a2, which its two callers (state_42_crouch_after_get_up_body,
    // state_43_get_up_body) do not set for this call: the decomp takes it as a parameter. The default is
    // not reached once get_up_anim (0x800E13F8, the only writer of 0x800F98D8, run at step 0 of both
    // callers) has run: it stores 3885-3887, 3891-3893 or 3899-3902, all in the table.
    s32 anim = fallback_anim;
    // s16 per slot at 0x800F98D8: the stance animation
    switch ((s16)(mem_u16(A_STANCE_ANIM + (u32)((s32)(s8)w->slot * 2)) - 3885)) {
    case 0: case 6: case 14: case 15: case 16: case 17:
        anim = 3888;
        break;
    case 1: case 7:
        anim = 3889;
        break;
    case 2: case 8:
        anim = 3890;
        break;
    default:
        break;
    }
    wrestler_set_anim(w, (s16)anim, 1);
    s32 turn = angle_diff(angle, w->facing);
    s32 frames = (s32)w->anim_player[4];
    // div with the compiler's break trap when the byte is 0, as RV_DIV does (it is unsigned, so the -1 trap
    // cannot fire).
    w->turn_step = RV_DIV(turn, frames);
}

}  // namespace revenge
