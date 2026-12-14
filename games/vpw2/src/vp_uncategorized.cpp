// vp_uncategorized.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_uncategorized.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F8E18: state 0xB2: an unused test pose nothing is known to set.
// - Step 0: puts the wrestler at x 0, z 0, y 90, facing -1024, and plays, mode 0, an animation the d-pad
//   picks: none 12279, up 8268, right 8269, down 8270, left 8271 (a later test wins: left > down > right > up).
// - Step 1: returns to standing when the animation ends.
// No Mercy: state_D2_test_pose (0x800EB51C).
// - Facing is set to -1024 (No Mercy 0).
// - The animations are 12279 / 8268-8271, four distinct ones for up / right / down / left (No Mercy's 12491 /
//   12496 / 12501 / 12506, down and left the same).
void state_B2_test_pose(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        w->pos.x = 0.0f;
        w->pos.z = 0.0f;
        w->facing = -1024;
        w->pos.y = 90.0f;
        u16 buttons = ctx->buttons;
        s32 anim = 12279;
        if (buttons & btn::DUp)  // up
            anim = 8268;
        if (buttons & btn::DRight)  // right
            anim = 8269;
        if (buttons & btn::DDown)  // down
            anim = 8270;
        if (buttons & btn::DLeft)  // left
            anim = 8271;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    } else if (w->state_step == 1 && w->anim_frames_left <= 0) {
        wrestler_set_state_now(w, state::Standing);
    }
}

}  // namespace vpw2
