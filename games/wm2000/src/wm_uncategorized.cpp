// wm_uncategorized.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_uncategorized.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F4DF0: an unused test pose.
// No Mercy: state_D2_test_pose (0x800EB51C). The animations differ (No Mercy plays the weapon swings
// 12491-12506) and down and left pick different ones here (No Mercy: both 12506).
// - Step 0: puts it at the ring's centre (x 0, z 0, y 90, facing 0) and plays, mode 0, an animation the d-pad
//   picks: none 8019, up 5747, right 5748, down 6592, left 6075 (a later test wins: left > down > right > up).
// - Step 1: returns to state 0x01 (stand) when the animation ends.
void state_BC_unused_test_pose() {
    Wrestler *w = g_cur_wrestler;
    if (w->state_step == 0) {
        w->pos.x = 0.0f;
        w->pos.z = 0.0f;
        w->facing = 0;
        w->pos.y = 90.0f;
        u16 buttons = g_cur_buttons;
        s32 anim = 8019;
        if (buttons & btn::DUp)
            anim = 5747;
        if (buttons & btn::DRight)
            anim = 5748;
        if (buttons & btn::DDown)
            anim = 6592;
        if (buttons & btn::DLeft)
            anim = 6075;
        wrestler_set_anim(w, anim, 0);
        w->state_step = (s16)(w->state_step + 1);
    } else if (w->state_step == 1) {
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, state::Standing);  // 0x01 stand (No Mercy wrestler_set_state_now)
    }
}

// N64 0x80127380: does nothing (jr ra). The parameter is the existing declaration's; the original reads none.
// No Mercy: nullsub_5 (0x80119C20). No difference found.
void nullsub_5(u32 cause) {
    (void)cause;
}

// N64 0x800ED454: an empty function (jr ra).
void nullsub_9() {
}

// N64 0x800ED45C: an empty function (jr ra).
void nullsub_10() {
}
}  // namespace wm2000
